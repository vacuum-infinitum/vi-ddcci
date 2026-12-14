#include "report.h"

#include <vi-lib/utility/string_builder.h>
#include <vi-lib/containers/list.h>
#include <vi-lib/containers/array.h>

struct reporter {
  struct string_builder sb;
  list_node;
};

static FILE                 *__stream;
static list(struct reporter) __reporters = list_init(&__reporters);

static void
reporter_dtor(struct reporter *rp)
{
  if (!rp) return;
  sb_dtor(&rp->sb);
}

static void
reporter_destroy(struct reporter *rp)
{
  if (!rp) return;
  reporter_dtor(rp);
  free(rp);
}

static struct reporter *
reporter_create()
{
  struct reporter *rp;

  if (!calloc_at(&rp))
    return nullptr;

  if (sb_ctor(&rp->sb) < 0)
    goto err;

  return rp;

err:
  reporter_destroy(rp);
  return nullptr;
}

void
report_init(FILE *stream)
{
  __stream = stream ?: stdout;
}

void
report_fini()
{
  list_dtor_custom(&__reporters, reporter_dtor);
}

void
report_flush()
{
  struct reporter *rp;
  list_for_each_next(rp, &__reporters) {
    fwrite_sb(__stream, &rp->sb);
    sb_clear(&rp->sb);
  }
  fflush(__stream);
}

struct reporter *
reporter_acquire()
{
  struct reporter *rp = reporter_create();
  if (!rp)
    return nullptr;

  list_insert_prev(&__reporters, rp);
  return rp;
}

void
report(struct reporter *rp, char const *format, ...)
{
  va_list ap;
  va_start(ap, format);

  if (rp)
    discard(sb_vappend(&rp->sb, format, ap));
  else {
    vfprintf(__stream, format, ap);
  }

  va_end(ap);
}


struct_list(reporter_node_list, struct reporter_node);

struct reporter_node {
  struct reporter_tree            *tree;
  struct reporter_node            *parent;
  struct reporter_node            *child_active;
  struct reporter_node_list        children;
  char                            *message;
  char                      const *link_prefix;
  list_node;
};

struct reporter_tree {
  struct reporter_node root;
};

struct reporter_tree *
report_tree(char const *format, ...)
{
  struct reporter_tree *tree;
  struct reporter_node *root;
  va_list               ap;

  if (!calloc_at(&tree))
    return nullptr;

  root = &tree->root;
  root->tree = tree;
  list_ctor(&root->children);

  va_start(ap, format);
  root->message = vstrfmt(format, ap);
  va_end(ap);

  return tree;
}

struct reporter_node *
report_node(union reporter_tree_or_node parent, char const *format, ...)
{
  struct reporter_node *node;
  va_list               ap;

  if (!parent.node)
    return nullptr;

  if (!calloc_at(&node))
    return nullptr;

  node->tree   = parent.node->tree;
  node->parent = parent.node;
  list_ctor(&node->children);

  va_start(ap, format);
  node->message = vstrfmt(format, ap);
  va_end(ap);

  list_insert_prev(&parent.node->children, node);
  return node;
}

void
report_consume_tree(struct reporter *rp, struct reporter_tree *tree,
                    struct reporter_tree_syntax const *syntax)
{
  struct reporter_node *root, *parent, *current, *next, *anc;

  assert(tree);
  assert(syntax);

  root = &tree->root;

  report(rp, "%s\n", root->message);
  free(root->message);

  if (!list_empty(&root->children)) {
    parent  = root;
    current = list_first(&root->children);

    do {
      bool const last = (current == list_last(&parent->children));

      for (anc = root; anc != parent; anc = anc->child_active)
        report(rp, "%s", anc->child_active->link_prefix);

      report(rp, "%s%s\n", syntax->nodes[last], current->message);
      free(current->message);

      if (!list_empty(&current->children)) {
        current->link_prefix = syntax->links[last];
        parent->child_active = current;
        parent  = current;
        current = list_first(&parent->children);
        continue;
      }

      do {
        next = (current != list_last(&parent->children))
             ? list_entry_next(&parent->children, current)
             : nullptr;

        list_remove(&parent->children, current);
        free(current);

        if (next) {
          current = next;
          break;
        }

        if (parent == root)
          break;

        current = parent;
        parent  = parent->parent;
        parent->child_active = nullptr;

        if (syntax->backtrack_new_line
         && current != list_last(&parent->children)) {
          for (anc = root; anc != parent; anc = anc->child_active)
            report(rp, "%s", anc->child_active->link_prefix);
          report(rp, "%s\n", current->link_prefix);
        }
      } while (true);
    } while (!list_empty(&parent->children));
  }

  free(tree);
}
