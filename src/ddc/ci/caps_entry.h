#ifndef __DDC_CI__CAPS_ENTRY_H
#define __DDC_CI__CAPS_ENTRY_H

#include <vi-lib/compiler/types.h>
#include <vi-lib/containers/string_view.h>

struct ddcci_caps_entry;

void
ddcci_caps_entry_dtor(struct ddcci_caps_entry *entry);

bool
ddcci_caps_entry_parse(struct ddcci_caps_entry *entry, 
                       struct string_view tag, struct string_view value);

#endif // __DDC_CI__CAPS_ENTRY_H
