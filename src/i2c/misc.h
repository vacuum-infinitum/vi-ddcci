#ifndef __I2C__MISC_H
#define __I2C__MISC_H

#include "addr.h"
#include "funcs.h"

i32
i2c_check_7bit_addr_validity(i2c_addr addr, bool strict);

i32
i2c_get_functionality(i32 fd, i2c_funcs *funcs);

i32
i2c_enslave(i32 fd, i2c_addr addr, bool busy_check, bool strict_addr);

#endif // __I2C__MISC_H
