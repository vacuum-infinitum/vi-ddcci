#ifndef __I2C__DEV_NUM_H
#define __I2C__DEV_NUM_H

#include <vi-lib/compiler/types.h>

/* I2C device number assigned by kernel at instantiation */
typedef u16 i2c_num;
#define I2C_NUM_MAX       0x00ff
#define I2C_NUM_MAX_COUNT 0x0100

#endif // __I2C__DEV_NUM_H
