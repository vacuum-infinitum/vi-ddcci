#ifndef __VI_LIST_H
#define __VI_LIST_H

#include "vi-types.h"

typedef struct vi_list_s vi_list;

struct vi_list_s {
  vi_list *next;
  vi_list *prev;
};

static inline void
vi_list_init(vi_list *root)
{
  root->next = root;
  root->prev = root;
}

static inline void
vi_list_link(vi_list *prev, vi_list *next)
{
  next->prev = prev;
  prev->next = next;
}

static inline void
vi_list_unlink(vi_list *node)
{
  vi_list_link(node->prev, node->next);
}

static inline void
vi_list_insert(vi_list *node, vi_list *prev, vi_list *next)
{
  vi_list_link(node, next);
  vi_list_link(prev, node);
}

static inline void
vi_list_insert_head(vi_list *root, vi_list *node)
{
  vi_list_insert(node, root, root->next);
}

static inline void
vi_list_insert_tail(vi_list *root, vi_list *node)
{
  vi_list_insert(node, root->prev, root);
}

static inline bool
vi_list_empty(vi_list *root)
{
  return root->next == root;
}

#define vi_list_each(node, root) \
  for ((node)  = (root)->next;   \
       (node) != (root);         \
       (node)  = (node)->next)

#define vi_list_data(node, type, member) \
  vi_member_container(node, type, member)

#define vi_list_head_data(root, type, member) \
  vi_list_data((root)->next, type, member)

#define vi_list_tail_data(root, type, member) \
  vi_list_data((root)->prev, type, member)

#define vi_list_next_data(data, member) \
  vi_list_data((data)->member.next, typeof(*(data)), member)

#define vi_list_prev_data(data, member) \
  vi_list_data((data)->member.prev, typeof(*(data)), member)

#define vi_list_each_data(data, root, member)                    \
  for ( (data) = vi_list_head_data(root, typeof(*data), member); \
       &(data)->member != (root);                                \
        (data) = vi_list_next_data(data, member))

#define vi_list_each_data_safe(data, temp, root, member)         \
  for ( (data) = vi_list_head_data(root, typeof(*data), member), \
        (temp) = vi_list_next_data(data, member);                \
       &(data)->member != (root);                                \
        (data) = (temp),                                         \
        (temp) = vi_list_next_data(temp, member))


#endif//__VI_LIST_H
