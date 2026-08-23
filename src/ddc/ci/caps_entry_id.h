#ifndef __DDC_CI__CAPS_ENTRY_ID_H
#define __DDC_CI__CAPS_ENTRY_ID_H

#include <vi-lib/compiler/types.h>

typedef u8 ddcci_caps_entry_id;
#define DDCCI_CAPS_ENTRY_UNKNOWN     0b00000000
#define DDCCI_CAPS_ENTRY_prot        0b00000001
#define DDCCI_CAPS_ENTRY_type        0b00000010
#define DDCCI_CAPS_ENTRY_model       0b00000100
#define DDCCI_CAPS_ENTRY_cmds        0b00001000
#define DDCCI_CAPS_ENTRY_vcp         0b00010000
#define DDCCI_CAPS_ENTRY_mccs_ver    0b00100000
#define DDCCI_CAPS_ENTRIES_MIN_COUNT 6

/* Mandatory capability string entries according to
   DDC/CI Standard v1.1 section 6.7.3 */
#define DDCCI_CAPS_ENTRIES_MANDATORY \
  (DDCCI_CAPS_ENTRY_prot             \
  |DDCCI_CAPS_ENTRY_type             \
  |DDCCI_CAPS_ENTRY_model            \
  |DDCCI_CAPS_ENTRY_cmds             \
  |DDCCI_CAPS_ENTRY_vcp              \
  |DDCCI_CAPS_ENTRY_mccs_ver)

#endif // __DDC_CI__CAPS_ENTRY_ID_H
