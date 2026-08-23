#ifndef __DDC_CI__CAPS_STRUCT_H
#define __DDC_CI__CAPS_STRUCT_H

#include "caps_string_struct.h"
#include "caps_entry_id.h"

#include <vi-lib/containers/array.h>
#include <vi-lib/containers/string_view.h>

struct ddcci_caps {
  struct ddcci_caps_string       string;
  array(struct ddcci_caps_entry) entries;
  ddcci_caps_entry_id            identified;
};

static __always_inline
struct string_view
ddcci_caps_string_view(struct ddcci_caps const *caps)
{
  if (caps->string.data && caps->string.size)
    return emplace_sv_explicit(caps->string.data,
                               caps->string.size - 1);

  return emplace_sv_empty();
}

struct ddcci_caps_identified {
  struct string_view     const *prot;
  struct string_view     const *type;
  struct string_view     const *model;
  struct ddcci_caps_cmds const *cmds;
  struct ddcci_caps_vcp  const *vcp;
  struct string_view     const *mccs_ver;
};

#endif // __DDC_CI__CAPS_STRUCT_H
