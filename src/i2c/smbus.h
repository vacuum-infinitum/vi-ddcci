#ifndef __I2C__SMBUS_H
#define __I2C__SMBUS_H

#include <vi-lib/compiler/types.h>

union i2c_smbus_data;

/* All SMBus functions require `i2c_enslave_*()` call to set client address. */

/* SMBus Sequence Symbols Legend:
   S               Start condition
   Sr              Repeated start condition, used to switch from write to
                   read mode.
   P               Stop condition
   Rd/Wr (1 bit)   Read/Write bit. Rd equals 1, Wr equals 0.
   A, NA (1 bit)   Acknowledge (ACK) and Not Acknowledge (NACK) bit
   Addr  (7 bits)  I2C 7 bit address. Note that this can be expanded to
                   get a 10 bit I2C address.
   Comm  (8 bits)  Command byte, a data byte which often selects a register on
                   the device.
   Data  (8 bits)  A plain data byte. DataLow and DataHigh represent the low and
                   high byte of a 16 bit word.
   Count (8 bits)  A data byte containing the length of a block operation.

   [..]            Data sent by I2C device, as opposed to data sent by the host
                   adapter. */

i32
i2c_smbus(i32 fd, u8 read_write, u8 command, u32 size,
          union i2c_smbus_data *data);

/* Sends a single bit to the device, at the place of Rd/Wr bit.

  `sequence : S Addr Rd/Wr [A] P`

  `i2c_func : I2C_FUNC_SMBUS_QUICK` */
i32
i2c_smbus_write_quick(i32 fd, u8 value);

/* Reads a single byte from a device, without specifying a device register.

  `sequence : S Addr Rd [A] [Data] NA P`

  `i2c_func : I2C_FUNC_SMBUS_READ_BYTE` */
i32
i2c_smbus_read_byte(i32 fd, u8 *result);

/* Sends a single byte to a device, without specifying a device register.

  `sequence : S Addr Wr [A] Data [A] P`

  `i2c_func : I2C_FUNC_SMBUS_WRITE_BYTE` */
i32
i2c_smbus_write_byte(i32 fd, u8 value);

/* Reads a single byte from a device, from a designated register.

  `sequence : S Addr Wr [A] Comm [A]
              Sr Addr Rd [A] [Data] NA P`

  `i2c_func : I2C_FUNC_SMBUS_READ_BYTE_DATA` */
i32
i2c_smbus_read_byte_data(i32 fd, u8 command, u8 *result);

/* Sends a single byte to a device, to a designated register.

  `sequence : S Addr Wr [A] Comm [A] Data [A] P`

  `i2c_func : I2C_FUNC_SMBUS_WRITE_BYTE_DATA` */
i32
i2c_smbus_write_byte_data(i32 fd, u8 command, u8 value);

/* Reads a single word from a device, from a designated register.

  `sequence : S Addr Wr [A] Comm [A]
              Sr Addr Rd [A] [ByteLow] A [ByteHigh] NA P`

  `i2c_func : I2C_FUNC_SMBUS_READ_WORD_DATA` */
i32
i2c_smbus_read_word_data(i32 fd, u8 command, u16 *result);

/* Sends a single word to a device, to a designated register.

  `sequence : S Addr Wr [A] Comm [A] ByteLow [A] ByteHigh [A] P`

  `i2c_func : I2C_FUNC_SMBUS_WRITE_WORD_DATA` */
i32
i2c_smbus_write_word_data(i32 fd, u8 command, u16 value);

/* Sends a single word to a device, then reads a single word from a device,
   for a designated register.

  `sequence : S Addr Wr [A] Comm [A] ByteLow [A] ByteHigh [A]
              Sr Addr Rd [A] [ByteLow] A [ByteHigh] NA P`

  `i2c_func : I2C_FUNC_SMBUS_PROC_CALL` */
i32
i2c_smbus_process_call(i32 fd, u8 command, u16 value, u16 *result);


/* Reads a single block of up to `I2C_SMBUS_BLOCK_MAX` bytes from a device,
   from a designated register.

  `sequence : S Addr Wr [A] Comm [A]
              Sr Addr Rd [A] [Count] A [Data] A [Data] A ... A [Data] NA P`

  `i2c_func : I2C_FUNC_SMBUS_READ_BLOCK_DATA`

  @returns The count of bytes read, or a negative value on failure. */
i32
i2c_smbus_read_block_data(i32 fd, u8 command, u8 *results);

/* Sends a single block of up to `I2C_SMBUS_BLOCK_MAX` bytes to a device,
   to a designated register.

  `sequence : S Addr Wr [A] Comm [A] Count [A] Data [A] Data [A] ... [A] Data [A] P`

  `i2c_func : I2C_FUNC_SMBUS_WRITE_BLOCK_DATA`

  @returns The count of bytes sent, or a negative value on failure. */
i32
i2c_smbus_write_block_data(i32 fd, u8 command, u8 count,
                           u8 const *values);

/* Sends a single block of up to `I2C_SMBUS_BLOCK_MAX` bytes to a device,
   then reads the same amount of bytes from a device, for designated register.

  `sequence : S Addr Wr [A] Comm [A] Count [A] Data [A] ...
              Sr Addr Rd [A] [Count] A [Data] ... A P`

  `i2c_func : I2C_FUNC_SMBUS_BLOCK_PROC_CALL`

  @returns The count of bytes read, or a negative value on failure. */
i32
i2c_smbus_block_process_call(i32 fd, u8 command, u8 count,
                             u8 *values_results);

/* Reads a single block of bytes from a device, from a designated register.

  `sequence : S Addr Wr [A] Comm [A]
              Sr Addr Rd [A] [Data] A [Data] A ... A [Data] NA P`

  `i2c_func : I2C_FUNC_SMBUS_READ_I2C_BLOCK`

  @returns The count of bytes read, or a negative value on failure. */
i32
i2c_smbus_read_i2c_block_data(i32 fd, u8 command, u8 count,
                              u8 *results);

/* Sends a single block of bytes to a device, to a designated register.

  `sequence : S Addr Wr [A] Comm [A] Data [A] Data [A] ... [A] Data [A] P`

  `i2c_func : I2C_FUNC_SMBUS_WRITE_I2C_BLOCK`

  @returns The count of bytes sent, or a negative value on failure. */
i32
i2c_smbus_write_i2c_block_data(i32 fd, u8 command, u8 count,
                               u8 const *values);

#endif // __I2C__SMBUS_H
