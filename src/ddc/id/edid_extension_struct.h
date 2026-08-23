#ifndef __DDC_ID__EDID_EXTENSION_STRUCT_H
#define __DDC_ID__EDID_EXTENSION_STRUCT_H

#include "edid_block_struct.h"

/* EDID Extension Block structure
  EDID 1.3:
    IF        Extension Block Count == 1
          THEN Block   1 is an Extension Block
    ELSE IF   Extension Block Count <> [  2..127]
          THEN Block   1 is an Extension Block Map #1
    ELSE IF   Extension Block Count <> [129..254]
          THEN Block 128 is an Extension Block map #2
    Block 255 is not available.

  EDID 1.4:
    Extension Block Maps are optional:
    Extension Blocks 1 & 128 may be present. */
struct edid_extension {
  struct_group(block,
    u8 tag;
    u8 data[126];
    u8 checksum;
  );
};
static_assert(size_of(struct edid_extension) == size_of(struct edid_block),
              "EDID Extension Block size must be 128 bytes");

#endif // __DDC_ID__EDID_EXTENSION_STRUCT_H
