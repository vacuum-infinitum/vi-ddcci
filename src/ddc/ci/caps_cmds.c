#include "caps_cmds.h"
#include "caps_cmds_struct.h"
#include "cmd_lut.h"

#include <vi-lib/utility/xconverter.h>

void
ddcci_caps_cmds_dtor(struct ddcci_caps_cmds *cmds)
{
  array_dtor(cmds);
}

bool
ddcci_caps_cmds_parse(struct ddcci_caps_cmds *cmds,
                      struct string_view cmds_string)
{
  struct ddcci_caps_cmds    temp;
  struct ddcci_caps_cmd_it *last;

  u8          code;
  char const *code_b;

  char const *it   = sv_it_begin(&cmds_string);
  char const *it_e = sv_it_end(&cmds_string);

  if (it == it_e)
    return false;

  array_size(&temp)     =
  array_capacity(&temp) = DDCCI_CMD_CODE_MAX_COUNT;
  array_data(&temp)     = calloc_n_v(struct ddcci_caps_cmd_it, array_capacity(&temp));
  last                  = nullptr;

  do {
    if (isspace(as_u8(*it))) {
      ++it;
      continue;
    }

    code_b = it;
    if (!isxdigit(as_u8(*it++))
     || it == it_e
     || !isxdigit(as_u8(*it++)))
      goto err;
    code = from_xdigit2(code_b);

    last      = array_it_at(&temp, code);
    last->cmd = ddcci_cmd_lut_at(code);
  } while (it != it_e);

  *cmds = temp;
  return true;

err:
  ddcci_caps_cmds_dtor(&temp);
  return false;
}

bool
ddcci_caps_cmds_test(struct ddcci_caps_cmds const *cmds,
                     ddcci_cmd_code code)
{
  return !array_empty(cmds)
      && (array_at(cmds, code).cmd != nullptr);
}
