#ifndef __DDC_CI__CAPS_VCP_STRUCT_H
#define __DDC_CI__CAPS_VCP_STRUCT_H

#include <vi-lib/containers/array.h>
#include <vi-lib/containers/string_view.h>

struct ddcci_vcp_op;

struct ddcci_caps_vcp_it {
  struct ddcci_vcp_op const *op;
  struct string_view         nc_values;
};

struct_array(ddcci_caps_vcp, struct ddcci_caps_vcp_it);

#endif // __DDC_CI__CAPS_VCP_STRUCT_H
