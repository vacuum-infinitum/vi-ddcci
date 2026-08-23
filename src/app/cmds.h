#ifndef __APP__CMDS_H
#define __APP__CMDS_H

#include "ddc/ci/vcp_op_code.h"

#include <vi-lib/containers/optional.h>
#include <vi-lib/containers/array.h>

typedef u32 cmd_code;
#define CMD_NONE          0x00
#define CMD_PROBE         0x01
#define CMD_CAPABILITIES  0x02
#define CMD_VCP           0x03

struct cmd_vcp_op {
  ddcci_vcp_op_code code;
  opt(u16)          set_value;
};

struct_array(cmd_vcp, struct cmd_vcp_op);

#endif // __APP__CMDS_H
