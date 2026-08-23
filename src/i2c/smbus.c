#include "smbus.h"

#include <sys/errno.h>
#include <sys/ioctl.h>

#include <linux/i2c.h>
#include <linux/i2c-dev.h>

int
i2c_smbus(int fd, u8 read_write, u8 command, u32 size,
          union i2c_smbus_data *data)
{
  struct i2c_smbus_ioctl_data arg;
  int                         rc;

  arg.read_write = read_write;
  arg.command    = command;
  arg.size       = size;
  arg.data       = data;

  rc = ioctl(fd, I2C_SMBUS, &arg);
  if (rc == -1)
    rc = -errno;

  return rc;
}

int
i2c_smbus_write_quick(int fd, u8 value)
{
  return i2c_smbus(fd, value, 0,
                   I2C_SMBUS_QUICK, nullptr);
}

int
i2c_smbus_read_byte(int fd, u8 *result)
{
  union i2c_smbus_data data;
  int                  rc;

  rc = i2c_smbus(fd, I2C_SMBUS_READ, 0,
                 I2C_SMBUS_BYTE, &data);
  if (rc < 0)
    return rc;

  *result = data.byte;
  return 0;
}

int
i2c_smbus_write_byte(int fd, u8 value)
{
  return i2c_smbus(fd, I2C_SMBUS_WRITE, value,
                   I2C_SMBUS_BYTE, nullptr);
}

int
i2c_smbus_read_byte_data(int fd, u8 command, u8 *result)
{
  union i2c_smbus_data data;
  int                  rc;

  rc = i2c_smbus(fd, I2C_SMBUS_READ, command,
                 I2C_SMBUS_BYTE_DATA, &data);
  if (rc < 0)
    return rc;

  *result = data.byte;
  return 0;
}

int
i2c_smbus_write_byte_data(int fd, u8 command, u8 value)
{
  union i2c_smbus_data data;

  data.byte = value;
  return i2c_smbus(fd, I2C_SMBUS_WRITE, command,
                   I2C_SMBUS_BYTE_DATA, &data);
}

int
i2c_smbus_read_word_data(int fd, u8 command, u16 *result)
{
  union i2c_smbus_data data;
  int                  rc;

  rc = i2c_smbus(fd, I2C_SMBUS_READ, command,
                 I2C_SMBUS_BYTE_DATA, &data);
  if (rc < 0)
    return rc;

  *result = data.word;
  return 0;
}

int
i2c_smbus_write_word_data(int fd, u8 command, u16 value)
{
  union i2c_smbus_data data;

  data.word = value;
  return i2c_smbus(fd, I2C_SMBUS_WRITE, command,
                   I2C_SMBUS_WORD_DATA, &data);
}

int
i2c_smbus_process_call(int fd, u8 command, u16 value, u16 *result)
{
  union i2c_smbus_data data;
  int                  rc;

  data.word = value;
  rc = i2c_smbus(fd, I2C_SMBUS_WRITE, command,
                 I2C_SMBUS_PROC_CALL, &data);
  if (rc < 0)
    return rc;

  *result = data.word;
  return 0;
}

int
i2c_smbus_read_block_data(int fd, u8 command, u8 *results)
{
  union i2c_smbus_data data;
  int                  rc, i;

  rc = i2c_smbus(fd, I2C_SMBUS_READ, command,
                 I2C_SMBUS_BLOCK_DATA, &data);
  if (rc < 0)
    return rc;

  for (i = 1; i <= data.block[0]; ++i)
    results[i - 1] = data.block[i];

  return data.block[0];
}

int
i2c_smbus_write_block_data(int fd, u8 command, u8 count,
                           u8 const *values)
{
  union i2c_smbus_data data;
  int                  rc, i;

  if (count > I2C_SMBUS_BLOCK_MAX)
    count = I2C_SMBUS_BLOCK_MAX;

  data.block[0] = count;
  for (i = 1; i <= count; ++i)
    data.block[i] = values[i - 1];

  rc = i2c_smbus(fd, I2C_SMBUS_WRITE, command,
                 I2C_SMBUS_BLOCK_DATA, &data);
  if (rc < 0)
    return rc;

  return count;
}

int
i2c_smbus_block_process_call(int fd, u8 command, u8 count,
                             u8 *values_results)
{
  union i2c_smbus_data data;
  int                  rc, i;

  if (count > I2C_SMBUS_BLOCK_MAX)
    count = I2C_SMBUS_BLOCK_MAX;

  data.block[0] = count;
  for (i = 1; i <= count; ++i)
    data.block[i] = values_results[i - 1];

  rc = i2c_smbus(fd, I2C_SMBUS_WRITE, command,
                 I2C_SMBUS_BLOCK_PROC_CALL, &data);
  if (rc < 0)
    return rc;

  for (i = 1; i <= data.block[0]; ++i)
    values_results[i - 1] = data.block[i];

  return data.block[0];
}

int
i2c_smbus_read_i2c_block_data(int fd, u8 command, u8 count,
                              u8 *results)
{
  union i2c_smbus_data data;
  int                  rc, i;

  if (count > I2C_SMBUS_BLOCK_MAX)
    count = I2C_SMBUS_BLOCK_MAX;

  rc = i2c_smbus(fd, I2C_SMBUS_READ, command,
                 count != 32
                   ? I2C_SMBUS_I2C_BLOCK_DATA
                   : I2C_SMBUS_I2C_BLOCK_BROKEN,
                 &data);
  if (rc < 0)
    return rc;

  for (i = 1; i <= data.block[0]; ++i)
    results[i - 1] = data.block[i];

  return data.block[0];
}

int
i2c_smbus_write_i2c_block_data(int fd, u8 command, u8 count,
                               u8 const *values)
{
  union i2c_smbus_data data;
  int                  rc, i;

  if (count > I2C_SMBUS_BLOCK_MAX)
    count = I2C_SMBUS_BLOCK_MAX;

  data.block[0] = count;
  for (i = 1; i <= count; ++i)
    data.block[i] = values[i - 1];

  rc = i2c_smbus(fd, I2C_SMBUS_WRITE, command,
                 I2C_SMBUS_I2C_BLOCK_BROKEN, &data);
  if (rc < 0)
    return rc;

  return count;
}
