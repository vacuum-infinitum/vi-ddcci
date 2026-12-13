#ifndef __I2C__DEV_H
#define __I2C__DEV_H

#include <vi-lib/compiler/attributes.h>
#include <vi-lib/compiler/types.h>

#include "dev_num.h"
#include "addr.h"

#include <linux/i2c.h>
#ifndef I2C_M_WR
#define I2C_M_WR 0x0000
#endif

struct i2c_dev;

i32
i2c_dev_ctor(struct i2c_dev *dev, i2c_num num);

void
i2c_dev_dtor(struct i2c_dev *dev);

i32
__i2c_dev_enslave(struct i2c_dev *dev, i2c_addr addr, bool busy_check);

static always_inline i32
i2c_dev_enslave(struct i2c_dev *dev, i2c_addr addr)
{ return __i2c_dev_enslave(dev, addr, true); }

static always_inline i32
i2c_dev_enslave_force(struct i2c_dev *dev, i2c_addr addr)
{ return __i2c_dev_enslave(dev, addr, false); }

i32
i2c_dev_read(struct i2c_dev *dev, i2c_addr addr,
             void *data, usize size);

i32
i2c_dev_write(struct i2c_dev *dev, i2c_addr addr,
              void const *data, usize size);

i32
i2c_dev_transfer(struct i2c_dev *dev, struct i2c_msg *msgs, usize nmsgs);


#endif // __I2C__DEV_H
