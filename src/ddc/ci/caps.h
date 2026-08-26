#ifndef __DDC_CI__CAPS_H
#define __DDC_CI__CAPS_H

#include "caps_string_struct.h"
#include "caps_entry_id.h"

struct ddcci_caps_entry;
struct ddcci_caps;
struct ddcci_caps_identified;

void
ddcci_caps_ctor(struct ddcci_caps *caps,
                struct ddcci_caps_string caps_string);

void
ddcci_caps_dtor(struct ddcci_caps *caps);

bool
ddcci_caps_self_parse(struct ddcci_caps *caps);

struct ddcci_caps_entry *
ddcci_caps_find_by_id(struct ddcci_caps const *caps, ddcci_caps_entry_id id);

#define ddcci_caps_find(caps, tag_name) \
  ddcci_caps_find_by_id((caps), DDCCI_CAPS_ENTRY_##tag_name)

void
ddcci_caps_get_identified(struct ddcci_caps            const *caps,
                          struct ddcci_caps_identified       *identified);

#endif // __DDC_CI__CAPS_H
