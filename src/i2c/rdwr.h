#ifndef __I2C__RDWR_H
#define __I2C__RDWR_H

#include <vi-lib/compiler/types.h>

struct i2c_msg;

/* Limits the size of the read/write buffer or a message length
   to a sane amount.
   Kernel does similar thing internaly, but we can catch this
   before syscall, so why not. */
#define I2C_RDWR_MAX_BUFFER_SIZE 8192

/* I2C Sequence Symbols Legend:
   S               Start condition
   P               Stop condition
   Rd/Wr (1 bit)   Read/Write bit. Rd equals 1, Wr equals 0.
   A, NA (1 bit)   Acknowledge (ACK) and Not Acknowledge (NACK) bit
   Addr  (7 bits)  I2C 7 bit address. Note that this can be expanded to
                   get a 10 bit I2C address.
   Data  (8 bits)  A plain data byte.

   [..]            Data sent by I2C device, as opposed to data sent by the
                   host adapter. */

/* Simple read operation.
   Implemented by kernel as `i2c_master_send()`.
   Requires setting of the client address before this call via `i2c_enslave_*()`.

  `sequence : S Addr Rd [A] [Data] A [Data] A ... A [Data] NA P`

  @returns The number of bytes read or a negative errno on failure. */
int
i2c_read(int fd, void *data, size_t size);

/* Simple send operation.
   Implemented by kernel as `i2c_master_recv()`.
   Requires setting of the client address before this call via `i2c_enslave_*()`.

  `sequence : S Addr Wr [A] Data [A] Data [A] ... [A] Data [A] P`

  @returns The number of bytes sent or a negative errno on failure. */
int
i2c_write(int fd, void const *data, size_t size);

/* Combined transaction that groups read/write operations.
   For each message before last a stop condition P is replaced
   with a start condition S.
   Implemented by kernel as `i2c_transfer()`.

  `msg[0] : S Addr Rd [A] [Data] NA`
  `msg[1] : S Addr Wr [A] Data [A]`
  `...`
  `msg[n] : S Addr Rd/Wr [A] ... P` */
int
i2c_transfer(int fd, struct i2c_msg *msgs, size_t nmsgs);

#endif // __I2C__RDWR_H
