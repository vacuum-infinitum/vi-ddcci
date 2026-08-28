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
  int         depth;

  if (it == it_e)
    return false;

  temp.size     =
  temp.capacity = DDCCI_VCP_OP_CODE_MAX_COUNT;
  temp.data     = calloc(temp.capacity, size_of(*temp.data));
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

      last->nc_values = emplace_sv_range(nc_vals_b, nc_vals_e);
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

bool
ddcci_caps_vcp_it_test_nc_value(struct ddcci_caps_vcp_it const *vcp_it,
                                u16 value)
{
  u8          it_value;
  char const *it_value_b;

  char const *it   = sv_it_begin(&vcp_it->nc_values);
  char const *it_e = sv_it_end(&vcp_it->nc_values);
  int         depth;

  if (value > 0xff)
    return false;

  if (it == it_e)
    return true;

  do {
    if (isspace(*it)) {
      ++it;
      continue;
    }

    /* DEVNOTE:
       There are capability strings with non-continuous values in the wild looking like this:
         `vcp(... DC(00(00 10 13 14 15 17 1A 1D 1E) 01 02 03) ...)`
       Sub-values of values or smth...
       This behaviour is not documented and will not be supported, probably ever. */
    if (*it == '(') {
      ++it;
      depth = 1;
      for (; it != it_e; ++it) {
        if (*it == '(') ++depth;
        else
        if (*it == ')') --depth;
        if (depth == 0)   break;
      }
      if (depth != 0)
        return false;

      ++it;
      continue;
    }

    it_value_b = it;
    if (!isxdigit(*it++)
     || it == it_e
     || !isxdigit(*it++))
      return false;

    it_value = from_xdigit2(it_value_b);
    if (it_value == value)
      return true;

  } while (it != it_e);
  return false;
}
