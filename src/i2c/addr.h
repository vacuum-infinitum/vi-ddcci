#ifndef __I2C__ADDR_H
#define __I2C__ADDR_H

#include <vi-lib/compiler/types.h>

/* I2C driver stores 7bit addresses at the lower bits.
   Before operation it makes a bitshift to the left by one
   and sets Read(1) or Write(0) in the rightmost bit. */
typedef u16 i2c_addr;
#define I2C_ADDR_LtoU(addr) ((addr) << 1)
#define I2C_ADDR_UtoL(addr) ((addr) >> 1)

#endif // __I2C__ADDR_H
