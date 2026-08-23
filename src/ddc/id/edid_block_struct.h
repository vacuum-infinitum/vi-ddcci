#ifndef __DDC_ID__EDID_BLOCK_STRUCT_H
#define __DDC_ID__EDID_BLOCK_STRUCT_H

#include <vi-lib/compiler/types.h>
#include <vi-lib/compiler/assert.h>

#define EDID_WORD_OFFSET 0x80
#define EDID_BLOCK_SIZE  128

struct edid_block {
  u8 data[EDID_BLOCK_SIZE];
};
static_assert(size_of(struct edid_block) == EDID_BLOCK_SIZE,
              "EDID Block size must be 128 bytes");

#define __enforce_edid_block(x) \
  static_assert_expr(size_of(x) == size_of(struct edid_block), \
                     "size mismatch in cast to edid_block")

#define to_edid_block(block) \
  (struct edid_block *)((block) + __enforce_edid_block(*(block)))

#endif // __DDC_ID__EDID_BLOCK_STRUCT_H
