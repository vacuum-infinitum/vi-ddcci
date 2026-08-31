#ifndef __I2C__DEV_H
#define __I2C__DEV_H

#include "dev_num.h"
#include "addr.h"

#include <linux/i2c.h>
#ifndef I2C_M_WR
#define I2C_M_WR 0x0000
#endif

#include <vi-lib/compiler/attributes.h>

struct i2c_dev;

int
i2c_dev_ctor(struct i2c_dev *dev, i2c_num num);

void
i2c_dev_dtor(struct i2c_dev *dev);

int
__i2c_dev_enslave(struct i2c_dev *dev, i2c_addr addr, bool busy_check);

static __always_inline int
i2c_dev_enslave(struct i2c_dev *dev, i2c_addr addr)
{
  return __i2c_dev_enslave(dev, addr, true);
}

static __always_inline int
i2c_dev_enslave_force(struct i2c_dev *dev, i2c_addr addr)
{
  return __i2c_dev_enslave(dev, addr, false);
}

int
i2c_dev_read(struct i2c_dev *dev, i2c_addr addr,
             void *data, size_t size);

int
i2c_dev_read_bytewise(struct i2c_dev *dev, 
                      i2c_addr        addr,
                      void           *data,
                      size_t          size);

int
i2c_dev_write(struct i2c_dev *dev, i2c_addr addr,
              void const *data, size_t size);

int
i2c_dev_transfer(struct i2c_dev *dev, struct i2c_msg *msgs, size_t nmsgs);


#endif // __I2C__DEV_H
