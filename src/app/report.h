#ifndef __APP__REPORT_H
#define __APP__REPORT_H

#include <vi-lib/compiler/attributes.h>
#include <vi-lib/compiler/types.h>

#include <stdlib.h>
#include <stdio.h>
#include <errno.h>

struct reporter;
struct reporter_node;
struct reporter_tree;

void
report_init(FILE *stream);

void
report_fini();

void
report_flush();

struct reporter *
reporter_acquire();

void
report(struct reporter *rp, char const *format, ...)
  __format_printf(2, 3);

#define suicide(format, args...)                        \
({                                                      \
  report(nullptr, "Fatal Error: " format "\n", ##args); \
  exit(EXIT_FAILURE);                                   \
})

struct reporter_tree *
report_tree(char const *format, ...)
  __format_printf(1, 2);

transparent_union reporter_tree_or_node {
  struct reporter_tree *tree;
  struct reporter_node *node;
};

struct reporter_node *
report_node(union reporter_tree_or_node parent, char const *format, ...)
  __format_printf(2, 3);

struct reporter_tree_syntax {
  union {
    struct {
      char const *node;
      char const *last_node;
      char const *link;
      char const *last_link;
    };
    struct {
      char const *nodes[2];
      char const *links[2];
    };
  };
  bool backtrack_new_line;
};

void
report_consume_tree(struct reporter *rp, struct reporter_tree *tree,
                    struct reporter_tree_syntax const *syntax);

#endif // __APP__REPORT_H
