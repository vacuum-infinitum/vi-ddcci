#include "dev.h"
#include "dev_struct.h"

#include "i2c/dev.h"
#include "id.h"
#include "id/edid.h"
#include "addr.h"

#include "dev_log.h"
#define dev_log_num ddc_dev_num

/* Detects display type: Non-DDC, DDC or E-DDC by trying to:
   - write 0x00 to 0xA0 (EDID address)
       Essentially trying to set Word Offset to 0x00 for
       the next DDC Read operation.
   - write 0x00 to 0x60 (Segment Pointer Register address)
       Essentially tyring to set Segment Pointer to 0x00 for
       the next E-DDC Read operation.
   This function can't really fail as it detects all possible cases */
static ddc_type
i2c_dev_get_ddc_type(struct i2c_dev *dev)
{
  struct i2c_msg msg;
  i32            rc;
  u8             val;

  val = 0x00;
  msg = make_of(msg,
    .addr  = I2C_ADDR_UtoL(DDC_ADDR_EDID),
    .flags = I2C_M_WR,
    .len   = 1,
    .buf   = &val);
  rc = i2c_dev_transfer(dev, &msg, 1);
  if (rc < 0)
    return DDC_TYPE_NONE;

  val = 0x00;
  msg = make_of(msg,
    .addr  = I2C_ADDR_UtoL(DDC_ADDR_SP),
    .flags = I2C_M_WR,
    .len   = 1,
    .buf   = &val);
  rc = i2c_dev_transfer(dev, &msg, 1);
  if (rc < 0)
    return DDC_TYPE_DDC;

  return DDC_TYPE_EDDC;
}

/* DDC/E-DDC Sequential Read:
  - Set Segment Pointer - `S {0x60}|Wr [I] {sp} [A]` (only for E-DDC)
  - Set Word Offset     - `S {addr}|Wr [A] {wo} [A]`
  - Read Data           - `S {addr}|Rd [A] [Data] A [Data] A ... A [Data] NA P` */
static i32
ddc_dev_read(struct ddc_dev *dev, ddc_addr addr, u8 sp, u8 wo,
             void *data, usize size)
{
  struct i2c_msg msgs[3];
  usize          nmsgs;
  i32            rc;

  assert(dev->type == DDC_TYPE_DDC
      || dev->type == DDC_TYPE_EDDC);

  assert(addr == DDC_ADDR_EDID
      || addr == DDC_ADDR_DisplayID);

  assert(!(wo % EDID_WORD_OFFSET));

  nmsgs = 0;
  if (dev->type == DDC_TYPE_EDDC) {
    /* specify segment pointer for E-DDC Read
      `S {0x60} Wr [I] {sp} [A]` */
    msgs[nmsgs++] = make_of_at(msgs,
      .addr  = I2C_ADDR_UtoL(DDC_ADDR_SP),
      .flags = I2C_M_WR,
      .len   = 1,
      .buf   = &sp);
  }

  /* specify word offset
    `S {addr} Wr [A] {wo} [A] */
  msgs[nmsgs++] = make_of_at(msgs,
    .addr  = I2C_ADDR_UtoL(addr),
    .flags = I2C_M_WR,
    .len   = 1,
    .buf   = &wo);

  /* read data
    `S {addr} Rd [A] [Data] A [Data] A ... A [Data] NA P */
  msgs[nmsgs++] = make_of_at(msgs,
    .addr  = I2C_ADDR_UtoL(addr),
    .flags = I2C_M_RD,
    .buf   = data,
    .len   = (u16)(size));

  rc = i2c_dev_transfer(ddc_to_i2c(dev), msgs, nmsgs);
  if (rc < 0) {
    dev_log_errno(dev, "i2c_dev_transfer failure", -rc);
    return rc;
  }

  return 0;
}

static i32
ddc_dev_read_edid_block(struct ddc_dev *dev, ddc_addr addr, u8 sp, u8 wo,
                        struct edid_block *block)
{
  struct edid_block temp_block;
  i32               rc;

  memzero(&temp_block);

  rc = ddc_dev_read(dev, addr, sp, wo, &temp_block, size_of(temp_block));
  if (rc < 0) {
    dev_log_errno(dev, "ddc_dev_read failure", -rc);
    return rc;
  }

  rc = edid_block_checksum(&temp_block);
  if (rc < 0) {
    dev_loge(dev, "ddc_edid_block_checksum failure");
    return rc;
  }

  *block = temp_block;
  return 0;
}

i32
ddc_dev_ctor(struct ddc_dev *dev, i2c_num num)
{
  i32 rc;

  memzero(dev);

  rc = i2c_dev_ctor(ddc_to_i2c(dev), num);
  if (rc < 0) {
    LogErrno("i2c_dev_ctor failure", -rc);
    goto err;
  }

  if (!i2c_dev_funcs_test(ddc_to_i2c(dev), I2C_FUNC_I2C)) {
    dev_loge(dev, "i2c have no I2C_FUNC functionality");
    rc = -ENOTSUP;
    goto err;
  }

  dev->type = i2c_dev_get_ddc_type(ddc_to_i2c(dev));
  if (dev->type == DDC_TYPE_NONE) {
    dev_loge(dev, "i2c have no DDC support");
    rc = -ENOTSUP;
    goto err;
  }

  rc = ddc_dev_init_id_base(dev);
  if (rc < 0) {
    dev_log_errno(dev, "ddc_dev_init_id_base failure", -rc);
    goto err;
  }

  return 0;

err:
  ddc_dev_dtor(dev);
  return rc;
}

void
ddc_dev_dtor(struct ddc_dev *dev)
{
  ddc_id_dtor(&dev->id);
  i2c_dev_dtor(ddc_to_i2c(dev));
  memzero(dev);
}

i32
ddc_dev_init_id_base(struct ddc_dev *dev)
{
  struct ddc_id *id = &dev->id;
  i32            rc;

  while (!(id->type & DDC_ID_TYPE_EDID)) {
    struct edid *edid = &id->edid;

    rc = ddc_dev_read_edid_block(dev, DDC_ADDR_EDID, 0x00, 0x00,
                                 to_edid_block(&edid->base));
    if (rc < 0) {
      dev_log_errno(dev, "failed to read EDID Base Block", -rc);
      break;
    }

    rc = edid_base_validate(&id->edid.base);
    if (rc < 0) {
      dev_loge(dev, "EDID Base Block is not valid: %s",
              (rc == -EINVAL)  ? "structure is malformed" :
              (rc == -ENOTSUP) ? "structure is not supported" :
                                 "unknown error");
      break;
    }

    id->type |= DDC_ID_TYPE_EDID;
    break;
  }

  while (!(id->type & DDC_ID_TYPE_DisplayID))
    break; /* TODO: add support for DisplayID */

  if (id->type == DDC_ID_TYPE_NONE)
    return -ENOTSUP;

  return 0;
}

i32
ddc_dev_init_id_extensions(struct ddc_dev *dev)
{
  struct ddc_id *id = &dev->id;
  i32            rc;

  while (id->type & DDC_ID_TYPE_EDID) {
    struct edid *edid = &id->edid;
    u8           i, sp, wo, count;

    count = edid->base.extensions_count;
    if (!count)
      break;

    if (dev->type == DDC_TYPE_DDC && count > 1) {
      dev_loge(dev, "EDID Extension Blocks count %u is greater than 1; "
                    "a maximum supported by DDC display",
                    count);
      break;
    }

    edid->extensions = calloc_of_at(edid->extensions, count);
    if (!edid->extensions) {
      dev_log_errno(dev, "failed to allocate %u EDID Extension Blocks",
                         errno, count);
      break;
    }

    sp = 0x00;
    wo = EDID_WORD_OFFSET;
    for (i = 0; i < count; ++i) {
      rc = ddc_dev_read_edid_block(dev, DDC_ADDR_EDID, sp, wo,
                                   to_edid_block(&edid->extensions[i]));
      if (rc < 0) {
        dev_log_errno(dev, "failed to read EDID Extension Block %u",
                           -rc, (i + 1));
        free(edid->extensions);
        return rc;
      }

      sp += wo ? 1 : 0;
      wo += EDID_WORD_OFFSET;
    }
    break;
  }

  while (id->type & DDC_ID_TYPE_DisplayID)
    break; /* TODO: add support for DisplayID */

  return 0;
}
