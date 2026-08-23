#ifndef __DDC__ADDR_H
#define __DDC__ADDR_H

#include <vi-lib/compiler/types.h>

/* DDC addresses are 7bit I2C addresses represented
   as a byte value that stores them in the upper bits.
   Bit 0 specifies operation type Read(1) or Write(0).

   To use them with I2C devices user must do a right bitshift by one
   before passing it to ioctl(I2C_SLAVE) or i2c_msg.addr. */
typedef u8 ddc_addr;
#define DDC_ADDR_EDID       0xA0 /* EDID address                   */
#define DDC_ADDR_DisplayID  0xA4 /* DisplayID address              */
#define DDC_ADDR_SP         0x60 /* E-DDC Segment Pointer address  */
#define DDC_ADDR_CI_HOST    0x50 /* DDC/CI host virtual address    */
#define DDC_ADDR_CI_DISPLAY 0x6E /* DDC/CI display virtual address */

#endif // __DDC__ADDR_H
