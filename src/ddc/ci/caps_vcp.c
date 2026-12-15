#include "caps_vcp.h"
#include "caps_vcp_struct.h"
#include "vcp_op_lut.h"

#include <vi-lib/utility/xconverter.h>
#include <stdio.h>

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

  array_size(&temp)     =
  array_capacity(&temp) = DDCCI_VCP_OP_CODE_MAX_COUNT;
  array_data(&temp)     = calloc_n_v(struct ddcci_caps_vcp_it, array_capacity(&temp));
  last                  = nullptr;
  do {
    if (isspace(as_u8(*it))) {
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
    if (!isxdigit(as_u8(*it++))
     || it == it_e
     || !isxdigit(as_u8(*it++)))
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
__nc_values_next(char const **pit, char const *it_e, u8 *out_value)
{
  char const *it = *pit;

  while (it != it_e) {
    if (isspace(as_u8(*it))) {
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
          device-specific quirk tables - which violates vi-ddcci's design goals.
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

    char const *value = it;
    if (!isxdigit(as_u8(*it++))
     || it == it_e
     || !isxdigit(as_u8(*it++)))
      return false;

    *out_value = from_xdigit2(value);
    *pit       = it;
    return true;
  }

  *pit = it;
  return false;
}

usize
ddcci_caps_vcp_it_parse_nc_values(struct ddcci_caps_vcp_it const *vcp_it,
                                  u8 out_values[static 256])
{
  bool  seen[256] = {false};
  usize count     = 0;

  char const *it    = sv_it_begin(&vcp_it->nc_values);
  char const *it_e  = sv_it_end(&vcp_it->nc_values);
  u8          it_v  = 0;

  assert(out_values);

  if (it == it_e)
    return 0;

  while (__nc_values_next(&it, it_e, &it_v)) {
    if (seen[it_v])
      continue;

    out_values[count++] = it_v;
    seen[it_v]          = true;
  }

  return (it == it_e) ? count : 0;
}
