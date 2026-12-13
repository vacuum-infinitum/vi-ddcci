#ifndef __DDC_CI__CAPS_VCP_H
#define __DDC_CI__CAPS_VCP_H

#include "vcp_op_code.h"

#include <vi-lib/containers/string_view.h>

struct ddcci_caps_vcp_it;
struct ddcci_caps_vcp;

void
ddcci_caps_vcp_dtor(struct ddcci_caps_vcp *vcp);

bool
ddcci_caps_vcp_parse(struct ddcci_caps_vcp *vcp,
                     struct string_view vcp_string);

struct ddcci_caps_vcp_it const *
ddcci_caps_vcp_find(struct ddcci_caps_vcp const *vcp,
                    ddcci_vcp_op_code code);

bool
ddcci_caps_vcp_test(struct ddcci_caps_vcp const *vcp,
                    ddcci_vcp_op_code code);

bool
ddcci_caps_vcp_it_test_nc_value(struct ddcci_caps_vcp_it const *vcp_it,
                                u16 value);

bool
ddcci_caps_vcp_it_step_nc_value(struct ddcci_caps_vcp_it const *vcp_it,
                                u16 cur_value, u16 step, bool forward,
                                u16 *out_value);

#endif // __DDC_CI__CAPS_VCP_H
