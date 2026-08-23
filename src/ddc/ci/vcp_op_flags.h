#ifndef __DDC_CI__VCP_OP_FLAGS_H
#define __DDC_CI__VCP_OP_FLAGS_H

#include <vi-lib/compiler/types.h>
#include <vi-lib/compiler/attributes.h>

typedef u8 ddcci_vcp_op_flags;
#define DDCCI_VCP_OP_NONE           0b00000000

#define DDCCI_VCP_OP_TYPE_MASK      0b00000011
# define DDCCI_VCP_OP_RO            0b00000001
# define DDCCI_VCP_OP_WO            0b00000010
# define DDCCI_VCP_OP_RW            0b00000011

#define DDCCI_VCP_OP_FUNCTION_MASK  0b00001100
# define DDCCI_VCP_OP_Continuous    0b00000100
# define DDCCI_VCP_OP_NonContinuous 0b00001000
# define DDCCI_VCP_OP_Table         0b00001100

#endif // __DDC_CI__VCP_OP_FLAGS_H
