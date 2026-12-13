#ifndef __I2C__DEV_STRUCT_H
#define __I2C__DEV_STRUCT_H

#include <vi-lib/compiler/attributes.h>
#include <vi-lib/compiler/types.h>

#include "dev_num.h"
#include "addr.h"
#include "funcs.h"

struct i2c_dev {
  i2c_num   num;
  i32       fd;
  i2c_addr  addr;
  i2c_funcs funcs;
};

static always_inline i2c_num
i2c_dev_num(struct i2c_dev *dev)
{ return dev->num; }

static always_inline i2c_funcs
i2c_dev_funcs(struct i2c_dev *dev)
{ return dev->funcs; }

static always_inline bool
i2c_dev_funcs_test(struct i2c_dev *dev, i2c_funcs funcs)
{ return (i2c_dev_funcs(dev) & funcs) == (funcs); }

#endif // __I2C__DEV_STRUCT_H
