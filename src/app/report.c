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
  struct reporter *rp = calloc_of_at(rp, 1);
  if (!rp)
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
  struct reporter_tree      *tree;
  usize                      depth;
  struct reporter_node_list  children;
  char                      *message;
  list_node;
};

struct reporter_tree {
  struct reporter_node root;
  usize                max_depth;
};

struct reporter_tree *
report_tree(char const *format, ...)
{
  struct reporter_tree *tree = calloc_of_at(tree, 1);
  struct reporter_node *root;
  va_list               ap;

  if (!tree)
    return nullptr;

  root = &tree->root;
  root->tree = tree;
  list_ctor(&root->children);
  root->depth = 0;

  va_start(ap, format);
  root->message = vstrfmt(format, ap);
  va_end(ap);

  tree->max_depth = root->depth;
  return tree;
}

struct reporter_node *
report_node(union reporter_tree_or_node parent, char const *format, ...)
{
  struct reporter_node *node;
  va_list               ap;

  if (!parent.node)
    return nullptr;

  node = calloc_of_at(node, 1);
  if (!node)
    return nullptr;

  node->tree = parent.node->tree;
  list_ctor(&node->children);
  node->depth = parent.node->depth + 1;

  va_start(ap, format);
  node->message = vstrfmt(format, ap);
  va_end(ap);

  list_insert_prev(&parent.node->children, node);

  node->tree->max_depth = max(node->tree->max_depth, node->depth);
  return node;
}

static struct reporter_tree_syntax const __default_syntax = {
  .node               = "|-- ",
  .last_node          = "'-- ",
  .link               = "|   ",
  .last_link          = "    ",
  .backtrack_new_line = true
};

struct stack_entry {
  struct reporter_node       *node;
  char                 const *prefix;
};

void
report_consume_tree(struct reporter *rp, struct reporter_tree *tree,
                    struct reporter_tree_syntax const *syntax)
{
  struct reporter_node *root;

  if (!tree)
    return;

  root = &tree->root;
  if (!syntax)
    syntax = &__default_syntax;

  report(rp, "%s\n", root->message);
  free(root->message);

  if (!list_empty(&root->children)) {
    struct stack_entry   *stack;
    usize                 depth, i;
    struct reporter_node *parent, *current, *next;
    bool                  last;

    stack   = reallocarray(nullptr, tree->max_depth, size_of(*stack));
    depth   = 0;
    parent  = stack[depth].node = root;
    current = list_first(&root->children);
    do {
      last = current == list_last(&parent->children);
      stack[depth].prefix = syntax->nodes[last];

      for (i = 0; i <= depth; ++i)
        report(rp, "%s", stack[i].prefix);

      report(rp, "%s\n", current->message);
      free(current->message);

      if (!list_empty(&current->children)) {
        last = current == list_last(&parent->children);
        stack[depth].prefix = syntax->links[last];

        parent  = stack[++depth].node = current;
        current = list_first(&parent->children);
        continue;
      }

      do {
        next = current != list_last(&parent->children)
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
        parent  = stack[--depth].node;

        if (syntax->backtrack_new_line) {
          for (i = 0; i <= depth; ++i)
            report(rp, "%s", stack[i].prefix);
          report(rp, "\n");
        }
      } while (true);
    } while (!list_empty(&parent->children));
    free(stack);
  }

  free(tree);
}
