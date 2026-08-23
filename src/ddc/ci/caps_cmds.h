#ifndef __DDC_CI__CAPS_CMDS_H
#define __DDC_CI__CAPS_CMDS_H

#include "cmd_code.h"

#include <vi-lib/containers/string_view.h>

struct ddcci_caps_cmds;

void
ddcci_caps_cmds_dtor(struct ddcci_caps_cmds *cmds);

bool
ddcci_caps_cmds_parse(struct ddcci_caps_cmds *cmds,
                      struct string_view cmds_string);

bool
ddcci_caps_cmds_test(struct ddcci_caps_cmds const *cmds,
                     ddcci_cmd_code code);

#endif // __DDC_CI__CAPS_CMDS_H
