#include "caps_entry.h"
#include "caps_entry_struct.h"

#include "caps_cmds.h"
#include "caps_vcp.h"

static ddcci_caps_entry_id
ddcci_caps_entry_id_parse(struct string_view tag)
{
#define __tag2id(tag_name)          \
  if (sv_is_equal(&tag, #tag_name)) \
    return DDCCI_CAPS_ENTRY_##tag_name

  __tag2id(prot);
  __tag2id(type);
  __tag2id(model);
  __tag2id(cmds);
  __tag2id(vcp);
  __tag2id(mccs_ver);
#undef __tag2id
  return DDCCI_CAPS_ENTRY_UNKNOWN;
}

void
ddcci_caps_entry_dtor(struct ddcci_caps_entry *entry)
{
  switch (entry->id) {
    case DDCCI_CAPS_ENTRY_cmds:
      ddcci_caps_cmds_dtor(&entry->value_cmds);
      break;
    case DDCCI_CAPS_ENTRY_vcp:
      ddcci_caps_vcp_dtor(&entry->value_vcp);
      break;
  }
  memzero(entry);
}

bool
ddcci_caps_entry_parse(struct ddcci_caps_entry *entry,
                       struct string_view tag, struct string_view value)
{
  struct ddcci_caps_entry temp;

  temp.id = ddcci_caps_entry_id_parse(tag);
  switch (temp.id) {
    case DDCCI_CAPS_ENTRY_cmds:
      if (!ddcci_caps_cmds_parse(&temp.value_cmds, value))
        return false;
      break;

    case DDCCI_CAPS_ENTRY_vcp:
      if (!ddcci_caps_vcp_parse(&temp.value_vcp, value))
        return false;
      break;
  }
  temp.tag   = tag;
  temp.value = value;

  *entry = temp;
  return true;
}