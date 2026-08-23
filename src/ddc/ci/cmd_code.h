#ifndef __DDC_CI__CMD_CODE_H
#define __DDC_CI__CMD_CODE_H

#include <vi-lib/compiler/types.h>

typedef u8 ddcci_cmd_code;
#define DDCCI_CMD_CODE_MAX_COUNT 0x0100

#define DDCCI_CMD_REQ_identification            0xf1
#define DDCCI_CMD_RSP_identification            0xe1
#define DDCCI_CMD_REQ_capabilities              0xf3
#define DDCCI_CMD_RSP_capabilities              0xe3
#define DDCCI_CMD_REQ_display_self_test         0xb1
#define DDCCI_CMD_RSP_display_self_test         0xa1
#define DDCCI_CMD_REQ_timing                    0x07
#define DDCCI_CMD_RSP_timing                    0x06
#define DDCCI_CMD_REQ_get_vcp_feature           0x01
#define DDCCI_CMD_RSP_get_vcp_feature           0x02
#define DDCCI_CMD_REQ_set_vcp_feature           0x03
#define DDCCI_CMD_REQ_table_read                0xe2
#define DDCCI_CMD_RSP_table_read                0xe4
#define DDCCI_CMD_REQ_table_write               0xe7
#define DDCCI_CMD_REQ_enable_application_report 0xf5
#define DDCCI_CMD_REQ_save_current_settings     0x0c

#endif // __DDC_CI__CMD_CODE_H
