#include "process_cmd_common.h"
#include "processor_struct.h"
#include "args.h"
#include "cache.h"
#include "report.h"

#include "ddc/ci_dev.h"
#include "ddc/ci/cmd_lut.h"
#include "ddc/ci/cmd_struct.h"
#include "ddc/ci/vcp_op_lut.h"
#include "ddc/ci/vcp_op_struct.h"

#include <vi-lib/vi-lib.h>

#define __NA "N/A"

bool
process_cmd_ensure_caps(struct processor *proc, bool required)
{
  struct ddcci_dev *dev = &proc->dev;
  i32               rc;

  rc = arg__force() ? -1 : cache_load(dev);
  if (rc < 0) {
    /* DEVNOTE:
       Reading the capabilities string over 100 kHz I2C requires multiple
       32-byte round-trips (~0.5..1.5 s per display), which is the primary
       reason for both multithreading and EDID-keyed disk caching. */
    rc = ddcci_dev_demand_caps(dev);
    if (rc < 0) {
      if (required && !arg__force()) {
        if (arg__verbose()) {
          report(proc->rp, "/dev/i2c-%u: failed to get capabilities; %s (%d)\n",
                 ddcci_dev_num(dev), strerror(-rc), -rc);
        }
        return false;
      }
      return true;
    }

    if (!arg__force())
      cache_store(dev);
  }
  return true;
}

char const *
rp_ddc_type(ddc_type type)
{
  switch (type) {
    case DDC_TYPE_DDC:  return "DDC";
    case DDC_TYPE_EDDC: return "E-DDC";
    default:            return "Non-DDC";
  }
}

ddcci_cmd_code
rp_cmd_code(struct ddcci_cmd const *cmd)
{ return ddcci_cmd_lut_code_of(cmd); }

char const *
rp_cmd_name(struct ddcci_cmd const *cmd)
{ return cmd->name ?: __NA; }

ddcci_vcp_op_code
rp_vcp_op_code(struct ddcci_vcp_op const *op)
{ return ddcci_vcp_op_lut_code_of(op); }

char const *
rp_vcp_op_name(struct ddcci_vcp_op const *op)
{
  if (ddcci_vcp_op_is_std(op))
    return op->name ?: __NA;
  else
    return "Manufacturer Specific";
}

char const *
rp_vcp_op_type_name(struct ddcci_vcp_op const *op)
{
  switch (ddcci_vcp_op_type(op)) {
    case DDCCI_VCP_OP_RO: return "Read Only";
    case DDCCI_VCP_OP_WO: return "Write Only";
    case DDCCI_VCP_OP_RW: return "Read Write";
    default:              return __NA;
  }
}

char const *
rp_vcp_op_function_name(struct ddcci_vcp_op const *op)
{
  switch (ddcci_vcp_op_function(op)) {
    case DDCCI_VCP_OP_Continuous:    return "Continuous";
    case DDCCI_VCP_OP_NonContinuous: return "Non-Continuous";
    case DDCCI_VCP_OP_Table:         return "Table";
    default:                         return __NA;
  }
}

bool
rp_format_nc_values(u8 const *values, usize nvalues, char **out_string)
{
  char *string;

  assert(values);
  assert(nvalues);
  assert(out_string);

  if (!*out_string && !malloc_n_at(out_string, 256 * 5))
    return false;

  string  = *out_string;
  string += snprintf(string, 5, "0x%02X", values[0]);
  for (usize i = 1; i < nvalues; ++i) {
    *string++ = ' ';
     string  += snprintf(string, 5, "0x%02X", values[i]);
  }
  *string = '\0';
  return true;
}

u16
rp_normalize_nc_value(u16 value)
{
  /* Some monitors mirror the SL byte into SH (e.g. 0x1111 for HDMI-1) or place
     status flags in SH on single-byte Non-Continuous VCP controls. */
  return (value > 0xFF) ? (value & 0xFF) : value;
}

struct reporter_tree_syntax const *
rp_default_tree_syntax()
{
  static struct reporter_tree_syntax const __rpts = {
    .node               = "    ",
    .last_node          = "    ",
    .link               = "    ",
    .last_link          = "    ",
    .backtrack_new_line = false,
  };
  return &__rpts;
}

struct reporter_tree_syntax const *
rp_verbose_tree_syntax()
{
  static struct reporter_tree_syntax const __rpts = {
    .node               = "|-- ",
    .last_node          = "'-- ",
    .link               = "|   ",
    .last_link          = "    ",
    .backtrack_new_line = true
  };
  return &__rpts;
}