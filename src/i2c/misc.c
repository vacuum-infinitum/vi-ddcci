#include "misc.h"

#include <sys/errno.h>
#include <sys/ioctl.h>

#include <linux/i2c-dev.h>

#define I2C_ADDR_7BIT_MIN        0x01
#define I2C_ADDR_7BIT_MIN_STRICT 0x08
#define I2C_ADDR_7BIT_MAX        0x7f
#define I2C_ADDR_7BIT_MAX_STRICT 0x77

#define I2C_ADDR_7BIT_IS_VALID(addr) \
  ((addr) >= I2C_ADDR_7BIT_MIN &&    \
   (addr) <= I2C_ADDR_7BIT_MAX)

#define I2C_ADDR_7BIT_IS_VALID_STRICT(addr) \
  ((addr) >= I2C_ADDR_7BIT_MIN_STRICT &&    \
   (addr) <= I2C_ADDR_7BIT_MAX_STRICT)

int
i2c_check_7bit_addr_validity(i2c_addr addr, bool strict)
{
  if (!(strict
        ? I2C_ADDR_7BIT_IS_VALID_STRICT(addr)
        : I2C_ADDR_7BIT_IS_VALID(addr)))
    return -EINVAL;

  return 0;
}

int
i2c_get_functionality(int fd, i2c_funcs *funcs)
{
  int rc;

  rc = ioctl(fd, I2C_FUNCS, funcs);
  if (rc == -1)
    rc = -errno;

  return rc;
}

int
i2c_enslave(int fd, i2c_addr addr, bool busy_check, bool strict_addr)
{
  int rc;

  rc = i2c_check_7bit_addr_validity(addr, strict_addr);
  if (rc < 0)
    return rc;

  rc = ioctl(fd, busy_check ? I2C_SLAVE : I2C_SLAVE_FORCE, addr);
  if (rc == -1)
    rc = -errno;

  return rc;
}
