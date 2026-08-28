#include "processor_struct.h"
#include "args.h"
#include "report.h"

#include "ddc/ci_dev.h"
#include "ddc/ci/caps_cmds_struct.h"
#include "ddc/ci/caps_vcp_struct.h"
#include "ddc/ci/cmd_lut.h"
#include "ddc/ci/cmd_struct.h"
#include "ddc/ci/vcp_op_lut.h"
#include "ddc/ci/vcp_op_struct.h"

#include <vi-lib/time.h>

#define __NA "N/A"

static __always_inline ddcci_cmd_code
__rp_cmd_code(struct ddcci_cmd const *cmd)
{
  return ddcci_cmd_lut_code_of(cmd);
}

static __always_inline char const *
__rp_cmd_name(struct ddcci_cmd const *cmd)
{
  return cmd->name ?: __NA;
}

static __always_inline ddcci_vcp_op_code
__rp_vcp_op_code(struct ddcci_vcp_op const *op)
{
  return ddcci_vcp_op_lut_code_of(op);
}

static __always_inline char const *
__rp_vcp_op_name(struct ddcci_vcp_op const *op)
{
  if (ddcci_vcp_op_is_std(op))
    return op->name ?: __NA;
  else
    return "Manufacturer Specific";
}

static __always_inline char const *
__rp_vcp_op_type(struct ddcci_vcp_op const *op)
{
  switch (ddcci_vcp_op_type(op)) {
    case DDCCI_VCP_OP_RO: return "Read Only";
    case DDCCI_VCP_OP_WO: return "Write Only";
    case DDCCI_VCP_OP_RW: return "Read Write";
    default:              return __NA;
  }
}

static __always_inline char const *
__rp_vcp_op_function(struct ddcci_vcp_op const *op)
{
  switch (ddcci_vcp_op_function(op)) {
    case DDCCI_VCP_OP_Continuous:    return "Continuous";
    case DDCCI_VCP_OP_NonContinuous: return "Non-Continuous";
    case DDCCI_VCP_OP_Table:         return "Table";
    default:                         return __NA;
  }
}

static struct reporter_tree_syntax const __not_verbose_rpts = {
  .node      = "    ",
  .last_node = "    ",
  .link      = "    ",
  .last_link = "    ",
};

void
process_cmd_capabilities(struct processor *proc)
{
  struct ddcci_dev     *dev = &proc->dev;
  struct reporter      *rp  =  proc->rp;
  struct reporter_tree *rp_tree;

  rp_tree = report_tree("/dev/i2c-%u", ddcci_dev_num(dev));
  if (!arg__verbose()) {
    struct string_view sv = ddcci_dev_caps_string_view(dev);

    report_node(rp_tree, "%.*s", sv_pr_arg(&sv));
    report_consume_tree(rp, rp_tree, &__not_verbose_rpts);
  } else {
    struct ddcci_caps_identified identified;

    ddcci_dev_caps_get_identified(dev, &identified);

    if (identified.prot)
      report_node(rp_tree, "Protocol Class: %.*s", sv_pr_arg(identified.prot));

    if (identified.type)
      report_node(rp_tree, "Display Type:   %.*s", sv_pr_arg(identified.type));

    if (identified.model)
      report_node(rp_tree, "Display Model:  %.*s", sv_pr_arg(identified.model));

    if (identified.mccs_ver)
      report_node(rp_tree, "MCCS Version:   %.*s", sv_pr_arg(identified.mccs_ver));

    if (identified.cmds) {
      struct reporter_node     *rp_cmds;
      struct ddcci_caps_cmd_it *it;

      rp_cmds = report_node(rp_tree, "Monitor Commands");
      array_for_each(it, identified.cmds) {
        struct ddcci_cmd const *cmd = it->cmd;
        if (!cmd)
          continue;

        report_node(rp_cmds, "[0x%02x] %s",
                    __rp_cmd_code(cmd), __rp_cmd_name(cmd));
      }
    }

    if (identified.vcp) {
      struct reporter_node     *rp_vcp;
      struct ddcci_caps_vcp_it *it;

      rp_vcp = report_node(rp_tree, "VCP Operations");
      array_for_each(it, identified.vcp) {
        struct ddcci_vcp_op  const *vcp_op = it->op;
        struct reporter_node       *rp_vcp_op;

        bool readable       = vcp_op && ddcci_vcp_op_readable(vcp_op);
        bool continuous     = vcp_op && ddcci_vcp_op_is_continuous(vcp_op);
        bool non_continuous = vcp_op && ddcci_vcp_op_is_non_continuous(vcp_op);

        u16 cur_value = type_max_v(u16);
        u16 max_value = type_max_v(u16);
        int rc        = -1;

        if (!vcp_op)
          continue;

        if (readable) {
          msleep(42);
          rc = ddcci_dev_cmd__get_vcp_feature(dev, ddcci_vcp_op_lut_code_of(vcp_op),
                                              &cur_value, &max_value);
        }

        rp_vcp_op = report_node(rp_vcp, "[0x%02x] %s",
                                __rp_vcp_op_code(vcp_op), __rp_vcp_op_name(vcp_op));
        report_node(rp_vcp_op, "Type:     %s", __rp_vcp_op_type(vcp_op));
        report_node(rp_vcp_op, "Function: %s", __rp_vcp_op_function(vcp_op));
        if (continuous && !(rc < 0))
          report_node(rp_vcp_op, "Values:   0..%u (0x0000..0x%04x)",
                      max_value, max_value);
        else
        if (non_continuous && !sv_empty(&it->nc_values))
          report_node(rp_vcp_op, "Values:   %.*s", sv_pr_arg(&it->nc_values));
        else
          report_node(rp_vcp_op, "Values:   %s", __NA);
      }
    }

    report_consume_tree(rp, rp_tree, nullptr);
  }
}
