#ifndef __DDC_CI__CMD_LUT_H
#define __DDC_CI__CMD_LUT_H

#include "cmd_code.h"

struct ddcci_cmd;

struct ddcci_cmd const *
ddcci_cmd_lut_at(ddcci_cmd_code code);

ddcci_cmd_code
ddcci_cmd_lut_code_of(struct ddcci_cmd const *cmd);

#endif // __DDC_CI__CMD_LUT_H
