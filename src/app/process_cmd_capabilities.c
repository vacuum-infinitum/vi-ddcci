#include "process_cmd_common.h"
#include "processor_struct.h"
#include "args.h"
#include "report.h"

#include "ddc/ci_dev.h"
#include "ddc/ci/caps_cmds.h"
#include "ddc/ci/caps_cmds_struct.h"
#include "ddc/ci/caps_vcp.h"
#include "ddc/ci/caps_vcp_struct.h"
#include "ddc/ci/cmd_lut.h"
#include "ddc/ci/cmd_struct.h"
#include "ddc/ci/vcp_op_lut.h"
#include "ddc/ci/vcp_op_struct.h"

void
process_cmd_capabilities(struct processor *proc)
{
  if (!process_cmd_ensure_caps(proc, true))
    return;

  struct ddcci_dev     *dev     = &proc->dev;
  struct reporter      *rp      =  proc->rp;
  struct reporter_tree *rp_tree = report_tree("/dev/i2c-%u", ddcci_dev_num(dev));

  if (!arg__verbose()) {
    struct string_view caps_sv = ddcci_dev_caps_string_view(dev);

    report_node(rp_tree, "%.*s", sv_pr_arg(&caps_sv));
    report_consume_tree(rp, rp_tree, rp_default_tree_syntax());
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
                    rp_cmd_code(cmd), rp_cmd_name(cmd));
      }
    }

    if (identified.vcp) {
      struct reporter_node     *rp_vcp;
      struct ddcci_caps_vcp_it *it;

      bool has_get_vcp = !identified.cmds
        || (ddcci_caps_cmds_test(identified.cmds, DDCCI_CMD_REQ_get_vcp_feature)
            && ddcci_caps_cmds_test(identified.cmds, DDCCI_CMD_RSP_get_vcp_feature));

      u8    nc_values[256];
      char *nc_values_s = nullptr;

      rp_vcp = report_node(rp_tree, "VCP Operations");
      array_for_each(it, identified.vcp) {
        struct ddcci_vcp_op  const *vcp_op = it->op;
        struct reporter_node       *rp_vcp_op;

        if (!vcp_op)
          continue;

        bool const readable        = ddcci_vcp_op_readable(vcp_op);
        bool const writable        = ddcci_vcp_op_writable(vcp_op);
        bool const continuous      = ddcci_vcp_op_is_continuous(vcp_op);
        bool const non_continuous  = ddcci_vcp_op_is_non_continuous(vcp_op);
        bool       has_nc_values_s = false;

        bool has_cur_value = false;
        u16  cur_value     = type_max_v(u16);
        u16  max_value     = type_max_v(u16);

        if (readable && has_get_vcp) {
          i32 rc = ddcci_dev_cmd__get_vcp_feature(dev, ddcci_vcp_op_lut_code_of(vcp_op),
                                                  &cur_value, &max_value);
          if (rc >= 0) {
            has_cur_value = true;
            if (non_continuous) {
              cur_value = rp_normalize_nc_value(cur_value);
              max_value = rp_normalize_nc_value(max_value);
            }
          }
        }

        if (non_continuous) {
          usize nc_values_n = ddcci_caps_vcp_it_parse_nc_values(it, nc_values);
          has_nc_values_s   = nc_values_n > 0
                           && rp_format_nc_values(nc_values, nc_values_n, &nc_values_s);
        }

        rp_vcp_op = report_node(rp_vcp, "[0x%02x] %s",
                                rp_vcp_op_code(vcp_op), rp_vcp_op_name(vcp_op));

        report_node(rp_vcp_op, "Type:     %s", rp_vcp_op_type_name(vcp_op));
        report_node(rp_vcp_op, "Function: %s", rp_vcp_op_function_name(vcp_op));

        if (continuous && has_cur_value) {
          if (writable)
            report_node(rp_vcp_op, "Values:   0..%u (0x0000..0x%04X)", max_value, max_value);
          report_node(rp_vcp_op, "Current:  %u (0x%04X)", cur_value, cur_value);
        } else
        if (non_continuous) {
          if (writable && has_nc_values_s)
            report_node(rp_vcp_op, "Values:   %s", nc_values_s);
          else
          if (writable && has_cur_value)
            report_node(rp_vcp_op, "Values:   0..%u (0x00..0x%02X)", max_value, max_value);
          if (has_cur_value)
            report_node(rp_vcp_op, "Current:  %u (0x%02X)", cur_value, cur_value);
        }
      }

      if (nc_values_s)
        free(nc_values_s);
    }

    report_consume_tree(rp, rp_tree, rp_verbose_tree_syntax());
  }
}
