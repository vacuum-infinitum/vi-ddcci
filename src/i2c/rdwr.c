#include "rdwr.h"

#include <unistd.h>
#include <string.h>

#include <sys/errno.h>
#include <sys/ioctl.h>

#include <linux/i2c.h>
#include <linux/i2c-dev.h>

int
i2c_read(int fd, void *data, size_t size)
{
  ssize_t rc;

  if (size > I2C_RDWR_MAX_BUFFER_SIZE)
    return -EINVAL;

  rc = read(fd, data, size);
  if (rc == -1)
    rc = -errno;

  return (int)(rc);
}

int
i2c_write(int fd, void const *data, size_t size)
{
  ssize_t rc;

  if (size > I2C_RDWR_MAX_BUFFER_SIZE)
    return -EINVAL;

  rc = write(fd, data, size);
  if (rc == -1)
    rc = -errno;

  return (int)(rc);
}

int
i2c_transfer(int fd, struct i2c_msg *msgs, size_t nmsgs)
{
  struct i2c_rdwr_ioctl_data data;
  int                        rc;

  if (nmsgs > I2C_RDWR_IOCTL_MAX_MSGS)
    return -EINVAL;

  memset(&data, 0, sizeof(data));
  data.msgs  = msgs;
  data.nmsgs = (u32)(nmsgs);

  rc = ioctl(fd, I2C_RDWR, &data);
  if (rc == -1)
    rc = -errno;

  return rc;
}
