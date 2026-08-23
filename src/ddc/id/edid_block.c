#include "edid_block.h"
#include "edid_block_struct.h"

#include <vi-lib/vi-lib.h>

int
edid_block_checksum(struct edid_block *block)
{
  u16 c = 0;
  u8 *p = block->data;
  u8 *e = block->data + size_of(block->data);

  while (p < e)
    c += *p++;

  c = c % 256;
  return !c ? 0 : -EINVAL;
}
