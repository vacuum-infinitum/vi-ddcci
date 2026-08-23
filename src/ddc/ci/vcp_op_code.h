#ifndef __DDC_CI__VCP_OP_CODE_H
#define __DDC_CI__VCP_OP_CODE_H

#include <vi-lib/compiler/types.h>
#include <vi-lib/compiler/attributes.h>

typedef u8 ddcci_vcp_op_code;
#define DDCCI_VCP_OP_CODE_STD_COUNT 0x00E0
#define DDCCI_VCP_OP_CODE_MAX_COUNT 0x0100

static __always_inline bool
ddcci_vcp_op_code_is_std(ddcci_vcp_op_code code)
{
  return code < DDCCI_VCP_OP_CODE_STD_COUNT;
}

#endif // __DDC_CI__VCP_OP_CODE_H
