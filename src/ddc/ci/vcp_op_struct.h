#ifndef __DDC_CI__VCP_OP_STRUCT_H
#define __DDC_CI__VCP_OP_STRUCT_H

#include "vcp_op_flags.h"

#include <vi-lib/compiler/attributes.h>

struct ddcci_vcp_op {
  ddcci_vcp_op_flags         const flags;
  char               const * const name;
};

static __always_inline
bool
ddcci_vcp_op_is_undefined(struct ddcci_vcp_op const *op)
{
  return op->flags == DDCCI_VCP_OP_NONE;
}

static __always_inline
ddcci_vcp_op_flags
ddcci_vcp_op_type(struct ddcci_vcp_op const *op)
{
  return op->flags & DDCCI_VCP_OP_TYPE_MASK;
}

static __always_inline
ddcci_vcp_op_flags
ddcci_vcp_op_function(struct ddcci_vcp_op const *op)
{
  return op->flags & DDCCI_VCP_OP_FUNCTION_MASK;
}

static __always_inline
bool
ddcci_vcp_op_readable(struct ddcci_vcp_op const *op)
{
  return ddcci_vcp_op_type(op) & DDCCI_VCP_OP_RO;
}

static __always_inline
bool
ddcci_vcp_op_writable(struct ddcci_vcp_op const *op)
{
  return ddcci_vcp_op_type(op) & DDCCI_VCP_OP_WO;
}

static __always_inline
bool
ddcci_vcp_op_is_read_only(struct ddcci_vcp_op const *op)
{
  return ddcci_vcp_op_type(op) == DDCCI_VCP_OP_RO;
}

static __always_inline
bool
ddcci_vcp_op_is_write_only(struct ddcci_vcp_op const *op)
{
  return ddcci_vcp_op_type(op) == DDCCI_VCP_OP_WO;
}

static __always_inline
bool
ddcci_vcp_op_is_read_write(struct ddcci_vcp_op const *op)
{
  return ddcci_vcp_op_type(op) == DDCCI_VCP_OP_RW;
}

static __always_inline
bool
ddcci_vcp_op_is_continuous(struct ddcci_vcp_op const *op)
{
  return ddcci_vcp_op_function(op) == DDCCI_VCP_OP_Continuous;
}

static __always_inline
bool
ddcci_vcp_op_is_non_continuous(struct ddcci_vcp_op const *op)
{
  return ddcci_vcp_op_function(op) == DDCCI_VCP_OP_NonContinuous;
}

static __always_inline
bool
ddcci_vcp_op_is_table(struct ddcci_vcp_op const *op)
{
  return ddcci_vcp_op_function(op) == DDCCI_VCP_OP_Table;
}

#endif // __DDC_CI__VCP_OP_STRUCT_H
