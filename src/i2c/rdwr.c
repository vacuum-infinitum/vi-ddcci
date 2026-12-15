#include "rdwr.h"

#include <unistd.h>
#include <string.h>

#include <sys/errno.h>
#include <sys/ioctl.h>

#include <linux/i2c.h>
#include <linux/i2c-dev.h>

i32
i2c_read(i32 fd, void *data, usize size)
{
  ssize_t rc;

  if (size > I2C_RDWR_MAX_BUFFER_SIZE)
    return -EINVAL;

  rc = read(fd, data, size);
  if (rc == -1)
    rc = -errno;

  return as_i32(rc);
}

i32
i2c_write(i32 fd, void const *data, usize size)
{
  ssize_t rc;

  if (size > I2C_RDWR_MAX_BUFFER_SIZE)
    return -EINVAL;

  rc = write(fd, data, size);
  if (rc == -1)
    rc = -errno;

  return as_i32(rc);
}

i32
i2c_transfer(i32 fd, struct i2c_msg *msgs, usize nmsgs)
{
  struct i2c_rdwr_ioctl_data data;
  i32                        rc;

  if (nmsgs > I2C_RDWR_IOCTL_MAX_MSGS)
    return -EINVAL;

  memset(&data, 0, sizeof(data));
  data.msgs  = msgs;
  data.nmsgs = as_u32(nmsgs);

  rc = ioctl(fd, I2C_RDWR, &data);
  if (rc == -1)
    rc = -errno;

  return rc;
}
