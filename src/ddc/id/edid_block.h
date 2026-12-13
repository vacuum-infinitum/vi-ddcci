#ifndef __DDC_ID__EDID_BLOCK_H
#define __DDC_ID__EDID_BLOCK_H

#include <vi-lib/compiler/types.h>

struct edid_block;

/* E-EDID Standard A.2 states:
   `The host (source) shall perform checksum error checking by adding
    (using module 256) all 128 hexadecimal bytes in the EDID block.
    If the result of the addition is 0x00, then the EDID contents are
    probably valid.` */
i32
edid_block_checksum(struct edid_block *block);

#endif // __DDC_ID__EDID_BLOCK_H
