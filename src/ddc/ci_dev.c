#include "ci_dev.h"
#include "ci_dev_struct.h"

#include "i2c/dev.h"
#include "dev.h"
#include "addr.h"

#include "ci/caps_string.h"
#include "ci/caps_entry_struct.h"
#include "ci/caps.h"

#include "dev_log.h"
#define dev_log_num ddcci_dev_num

#include <vi-lib/vi-lib.h>


int
ddcci_dev_ctor(struct ddcci_dev *dev, i2c_num num)
{
  memzero(dev);
  return ddc_dev_ctor(&dev->ddc, num);
}

void
ddcci_dev_dtor(struct ddcci_dev *dev)
{
  ddcci_caps_dtor(&dev->caps);
  ddc_dev_dtor(&dev->ddc);
  memzero(dev);
}

int
ddcci_dev_init_id_base(struct ddcci_dev *dev)
{
  return ddc_dev_init_id_base(ddcci_to_ddc(dev));
}

int
ddcci_dev_init_id_extensions(struct ddcci_dev *dev)
{
  return ddc_dev_init_id_extensions(ddcci_to_ddc(dev));
}

int
ddcci_dev_demand_caps(struct ddcci_dev *dev)
{
  struct ddcci_caps_string caps_string;
  int                      rc;

  rc = ddcci_dev_cmd__capabilities(dev, &caps_string);
  if (rc < 0)
    return rc;

  rc = ddcci_dev_consume_caps_string(dev, caps_string);
  if (rc < 0)
    goto __ddcci_caps_string_dtor;

  return 0;

__ddcci_caps_string_dtor:
  ddcci_caps_string_dtor(&caps_string);
  return rc;
}

int
ddcci_dev_consume_caps_string(struct ddcci_dev         *dev,
                              struct ddcci_caps_string  caps_string)
{
  struct ddcci_caps temp;
  ddcci_caps_ctor(&temp, caps_string);

  if (!ddcci_caps_self_parse(&temp)) {
    dev_loge(dev, "parsing failure of:\n'%s'", temp.string.data);
    return -1;
  }
  if ((temp.identified &  DDCCI_CAPS_ENTRIES_MANDATORY)
                       != DDCCI_CAPS_ENTRIES_MANDATORY) {
    dev_loge(dev, "missing one of mandatory entries in:\n'%s'", temp.string.data);
    return -1;
  }

  dev->caps = temp;
  return 0;
}

void
ddcci_dev_caps_get_identified(struct ddcci_dev             const *dev,
                              struct ddcci_caps_identified       *caps_identified)
{
  ddcci_caps_get_identified(&dev->caps, caps_identified);
}

struct ddcci_caps_cmds const *
ddcci_dev_caps_cmds(struct ddcci_dev const *dev)
{
  struct ddcci_caps       const *caps = &dev->caps;
  struct ddcci_caps_entry const *entry;

  entry = ddcci_caps_find(caps, cmds);
  if (!entry)
    return nullptr;

  return &entry->value_cmds;
}

struct ddcci_caps_vcp const *
ddcci_dev_caps_vcp(struct ddcci_dev const *dev)
{
  struct ddcci_caps       const *caps = &dev->caps;
  struct ddcci_caps_entry const *entry;

  entry = ddcci_caps_find(caps, vcp);
  if (!entry)
    return nullptr;

  return &entry->value_vcp;
}

#define DDCCI_IO_PFX_SIZE      (/* src_addr */ 1 + /* msg_size */ 1)
#define DDCCI_IO_SFX_SIZE      (/* checksum */ 1)

#define DDCCI_IO_BUF_SIZE(s)   (DDCCI_IO_PFX_SIZE + (s) + DDCCI_IO_SFX_SIZE)
#define DDCCI_IO_BUF_SIZE_MIN  DDCCI_IO_BUF_SIZE(0)

#define DDCCI_IO_MSG_PBIT_MASK 0x80
#define DDCCI_IO_MSG_SIZE_MASK 0x7F

#define DDCCI_IO_MSG_PBIT(x)   ((x) ? 0x80 : 0x00)

#define DDCCI_IO_MSG_DATA_MAX  32

static int
ddcci_dev_read(struct ddcci_dev *dev, ddc_addr dst, ddc_addr src,
               bool pbit, void *data, size_t size)
{
  u8  buf[DDCCI_IO_BUF_SIZE(128)];
  u8  buf_size, msg_size, chk_size, chk;
  int rc, i;

  if (size > size_of(buf)) {
    dev_loge(dev, "message size argument %zu is out of range [0..%zu]",
             size, size_of(buf));
    return -EINVAL;
  }

  // rc = i2c_dev_read(ddcci_to_i2c(dev), I2C_ADDR_UtoL(dst),
  //                   buf, DDCCI_IO_BUF_SIZE(size));

  rc = i2c_dev_read_bytewise(ddcci_to_i2c(dev), I2C_ADDR_UtoL(dst),
                             buf, DDCCI_IO_BUF_SIZE(size));
  if (rc < 0) {
    dev_log_errno(dev, "i2c_dev_read failure", -rc);
    return rc;
  }

  if (rc < DDCCI_IO_BUF_SIZE_MIN || (size_t)(rc) > DDCCI_IO_BUF_SIZE(size)) {
    dev_loge(dev, "read size %d is out of range [%d..%zu]",
             rc, DDCCI_IO_BUF_SIZE_MIN, DDCCI_IO_BUF_SIZE(size));
    return -EIO;
  }

  buf_size = (u8)(rc);

  if (buf[0] == 0x00 && (data && size)) {
    dev_loge(dev, "source address is 0x00");
    return -EAGAIN;
  }
  if (buf[0] != src) {
    dev_loge(dev, "source address mismatch: 0x%02x != 0x%02x",
             buf[0], src);
    return -EIO;
  }

  if ((buf[1] & DDCCI_IO_MSG_PBIT_MASK) != DDCCI_IO_MSG_PBIT(pbit)) {
    dev_loge(dev, "protocol mismatch: 0x%02x != 0x%02x",
             buf[1] & DDCCI_IO_MSG_PBIT_MASK, DDCCI_IO_MSG_PBIT(pbit));
    return -EIO;
  }

  msg_size = buf[1] & DDCCI_IO_MSG_SIZE_MASK;
  if (msg_size > size) {
    dev_loge(dev, "message size %u is out of range [0..%zu]",
             msg_size, size);
    return -EBADMSG;
  }
  if (msg_size < size)
    dev_logi(dev, "message size mismatch: %u < %zu",
             msg_size, size);

  chk_size = DDCCI_IO_PFX_SIZE + msg_size;
  if (chk_size + DDCCI_IO_SFX_SIZE > buf_size) {
    dev_loge(dev, "checksum size %u is out of range [0..%u]",
             chk_size + DDCCI_IO_SFX_SIZE, buf_size);
    return -EBADMSG;
  }

  chk = DDC_ADDR_CI_HOST;
  for (i = 0; i < chk_size; ++i)
    chk ^= buf[i];

  if (chk ^ buf[chk_size]) {
    dev_loge(dev, "checksum mismatch: 0x%02x != 0x%02x",
             chk, buf[chk_size]);
    return -EBADMSG;
  }

  if ((data && size) && msg_size)
    memcpy(data, &buf[DDCCI_IO_PFX_SIZE], msg_size);

  return msg_size;
}

static int
ddcci_dev_write(struct ddcci_dev *dev, ddc_addr dst, ddc_addr src,
                bool pbit, void const *data, size_t size)
{
  u8  buf[DDCCI_IO_BUF_SIZE(128)], *msg;
  u8  buf_size, msg_size, chk_size;
  int rc, i;

  if (size > size_of(buf)) {
    dev_loge(dev, "message size argument %zu is out of range [0..%zu]",
             size, size_of(buf));
    return -EINVAL;
  }

  msg      = (u8 *)(data);
  msg_size = (u8  )(size);
  chk_size = DDCCI_IO_PFX_SIZE + msg_size;
  buf_size = chk_size + DDCCI_IO_SFX_SIZE;

  buf[chk_size]  = dst;
  buf[chk_size] ^= (buf[0] = (src) | (0x01));
  buf[chk_size] ^= (buf[1] = (msg_size) | DDCCI_IO_MSG_PBIT(pbit));
  for (i = 0; i < msg_size; ++i)
    buf[chk_size] ^= (buf[DDCCI_IO_PFX_SIZE + i] = msg[i]);

  rc = i2c_dev_write(ddcci_to_i2c(dev), I2C_ADDR_UtoL(dst), buf, buf_size);
  if (rc < 0) {
    dev_log_errno(dev, "i2c_dev_write failure", -rc);
    return rc;
  }

  return rc;
}

typedef struct {
  ddcci_cmd_code cmd;
  u8             offset[2];
} __capabilities_req;

typedef struct {
  struct_group(header,
    ddcci_cmd_code cmd;
    u8             offset[2];
  );
  u8 data[DDCCI_IO_MSG_DATA_MAX];
} __capabilities_rsp;

#define DDCCI_CAPS_NMSG_MAX 256
#define DDCCI_CAPS_SIZE_MAX (DDCCI_IO_MSG_DATA_MAX * DDCCI_CAPS_NMSG_MAX)

int
ddcci_dev_cmd__capabilities(struct ddcci_dev         *dev,
                            struct ddcci_caps_string *caps_string)
{
  __capabilities_req  req;
  __capabilities_rsp  rsp;
  size_t              nmsg, size;
  char               *data, *temp;
  int                 rc;

  req.cmd       = DDCCI_CMD_REQ_capabilities;
  req.offset[0] =
  req.offset[1] = 0;

  nmsg = 0;
  size = 0;
  temp = data = malloc(DDCCI_CAPS_SIZE_MAX + 1);

  do {
    rc = ddcci_dev_write(dev, DDC_ADDR_CI_DISPLAY, DDC_ADDR_CI_HOST,
                         true, &req, size_of(req));
    if (rc < 0) {
      dev_log_errno(dev, "ddcci_dev_write failure", -rc);
      break;
    }

    msleep(42);

    rc = ddcci_dev_read(dev, DDC_ADDR_CI_DISPLAY, DDC_ADDR_CI_DISPLAY,
                        true, &rsp, size_of(rsp));
    if (rc < 0) {
      dev_log_errno(dev, "ddcci_dev_read failure", -rc);
      break;
    }

    if ((size_t)(rc) < size_of(rsp.header)) {
      dev_loge(dev, "invalid read: missing header");
      rc = -EIO;
      break;
    }
    if (rsp.cmd != DDCCI_CMD_RSP_capabilities) {
      dev_loge(dev, "invalid read: response command mismatch");
      rc = -EIO;
      break;
    }
    if (req.offset[0] != rsp.offset[0]
     || req.offset[1] != rsp.offset[1]) {
      dev_loge(dev, "invalid read: response offset mismatch");
      rc = -EIO;
      break;
    }

    rc -= size_of(rsp.header);
    if (rc < 1)
      break;

    memcpy(temp, rsp.data, (size_t)(rc));

    nmsg += 1;
    size += rc;
    temp += rc;
    req.offset[0] = (u8)((size & 0xff00) >> 8);
    req.offset[1] = (u8)((size & 0x00ff) >> 0);

    if (nmsg >= DDCCI_CAPS_NMSG_MAX) {
      dev_loge(dev, "command failure: messages limit reached");
      rc = -EBADMSG;
      break;
    }

    msleep(42);
  } while (true);

  if (rc < 0) {
    free(data);
    return rc;
  }

  if (data[size - 1] != '\0') {
    data[size]  = '\0';
    size       += 1;
    dev_logi(dev, "capabilities string size artificially extended for null byte");
  }

  caps_string->data = data;
  caps_string->size = size;
  return 0;
}


typedef struct {
  ddcci_cmd_code    cmd;
  ddcci_vcp_op_code vcp;
} __get_vcp_feature_req;

typedef struct {
  ddcci_cmd_code    cmd;
  u8                result;
  ddcci_vcp_op_code vcp;
  u8                type;
  u8                maximum[2];
  u8                current[2];
} __get_vcp_feature_rsp;

int
ddcci_dev_cmd__get_vcp_feature(struct ddcci_dev  *dev,
                               ddcci_vcp_op_code  code,
                               u16               *current,
                               u16               *maximum)
{
  __get_vcp_feature_req req;
  __get_vcp_feature_rsp rsp;
  int                   rc;

  req.cmd = DDCCI_CMD_REQ_get_vcp_feature;
  req.vcp = code;

  rc = ddcci_dev_write(dev, DDC_ADDR_CI_DISPLAY, DDC_ADDR_CI_HOST,
                       true, &req, size_of(req));
  if (rc < 0)
    return rc;

  msleep(42);

  rc = ddcci_dev_read(dev, DDC_ADDR_CI_DISPLAY, DDC_ADDR_CI_DISPLAY,
                      true, &rsp, size_of(rsp));
  if (rc < 0)
    return rc;

  if (rsp.cmd != DDCCI_CMD_RSP_get_vcp_feature)
    return -EIO;

  if (rsp.result != 0x00)
    return rsp.result == 0x01 ? -ENOTSUP : -EIO;

  if (maximum)
    *maximum = (u16)(rsp.maximum[0]) << 8
             | (u16)(rsp.maximum[1]) << 0;
  if (current)
    *current = (u16)(rsp.current[0]) << 8
             | (u16)(rsp.current[1]) << 0;
  return 0;
}

typedef struct {
  ddcci_cmd_code    cmd;
  ddcci_vcp_op_code vcp;
  u8                value[2];
} __set_vcp_req;

int
ddcci_dev_cmd__set_vcp_feature(struct ddcci_dev  *dev,
                               ddcci_vcp_op_code  code,
                               u16                value)
{
  __set_vcp_req req;

  req.cmd      = DDCCI_CMD_REQ_set_vcp_feature;
  req.vcp      = code;
  req.value[0] = (u8)((value & 0xff00) << 8);
  req.value[1] = (u8)((value & 0x00ff) << 0);

  return ddcci_dev_write(dev, DDC_ADDR_CI_DISPLAY, DDC_ADDR_CI_HOST,
                         true, &req, size_of(req));
}
