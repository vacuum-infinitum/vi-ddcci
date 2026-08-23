#ifndef __I2C__DEV_STRUCT_H
#define __I2C__DEV_STRUCT_H

#include "dev_num.h"
#include "addr.h"
#include "funcs.h"

struct i2c_dev {
  i2c_num   num;
  int       fd;
  i2c_addr  addr;
  i2c_funcs funcs;
};

static __always_inline
i2c_num
i2c_dev_num(struct i2c_dev *dev)
{
  return dev->num;
}

static __always_inline
i2c_funcs
i2c_dev_funcs(struct i2c_dev *dev)
{
  return dev->funcs;
}

static __always_inline
bool
i2c_dev_funcs_test(struct i2c_dev *dev, i2c_funcs funcs)
{
  return (i2c_dev_funcs(dev) & funcs) == (funcs);
}

#endif // __I2C__DEV_STRUCT_H
