#ifndef __DDC_CI__CAPS_CMDS_STRUCT_H
#define __DDC_CI__CAPS_CMDS_STRUCT_H

#include <vi-lib/containers/array.h>

struct ddcci_cmd;

struct ddcci_caps_cmd_it {
  struct ddcci_cmd const *cmd;
};

struct_array(ddcci_caps_cmds, struct ddcci_caps_cmd_it);

#endif // __DDC_CI__CAPS_CMDS_STRUCT_H
