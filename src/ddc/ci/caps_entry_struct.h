#ifndef __DDC_CI__CAPS_ENTRY_STRUCT_H
#define __DDC_CI__CAPS_ENTRY_STRUCT_H

#include "caps_entry_id.h"
#include "caps_cmds_struct.h"
#include "caps_vcp_struct.h"

#include <vi-lib/containers/string_view.h>

struct ddcci_caps_entry {
  struct string_view  tag;
  struct string_view  value;

  ddcci_caps_entry_id id;
  union {
    struct ddcci_caps_cmds value_cmds;
    struct ddcci_caps_vcp  value_vcp;
  };
};

#endif // __DDC_CI__CAPS_ENTRY_STRUCT_H
