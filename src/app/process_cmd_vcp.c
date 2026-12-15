#include "process_cmd_common.h"
#include "processor_struct.h"
#include "args.h"
#include "report.h"

#include "ddc/ci_dev.h"
#include "ddc/ci/caps_cmds.h"
#include "ddc/ci/caps_vcp.h"
#include "ddc/ci/caps_vcp_struct.h"
#include "ddc/ci/vcp_op_lut.h"
#include "ddc/ci/vcp_op_struct.h"

static u16
step_nc_value(u8 const *values, usize count, u16 cur_value, u16 step, bool forward)
{
  usize cur_idx = count;
  usize shift   = step % count;
  usize new_idx;

  for (usize i = 0; i < count; ++i) {
    if (values[i] == cur_value) {
      cur_idx = i;
      break;
    }
  }

  /* If the monitor reports an unlisted current value, start from either
     end of the advertised discrete list rather than failing. */
  if (cur_idx == count)
    new_idx = forward ? 0 : (count - 1);
  else if (forward)
    new_idx = (cur_idx + shift) % count;
  else
    new_idx = (cur_idx + count - shift) % count;

  return values[new_idx];
}

/* Executes requested VCP operations (`get` or `set`) on a single DDC/CI device:
   1. Verifies the monitor advertises Get/Set VCP Feature commands in `cmds()`
      (unless `--force` is active).
   2. For each requested VCP opcode:
      - Validates opcode presence, read/write permissions, and eligibility for
        relative (`+`/`-`) adjustments against `vcp()` capabilities (skipped
        when `--force` is active).
      - Reads the current (and maximum) value via `Get VCP Feature` whenever
        the control is readable or `--force` is active. Under `--force`, a
        failed read during `set` treats the control as write-only (allowing
        absolute `set`, while rejecting relative adjustments).
      - Resolves the target value:
        * Absolute (`=<val>`): validates `[0..max]` (Continuous) or discrete
          `vcp()` membership (Non-Continuous) unless `--force` is active.
        * Relative (`=+<val>` / `=-<val>`): saturates arithmetic sum/difference
          to `[0..max]` for Continuous controls, or steps through discrete
          `vcp()` values as a circular ring for Non-Continuous controls.
      - Sends `Set VCP Feature` if `--force` is active, the control is
        write-only, or the new value differs from the current value, then
        formats the result tree. */
void
process_cmd_vcp(struct processor *proc)
{
  if (!arg__force() && !process_cmd_ensure_caps(proc, true))
    return;

  struct ddcci_dev     *dev = &proc->dev;
  struct reporter      *rp  =  proc->rp;
  struct reporter_tree *rp_tree;

  struct ddcci_caps_vcp  const *caps_vcp    = ddcci_dev_caps_vcp(dev);
  struct cmd_vcp_op_span const  cmd_vcp_ops = arg__cmd_vcp_ops();
  struct cmd_vcp_op      const *cmd_vcp_op  = nullptr;

  u8    vcp_op_nc_values[256];
  char *vcp_op_nc_values_s = nullptr;

  /* Verify the device advertises Get/Set VCP Feature in `cmds()` */
  if (!arg__force()) {
    struct ddcci_caps_cmds const *cmds = ddcci_dev_caps_cmds(dev);

    bool has_cmds = cmds
      && ddcci_caps_cmds_test(cmds, DDCCI_CMD_REQ_get_vcp_feature)
      && ddcci_caps_cmds_test(cmds, DDCCI_CMD_RSP_get_vcp_feature)
      && ddcci_caps_cmds_test(cmds, DDCCI_CMD_REQ_set_vcp_feature);
    if (!has_cmds) {
      report(rp, "/dev/i2c-%u: not capable of executing vcp commands\n",
             ddcci_dev_num(dev));
      return;
    }
  }

  rp_tree = report_tree("/dev/i2c-%u", ddcci_dev_num(dev));
  span_for_each(cmd_vcp_op, &cmd_vcp_ops) {
    ddcci_vcp_op_code const  code      = cmd_vcp_op->code;
    cmd_vcp_set_mode  const  set_mode  = cmd_vcp_op->set_mode;
    u16               const *set_value = opt_try_get(&cmd_vcp_op->set_value);

    struct ddcci_caps_vcp_it const *caps_vcp_it        = caps_vcp    ? ddcci_caps_vcp_find(caps_vcp, code) : nullptr;
    struct ddcci_vcp_op      const *vcp_op             = caps_vcp_it ? caps_vcp_it->op                     : nullptr;
    usize                           vcp_op_nc_values_n = 0;
    struct reporter_node           *rp_vcp_op;

    bool const force          = arg__force();
    bool const continuous     = vcp_op && ddcci_vcp_op_is_continuous(vcp_op);
    bool const non_continuous = vcp_op && ddcci_vcp_op_is_non_continuous(vcp_op);
    bool const readable       = vcp_op && ddcci_vcp_op_readable(vcp_op);
    bool const writable       = vcp_op && ddcci_vcp_op_writable(vcp_op);
    bool const absolute       = set_mode == CMD_VCP_SET_ABS;
    int  const pr_hex_w       = non_continuous ? 2 : 4;

    bool has_cur_value = false;
    u16  cur_value     = type_max_v(u16);
    u16  max_value     = type_max_v(u16);
    u16  new_value     = 0;
    i32  rc            = -1;

    if (caps_vcp_it)
      vcp_op_nc_values_n = ddcci_caps_vcp_it_parse_nc_values(caps_vcp_it, vcp_op_nc_values);

    /* Validate opcode support, read/write permissions, and prerequisites for
       relative adjustments against `vcp()` capabilities */
    if (!force) {
      char const *err = nullptr;
      if      (!vcp_op)                        err = "not supported";
      else if (!continuous && !non_continuous) err = "not continuous or non-continuous";
      else if (!readable   && !set_value)      err = "write only";
      else if (!writable   &&  set_value)      err = "read only";
      else if (!absolute   &&  set_value) {
        if      (!readable)
          err = "write only (cannot compute relative value)";
        else if (non_continuous && !vcp_op_nc_values_n)
          err = "missing discrete non-continuous values for relative cycling";
      }

      if (err) {
        rp_vcp_op = report_node(rp_tree,
          "[0x%02x] control is %s",
          code, err
        );
        goto __verbose;
      }
    }

    /* Read current and maximum values whenever the control is readable or `--force`
       is active. Under `--force`, a failed read during a `set` is tolerated by
       treating the control as write-only (`has_cur_value == false`). */
    if (readable || force) {
      rc = ddcci_dev_cmd__get_vcp_feature(dev, code, &cur_value, &max_value);
      if (!(rc < 0)) {
        has_cur_value = true;
        if (non_continuous)
          cur_value = rp_normalize_nc_value(cur_value);
      } else
      if (!force || !set_value) {
        rp_vcp_op = report_node(rp_tree,
          "[0x%02x] failed to get value; %s (%d)",
          code, strerror(-rc), -rc
        );
        goto __verbose;
      }
    }

    /* Pure `get` operation: report the retrieved value and finish. */
    if (!set_value) {
      rp_vcp_op = report_node(rp_tree,
        "[0x%02x] %u (0x%0*X)",
        code, cur_value, pr_hex_w, cur_value
      );
      goto __verbose;
    }

    /* Relative adjustment `=+/-<set_value>` requires a valid baseline `cur_value`. */
    if (!absolute && !has_cur_value) {
      rp_vcp_op = report_node(rp_tree,
        "[0x%02x] failed to get current value for relative adjustment; %s (%d)",
        code, strerror(-rc), -rc
      );
      goto __verbose;
    }

    /* Validate absolute target values against `[0..max]` (Continuous) or the
       parsed discrete whitelist (Non-Continuous) when not forcing. */
    if (!force && absolute) {
      char const *err = nullptr;
      if (continuous && has_cur_value) {
        if (*set_value > max_value)
          err = "out of range";
      } else
      if (non_continuous && vcp_op_nc_values_n) {
        usize i;
        for (i = 0; i < vcp_op_nc_values_n; ++i) {
          if (vcp_op_nc_values[i] == *set_value)
            break;
        }
        if (i == vcp_op_nc_values_n)
          err = "not supported";
      }
      if (err) {
        rp_vcp_op = report_node(rp_tree,
          "[0x%02x] value %u (0x%0*X) is %s",
          code, *set_value, pr_hex_w, *set_value, err
        );
        goto __verbose;
      }
    }

    /* Compute the target value: direct assignment for absolute sets, ring cycling
       for Non-Continuous controls, or saturating arithmetic for Continuous controls. */
    if (absolute) {
      new_value = *set_value;
    } else
    if (non_continuous) {
      if (!vcp_op_nc_values_n) {
        rp_vcp_op = report_node(rp_tree,
          "[0x%02x] missing discrete non-continuous values for relative cycling",
          code
        );
        goto __verbose;
      }
      new_value = step_nc_value(vcp_op_nc_values, vcp_op_nc_values_n,
                                cur_value, *set_value,
                                set_mode == CMD_VCP_SET_INC);
    } else {
      if (set_mode == CMD_VCP_SET_INC) {
        if (__builtin_add_overflow(cur_value, *set_value, &new_value) || new_value > max_value)
          new_value = max_value;
      } else {
        if (__builtin_sub_overflow(cur_value, *set_value, &new_value))
          new_value = 0;
      }
    }

    /* Send `Set VCP Feature` only if forced, write-only, or the value actually changed. */
    if (force || !has_cur_value || new_value != cur_value) {
      rc = ddcci_dev_cmd__set_vcp_feature(dev, code, new_value);
      if (rc < 0) {
        rp_vcp_op = report_node(rp_tree,
          "[0x%02x] failed to set value %u (0x%0*X); %s (%d)",
          code, new_value, pr_hex_w, new_value, strerror(-rc), -rc
        );
        goto __verbose;
      }
    }

    if (has_cur_value) {
      rp_vcp_op = report_node(rp_tree,
        "[0x%02x] %u -> %u (0x%0*X -> 0x%0*X)",
        code, cur_value, new_value, pr_hex_w, cur_value, pr_hex_w, new_value
      );
    } else {
      rp_vcp_op = report_node(rp_tree,
        "[0x%02x] %u (0x%0*X)",
        code, new_value, pr_hex_w, new_value
      );
    }

  __verbose:
    if (arg__verbose() && vcp_op) {
      report_node(rp_vcp_op, "Name: %s", rp_vcp_op_name(vcp_op));

      if (continuous && has_cur_value)
        report_node(rp_vcp_op, "Values: 0..%u (0x0000..0x%04X)",
                    max_value, max_value);
      else
      if (non_continuous && vcp_op_nc_values_n
       && rp_format_nc_values(vcp_op_nc_values, vcp_op_nc_values_n, &vcp_op_nc_values_s))
        report_node(rp_vcp_op, "Values: %s", vcp_op_nc_values_s);
    }
  }

  free(vcp_op_nc_values_s);

  report_consume_tree(rp, rp_tree,
    arg__verbose()
      ? rp_verbose_tree_syntax()
      : rp_default_tree_syntax());
}
