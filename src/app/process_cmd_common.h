#ifndef __PROCESS_CMD_COMMON_H
#define __PROCESS_CMD_COMMON_H

#include <vi-lib/compiler/attributes.h>
#include <vi-lib/compiler/types.h>

#include "ddc/type.h"
#include "ddc/ci/cmd_code.h"
#include "ddc/ci/vcp_op_code.h"

struct processor;
struct ddcci_cmd;
struct ddcci_vcp_op;
struct reporter_tree_syntax;

bool
process_cmd_ensure_caps(struct processor *proc, bool required);

extern_inline char const *
rp_ddc_type(ddc_type type);

extern_inline ddcci_cmd_code
rp_cmd_code(struct ddcci_cmd const *cmd);

extern_inline char const *
rp_cmd_name(struct ddcci_cmd const *cmd);

extern_inline ddcci_vcp_op_code
rp_vcp_op_code(struct ddcci_vcp_op const *op);

extern_inline char const *
rp_vcp_op_name(struct ddcci_vcp_op const *op);

extern_inline char const *
rp_vcp_op_type_name(struct ddcci_vcp_op const *op);

extern_inline char const *
rp_vcp_op_function_name(struct ddcci_vcp_op const *op);

bool
rp_format_nc_values(u8 const *values, usize nvalues, char **out_string);

extern_inline u16
rp_normalize_nc_value(u16 value);

extern_inline struct reporter_tree_syntax const *
rp_default_tree_syntax();

extern_inline struct reporter_tree_syntax const *
rp_verbose_tree_syntax();

#endif // __PROCESS_CMD_COMMON_H