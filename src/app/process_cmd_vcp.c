#include "processor_struct.h"
#include "args.h"
#include "report.h"

#include "ddc/ci_dev.h"
#include "ddc/ci/caps_cmds.h"
#include "ddc/ci/caps_vcp.h"
#include "ddc/ci/caps_vcp_struct.h"
#include "ddc/ci/vcp_op_struct.h"
#include "ddc/ci/vcp_op_lut.h"

#define __NA "N/A"

static always_inline char const *
__rp_vcp_op_name(struct ddcci_vcp_op const *op)
{
  if (ddcci_vcp_op_is_std(op))
    return op->name ?: __NA;
  else
    return "Manufacturer Specific";
}

static struct reporter_tree_syntax const __not_verbose_rpts = {
  .node      = "    ",
  .last_node = "    ",
  .link      = "    ",
  .last_link = "    ",
};

/* Executes requested VCP operations (`get` or `set`) on a single DDC/CI device:
   1. Verifies the monitor advertises Get/Set VCP Feature commands in `cmds()`
      (unless `--force` is active).
   2. For each requested VCP opcode:
      - Validates opcode presence, read/write permissions, and eligibility for
        relative (`+`/`-`) adjustments against `vcp()` capabilities.
      - Reads the current (and maximum) value via `Get VCP Feature` whenever
        the control is readable.
      - Resolves the target value:
        * Absolute (`=<val>`): validates `[0..max]` (Continuous) or discrete
          `vcp()` membership (Non-Continuous).
        * Relative (`=+<val>` / `=-<val>`): clamps arithmetic sum/difference to
          `[0..max]` for Continuous controls, or steps through discrete `vcp()`
          values as a circular ring for Non-Continuous controls.
      - Sends `Set VCP Feature` only if the control is write-only or the new
        value differs from the current value, then formats the result tree. */
void
process_cmd_vcp(struct processor *proc)
{
  struct ddcci_dev             *dev        = &proc->dev;
  struct reporter              *rp         =  proc->rp;
  struct reporter_tree         *rp_tree;
  struct ddcci_caps_cmds const *caps_cmds  =  ddcci_dev_caps_cmds(dev);
  struct ddcci_caps_vcp  const *caps_vcp   =  ddcci_dev_caps_vcp(dev);
  struct cmd_vcp         const *cmd_vcp    =  arg__cmd_vcp();
  struct cmd_vcp_op      const *cmd_vcp_it =  nullptr;

  if (!arg__force()) {
    bool has_cmds = caps_cmds
      && ddcci_caps_cmds_test(caps_cmds, DDCCI_CMD_REQ_get_vcp_feature)
      && ddcci_caps_cmds_test(caps_cmds, DDCCI_CMD_RSP_get_vcp_feature)
      && ddcci_caps_cmds_test(caps_cmds, DDCCI_CMD_REQ_set_vcp_feature);
    if (!has_cmds) {
      report(rp, "/dev/i2c-%u: not capable of executing vcp commands\n",
             ddcci_dev_num(dev));
      return;
    }
  }

  rp_tree = report_tree("/dev/i2c-%u", ddcci_dev_num(dev));
  array_for_each(cmd_vcp_it, cmd_vcp) {
    ddcci_vcp_op_code        const  code        = cmd_vcp_it->code;
    cmd_vcp_set_mode         const  set_mode    = cmd_vcp_it->set_mode;
    u16                      const *set_value   = opt_try_get(&cmd_vcp_it->set_value);
    struct ddcci_caps_vcp_it const *caps_vcp_it = caps_vcp    ? ddcci_caps_vcp_find(caps_vcp, code) : nullptr;
    struct ddcci_vcp_op      const *vcp_op      = caps_vcp_it ? caps_vcp_it->op                     : nullptr;
    struct string_view       const  nc_values   = caps_vcp_it ? caps_vcp_it->nc_values              : make_sv_empty();
    struct reporter_node           *rp_vcp_op;

    bool continuous     = arg__force() || (vcp_op && ddcci_vcp_op_is_continuous(vcp_op));
    bool non_continuous = arg__force() || (vcp_op && ddcci_vcp_op_is_non_continuous(vcp_op));
    bool readable       = arg__force() || (vcp_op && ddcci_vcp_op_readable(vcp_op));
    bool writable       = arg__force() || (vcp_op && ddcci_vcp_op_writable(vcp_op));
    bool set_absolute   = set_mode == CMD_VCP_SET_ABS;

    u16 cur_value = type_max_v(u16);
    u16 max_value = type_max_v(u16);
    u16 new_value;
    i32 rc;

    if (!arg__force()) {
      char const *err = nullptr;
           if (!vcp_op)                        err = "not supported";
      else if (!continuous && !non_continuous) err = "not continuous or non-continuous";
      else if (!readable   && !set_value)      err = "write only";
      else if (!writable   &&  set_value)      err = "read only";
      else if (!set_absolute) {
        if (!readable)
          err = "write only (cannot compute relative value)";
        else
        if (non_continuous && sv_empty(&nc_values))
          err = "missing discrete non-continuous values for relative cycling";
      }

      if (err) {
        rp_vcp_op = report_node(rp_tree, "[0x%02x] control is %s", code, err);
        goto __verbose;
      }
    }

    if (readable) {
      rc = ddcci_dev_cmd__get_vcp_feature(dev, code, &cur_value, &max_value);
      if (rc < 0) {
        rp_vcp_op = report_node(rp_tree, "[0x%02x] failed to get value; %s (%d)",
                                code, strerror(-rc), -rc);
        goto __verbose;
      }
    }
    if (!set_value) {
      rp_vcp_op = report_node(rp_tree, "[0x%02x] %u (0x%02x)",
                              code, cur_value, cur_value);
      goto __verbose;
    }

    if (!arg__force() && set_absolute) {
      char const *err = nullptr;
      if (continuous && readable) {
        if (*set_value > max_value)
          err = "out of range";
      } else
      if (non_continuous) {
        if (!ddcci_caps_vcp_it_test_nc_value(caps_vcp_it, *set_value))
          err = "not supported";
      }

      if (err) {
        rp_vcp_op = report_node(rp_tree, "[0x%02x] value %u (0x%02x) is %s",
                                code, *set_value, *set_value, err);
        goto __verbose;
      }
    }

    if (set_mode == CMD_VCP_SET_ABS) {
      new_value = *set_value;
    } else
    if (continuous) {
      if (set_mode == CMD_VCP_SET_INC) {
        u32 sum   = (u32)(cur_value) + (u32)(*set_value);
        new_value = (u16)(min(sum, (u32)(max_value)));
      } else {
        new_value = cur_value > *set_value
                  ? cur_value - *set_value
                  : 0;
      }
    } else
    if (non_continuous && caps_vcp_it) {
      bool forward = (set_mode == CMD_VCP_SET_INC);
      if (!ddcci_caps_vcp_it_step_nc_value(caps_vcp_it, cur_value, *set_value, forward, &new_value)) {
        rp_vcp_op = report_node(rp_tree, "[0x%02x] failed to cycle discrete non-continuous values",
                                code);
        goto __verbose;
      }
    } else {
      if (set_mode == CMD_VCP_SET_INC) {
        u32 sum   = (u32)(cur_value) + (u32)(*set_value);
        new_value = (u16)(min(sum, (u32)(max_value)));
      } else {
        new_value = cur_value > *set_value
                  ? cur_value - *set_value
                  : 0;
      }
    }

    if (!readable || new_value != cur_value) {
      rc = ddcci_dev_cmd__set_vcp_feature(dev, code, new_value);
      if (rc < 0) {
        rp_vcp_op = report_node(rp_tree, "[0x%02x] failed to set value %u (0x%02x); %s (%d)",
                                code, new_value, new_value, strerror(-rc), -rc);
        goto __verbose;
      }
    }

    rp_vcp_op = report_node(rp_tree, "[0x%02x] %u -> %u (0x%02x -> 0x%02x)",
                            code, cur_value, new_value, cur_value, new_value);

  __verbose:
    if (arg__verbose()) {
      if (vcp_op) {
        report_node(rp_vcp_op, "Name: %s", __rp_vcp_op_name(vcp_op));

        if (continuous)
          report_node(rp_vcp_op, "Values: 0..%u (0x0000..0x%04x)",
                      max_value, max_value);
        else
        if (non_continuous && !sv_empty(&nc_values))
          report_node(rp_vcp_op, "Values: %.*s", sv_pr_arg(&nc_values));
        else
          report_node(rp_vcp_op, "Values: %s", __NA);
      }
      continue;
    }
  }

  report_consume_tree(rp, rp_tree, !arg__verbose() ? &__not_verbose_rpts : nullptr);
}
