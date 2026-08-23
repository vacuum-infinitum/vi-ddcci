#ifndef __DDC_ID__EDID_BASE_STRUCT_H
#define __DDC_ID__EDID_BASE_STRUCT_H

#include "edid_block_struct.h"

/* EDID Base Block header to match */
#define EDID_BASE_HEADER \
  { 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00 }

/* DEVNOTE:
     For now I don't care about contents of EDID Base Block
     structure, as my goal is to implement DDC/CI.
     That being said, unused bytes are named `__ph_N[size]` */
/* EDID Base Block structure */
struct edid_base {
  struct_group(block,
    u8 header[8];         /* `EDID_BASE_HEADER`                  */
    u8 manufacturer[2];   /* ISA 3-character ID Code             */
    u8 product_code[2];   /* Vendor assigned code                */
    u8 serial_number[4];  /* 32-bit serial number                */
    u8 manufacture_week;  /* Manufacture Week or Model Year Flag */
    u8 manufacture_year;  /* Manufacture Year or Model Year      */
    u8 version;           /* Version of EDID Structure           */
    u8 revision;          /* Revision of EDID Structure          */
    u8 __ph_1[5];         /* Basic Display Parameters & Features */
    u8 __ph_2[10];        /* Color Characteristics               */
    u8 __ph_3[3];         /* Established Timings                 */
    u8 __ph_4[16];        /* Standard Timings                    */
    u8 __ph_5[72];        /* 18 Byte Data Blocks                 */
    u8 extensions_count;  /* Extension Block Count               */
    u8 checksum;          /* mod 256 sum shall equal zero        */
  );
};
static_assert(size_of(struct edid_base) == size_of(struct edid_block),
              "EDID Base Block size must be 128 bytes");

#endif // __DDC_ID__EDID_BASE_STRUCT_H
