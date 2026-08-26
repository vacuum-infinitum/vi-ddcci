#ifndef __DDC_CI__DEV_H
#define __DDC_CI__DEV_H

#include "i2c/dev_num.h"
#include "ci/caps_string_struct.h"
#include "ci/cmd_code.h"
#include "ci/vcp_op_code.h"

struct ddcci_dev;
struct ddcci_caps_cmds;
struct ddcci_caps_vcp;
struct ddcci_caps_identified;

int
ddcci_dev_ctor(struct ddcci_dev *dev, i2c_num num);

void
ddcci_dev_dtor(struct ddcci_dev *dev);

int
ddcci_dev_init_id_base(struct ddcci_dev *dev);

int
ddcci_dev_init_id_extensions(struct ddcci_dev *dev);

int
ddcci_dev_demand_caps(struct ddcci_dev *dev);

int
ddcci_dev_consume_caps_string(struct ddcci_dev         *dev,
                              struct ddcci_caps_string  caps_string);

void
ddcci_dev_caps_get_identified(struct ddcci_dev             const *dev,
                              struct ddcci_caps_identified       *caps_identified);

struct ddcci_caps_cmds const *
ddcci_dev_caps_cmds(struct ddcci_dev const *dev);

struct ddcci_caps_vcp const *
ddcci_dev_caps_vcp(struct ddcci_dev const *dev);

int
ddcci_dev_cmd__capabilities(struct ddcci_dev         *dev,
                            struct ddcci_caps_string *caps_string);

int
ddcci_dev_cmd__get_vcp_feature(struct ddcci_dev  *dev,
                               ddcci_vcp_op_code  code,
                               u16               *current,
                               u16               *maximum);

int
ddcci_dev_cmd__set_vcp_feature(struct ddcci_dev  *dev,
                               ddcci_vcp_op_code  code,
                               u16                value);

#endif // __DDC_CI__DEV_H
