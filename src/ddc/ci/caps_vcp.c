#include "caps_vcp.h"
#include "caps_vcp_struct.h"
#include "vcp_op_lut.h"

#include <vi-lib/utility/xconverter.h>

void
ddcci_caps_vcp_dtor(struct ddcci_caps_vcp *vcp)
{
  array_dtor(vcp);
}

bool
ddcci_caps_vcp_parse(struct ddcci_caps_vcp *vcp,
                     struct string_view vcp_string)
{
  struct ddcci_caps_vcp     temp;
  struct ddcci_caps_vcp_it *last;

  u8          code;
  char const *code_b;
  char const *nc_vals_b, *nc_vals_e;

  char const *it   = sv_it_begin(&vcp_string);
  char const *it_e = sv_it_end(&vcp_string);
  i32         depth;

  if (it == it_e)
    return false;

  temp.size     =
  temp.capacity = DDCCI_VCP_OP_CODE_MAX_COUNT;
  temp.data     = calloc_of_at(temp.data, temp.capacity);
  last          = nullptr;
  do {
    if (isspace(*it)) {
      ++it;
      continue;
    }

    if (*it == '(') {
      if (!last)
        /* non-continuous values must be owned */
        goto err;

      nc_vals_b = ++it;
      depth     = 1;
      for (; it != it_e; ++it) {
        if (*it == '(') ++depth;
        else
        if (*it == ')') --depth;
        if (depth == 0) break;
      }
      if (depth != 0)
        /* unbalanced parentheses */
        goto err;

      nc_vals_e = it++;
      str_range_trim(nc_vals_b, nc_vals_e);

      last->nc_values = make_sv_range(nc_vals_b, nc_vals_e);
      continue;
    }

    code_b = it;
    if (!isxdigit(*it++)
     || it == it_e
     || !isxdigit(*it++))
      /* op-code must be expressed as 2 xdigits */
      goto err;
    code = from_xdigit2(code_b);

    last     = array_it_at(&temp, code);
    last->op = ddcci_vcp_op_lut_at(code);
  } while (it != it_e);

  *vcp = temp;
  return true;

err:
  ddcci_caps_vcp_dtor(&temp);
  return false;
}

struct ddcci_caps_vcp_it const *
ddcci_caps_vcp_find(struct ddcci_caps_vcp const *vcp,
                    ddcci_vcp_op_code code)
{
  if (array_empty(vcp))
    return nullptr;

  return array_it_at(vcp, code);
}

bool
ddcci_caps_vcp_test(struct ddcci_caps_vcp const *vcp,
                    ddcci_vcp_op_code code)
{
  struct ddcci_caps_vcp_it const *it = ddcci_caps_vcp_find(vcp, code);
  return it != nullptr && it->op != nullptr;
}

static bool
__nc_values_next(char const **pit, char const *it_e, u8 *out_val)
{
  char const *it = *pit;

  while (it != it_e) {
    if (isspace(*it)) {
      ++it;
      continue;
    }

    /* Skip nested parenthesized sub-groups inside non-continuous value lists,
       e.g. `DC(00(00 10 13 14) 01 02 03)` or `F7(09(01 02(00 03)))`.

       Why this exists in the wild & why it is intentionally unsupported:
       1. Non-standard extension: VESA DDC/CI v1.1 and MCCS v2.2a define `vcp()`
          with at most one level of parentheses: `<opcode>(<val1> <val2> ...)`.
          Nested parentheses are not part of any VESA specification.
       2. Vendor-specific meaning: Some display scalars (e.g., HP, Lenovo) emit
          nested groups to represent dependent High/Low byte pairs (SH/SL) or
          internal OSD sub-menu trees on manufacturer-specific opcodes (0xE0..0xFF).
       3. No universal semantics: Because the encoding is undocumented and varies
          by vendor, it cannot be validated or ring-cycled generically without
          device-specific quirk tables—which violates vi-ddcci's design goals.
          Skipping the nested group preserves parsing of the top-level values. */
    if (*it == '(') {
      i32 depth = 1;
      for (++it; it != it_e && depth > 0; ++it) {
        if (*it == '(') ++depth;
        else
        if (*it == ')') --depth;
      }
      if (depth != 0)
        return false;

      continue;
    }

    char const *val_b = it;
    if (!isxdigit(*it++)
     || it == it_e
     || !isxdigit(*it++))
      return false;

    *out_val = from_xdigit2(val_b);
    *pit     = it;
    return true;
  }

  *pit = it;
  return false;
}

bool
ddcci_caps_vcp_it_test_nc_value(struct ddcci_caps_vcp_it const *vcp_it,
                                u16 value)
{
  char const *it   = sv_it_begin(&vcp_it->nc_values);
  char const *it_e = sv_it_end(&vcp_it->nc_values);
  u8          it_value;

  if (value > 0xff)
    return false;

  if (it == it_e)
    return true;

  while (__nc_values_next(&it, it_e, &it_value)) {
    if (it_value == value)
      return true;
  }

  return false;
}

bool
ddcci_caps_vcp_it_step_nc_value(struct ddcci_caps_vcp_it const *vcp_it,
                                u16 cur_value, u16 step, bool forward,
                                u16 *out_value)
{
  /* Each discrete non-continuous value in a `vcp()` entry is encoded as a
     2-digit hex byte (`0x00..0xFF`), so there are at most 256 distinct values.
     Tracking seen bytes deduplicates repeated entries in malformed vendor
     strings and guarantees `count <= 256` without heap allocation. */
  u8    values [256];
  bool  seen   [256] = {false};
  usize count        = 0;
  usize cur_idx      = type_max_v(usize);

  char const *it   = sv_it_begin(&vcp_it->nc_values);
  char const *it_e = sv_it_end(&vcp_it->nc_values);
  u8          it_value;

  if (it == it_e)
    return false;

  while (__nc_values_next(&it, it_e, &it_value)) {
    if (seen[it_value])
      continue;

    seen[it_value] = true;
    if (it_value == cur_value)
      cur_idx = count;
    values[count++] = it_value;
  }

  if (it != it_e || count == 0)
    return false;

  usize shift = step % count;
  usize new_idx;
  if (cur_idx == type_max_v(usize)) {
    new_idx = forward ? 0 : (count - 1);
  } else
  if (forward) {
    new_idx = (cur_idx + shift) % count;
  } else {
    new_idx = (cur_idx + count - shift) % count;
  }

  *out_value = values[new_idx];
  return true;
}
