#include "cmd_lut.h"
#include "cmd_struct.h"

#include <vi-lib/vi-lib.h>

static struct ddcci_cmd const __lut[DDCCI_CMD_CODE_MAX_COUNT] =
{
  [DDCCI_CMD_REQ_identification]            = {"Identification Request"},
  [DDCCI_CMD_RSP_identification]            = {"Identification Reply"},
  [DDCCI_CMD_REQ_capabilities]              = {"Capabilities Request"},
  [DDCCI_CMD_RSP_capabilities]              = {"Capabilities Reply"},
  [DDCCI_CMD_REQ_display_self_test]         = {"Display Self-Test Request"},
  [DDCCI_CMD_RSP_display_self_test]         = {"Display Self-Test Reply"},
  [DDCCI_CMD_REQ_timing]                    = {"Timing Request"},
  [DDCCI_CMD_RSP_timing]                    = {"Timing Reply"},
  [DDCCI_CMD_REQ_get_vcp_feature]           = {"Get VCP Feature Request"},
  [DDCCI_CMD_RSP_get_vcp_feature]           = {"Get VCP Feature Reply"},
  [DDCCI_CMD_REQ_set_vcp_feature]           = {"Set VCP Feature Request"},
  [DDCCI_CMD_REQ_table_read]                = {"Table Read Request"},
  [DDCCI_CMD_RSP_table_read]                = {"Table Read Reply"},
  [DDCCI_CMD_REQ_table_write]               = {"Table Write Request"},
  [DDCCI_CMD_REQ_enable_application_report] = {"Enable Application Report Request"},
  [DDCCI_CMD_REQ_save_current_settings]     = {"Save Current Settings Request"},
};

struct ddcci_cmd const *
ddcci_cmd_lut_at(ddcci_cmd_code code)
{
  return &__lut[code];
}

ddcci_cmd_code
ddcci_cmd_lut_code_of(struct ddcci_cmd const *cmd)
{
  struct ddcci_cmd const *b = __lut;
  struct ddcci_cmd const *e = __lut + count_of(__lut);

  assert(b <= cmd && cmd < e);
  return (ddcci_cmd_code)(cmd - b);
}
