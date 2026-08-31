#include "dev.h"
#include "dev_struct.h"
#include "rdwr.h"
#include "misc.h"

#include <unistd.h>
#include <sys/fcntl.h>

#include <inttypes.h>

#include <vi-lib/vi-lib.h>

#define I2C_NUM_FMT     "%"PRIu16
#define I2C_NUM_STR_LEN (size_of(STRFY(255)) - 1)

#define I2C_DEV_PFX     "/dev/i2c-"
#define I2C_DEV_FMT     I2C_DEV_PFX I2C_NUM_FMT
#define I2C_DEV_STR_LEN (size_of(I2C_DEV_PFX) - 1) + I2C_NUM_STR_LEN

static inline bool
i2c_dev_is_open(struct i2c_dev *dev)
{
  return dev->fd > -1;
}

#include <vi-log/vi-log.h>

static int
i2c_dev_open(struct i2c_dev *dev, i2c_num num)
{
  char path[I2C_DEV_STR_LEN + 1];
  int  rc, fd;

  if (i2c_dev_is_open(dev))
    return 0;

  rc = snprintf(path, size_of(path), I2C_DEV_FMT, num);
  if (rc < 0)
    return -EINVAL;

  fd = open(path, O_RDWR);
  if (fd < 0)
    return -errno;

  dev->fd  = fd;
  dev->num = num;
  return 0;
}

static void
i2c_dev_close(struct i2c_dev *dev)
{
  if (!i2c_dev_is_open(dev))
    return;

  close(dev->fd);
  dev->fd = -1;
}

static inline int
i2c_dev_init_funcs(struct i2c_dev *dev)
{
  assert(i2c_dev_is_open(dev));
  return i2c_get_functionality(dev->fd, &dev->funcs);
}

int
i2c_dev_ctor(struct i2c_dev *dev, i2c_num num)
{
  int rc = 0;

  memzero(dev);

  dev->fd = -1;
  rc = i2c_dev_open(dev, num);
  if (rc < 0)
    goto err;

  rc = i2c_dev_init_funcs(dev);
  if (rc < 0)
    goto err;

  return rc;

err:
  i2c_dev_dtor(dev);
  return rc;
}

void
i2c_dev_dtor(struct i2c_dev *dev)
{
  i2c_dev_close(dev);
  memzero(dev);
}

int
__i2c_dev_enslave(struct i2c_dev *dev, i2c_addr addr, bool busy_check)
{
  int rc;

  assert(i2c_dev_is_open(dev));

  if (dev->addr == addr)
    return 0;

  rc = i2c_enslave(dev->fd, addr, busy_check, true);
  if (rc < 0)
    return rc;

  dev->addr = addr;
  return rc;
}

int
i2c_dev_read(struct i2c_dev *dev, i2c_addr addr,
             void *data, size_t size)
{
  int rc;

  assert(i2c_dev_is_open(dev));

  rc = i2c_dev_enslave(dev, addr);
  if (rc < 0)
    return rc;

  return i2c_read(dev->fd, data, size);
}

int
i2c_dev_read_bytewise(struct i2c_dev *dev,
                      i2c_addr        addr,
                      void           *data,
                      size_t          size)
{
  int rc, rrc;

  assert(i2c_dev_is_open(dev));

  rc = i2c_dev_enslave(dev, addr);
  if (rc < 0)
    return rc;

  rc  =
  rrc = 0;
  for (size_t i = 0; i < size; ++i) {
    rrc = i2c_read(dev->fd, &as_bytes(data)[i], 1);
    if (rrc < 0)
      return rc;

    if (rrc != 1)
      return -EIO;

    ++rc;
  }

  return rc;
}

int
i2c_dev_write(struct i2c_dev *dev, i2c_addr addr,
              void const *data, size_t size)
{
  int rc;

  assert(i2c_dev_is_open(dev));

  rc = i2c_dev_enslave(dev, addr);
  if (rc < 0)
    return rc;

  return i2c_write(dev->fd, data, size);
}

int
i2c_dev_transfer(struct i2c_dev *dev, struct i2c_msg *msgs, size_t nmsgs)
{
  assert(i2c_dev_is_open(dev));
  return i2c_transfer(dev->fd, msgs, nmsgs);
}
