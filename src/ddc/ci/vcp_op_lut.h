#ifndef __DDC_CI__VCP_OP_DEF_LUT_H
#define __DDC_CI__VCP_OP_DEF_LUT_H

#include "vcp_op_code.h"

struct ddcci_vcp_op;

struct ddcci_vcp_op const *
ddcci_vcp_op_lut_at(ddcci_vcp_op_code code);

ddcci_vcp_op_code
ddcci_vcp_op_lut_code_of(struct ddcci_vcp_op const *vcp_op);

bool
ddcci_vcp_op_is_std(struct ddcci_vcp_op const *vcp_op);

#endif // __DDC_CI__VCP_OP_DEF_LUT_H
