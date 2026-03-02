#define _GNU_SOURCE

#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <assert.h>

#include <stdio.h>
#include <errno.h>

#include <sys/types.h>
#include <sys/fcntl.h>
#include <sys/ioctl.h>

#include <pthread.h>

#if 1 /* >> vi-lib */
#include "vi-types.h"
#include "vi-list.h"

static inline void
__attribute__((always_inline))
__vi_discard_(vi_s32 x, ...) { (void)(x); }

#define vi_discard(...) __vi_discard_(0, ##__VA_ARGS__)

#define vi_likely(x)   __glibc_likely(x)
#define vi_unlikely(x) __glibc_unlikely(x)

#define vi_val_zero(v) (memset(&(v), 0, sizeof(v)))
#define vi_ptr_free(p) (vi_likely(!!(p)) ? (free(p), p = NULL) : (p))

static char *
vi_str_fmt(char const *fmt, ...)
{
  va_list  ap;
  int      rc;
  char    *str;

  va_start(ap, fmt);
  rc = vasprintf(&str, fmt, ap);
  va_end(ap);

  if (rc < 0)
    return NULL;

  return str;
}

static int
vi_access(char **out_path, int type, char const *fmt, ...)
{
  va_list ap;
  int     rc;
  char   *path;

  assert(out_path);

  va_start(ap, fmt);
  rc = vasprintf(&path, fmt, ap);
  va_end(ap);

  if (rc < 0)
    return -ENOMEM;

  rc = access(path, type);
  if (rc != 0) {
    free(path);
    return -ENOENT;
  }

  *out_path = path;
  return 0;
}

#endif/* << vi-lib */

#if 1 /* >> messaging marcos */

#define msg_inf(fmt, ...) fprintf(stdout,           fmt "\n", ##__VA_ARGS__)
#define msg_err(fmt, ...) fprintf(stderr, "Error: " fmt "\n", ##__VA_ARGS__)

#define msg_errno(num, fmt, ...) \
  msg_err("%d (%s): " fmt, num, strerror(num), ##__VA_ARGS__)

#ifndef NDEBUG
#define msg_dbg(fmt, ...) \
  msg_inf("DEBUG: " fmt, ##__VA_ARGS__)
#else
#define msg_dbg(...)
#endif

#endif/* << messaging marcos */

#if 1 /* >> commands/keys */

#define CMD_I2C_MASK        0x00ff
#define CMD_I2C_MAKE(key)   (CMD_I2C_MASK & ((key) << 0))
#define KEY_I2C_MAKE(cmd)   ((CMD_I2C_MASK & (cmd)) >> 0)

#define CMD_DDCCI_MASK      0xff00
#define CMD_DDCCI_MAKE(key) (CMD_DDCCI_MASK & ((key) << 8))
#define KEY_DDCCI_MAKE(cmd) ((CMD_DDCCI_MASK & (cmd)) >> 8)

typedef enum {
  KEY_I2C_PROBE = 'p',
  KEY_I2C_SETUP = 's',

  KEY_DDCCI_VCP_GET_INFO       = 'i',
  KEY_DDCCI_VCP_SET_BRIGHTNESS = 'b',
  KEY_DDCCI_VCP_SET_CONTRAST   = 'c',
} keys_t;

#endif/* >> commands/keys */

#if 1 /* >> arguments parsing */
#include <argp.h>

#define argp_option_group(desc, n) { NULL, 0, NULL, 0, desc, n }
#define argp_option_sentinel()     { NULL, 0, NULL, 0, NULL, 0 }

typedef struct {
  vi_u16 cmd;

  union {
    struct {
      /* for future use */
    } i2c;
    struct {
      vi_u08 val;
    } ddcci;
  };
} args_t;

static error_t
args_parser(int key, char *arg, struct argp_state *state)
{
  args_t *args = state->input;

  switch (key) {
    case KEY_I2C_PROBE:
    case KEY_I2C_SETUP: {
      args->cmd = CMD_I2C_MAKE(key);
    } break;

    case KEY_DDCCI_VCP_GET_INFO: {
      args->cmd = CMD_DDCCI_MAKE(key);
    } break;

    case KEY_DDCCI_VCP_SET_BRIGHTNESS:
    case KEY_DDCCI_VCP_SET_CONTRAST: {
      char *end = NULL;
      long  val = 0;

      if (!arg || !*arg)
        argp_error(state, "value can not be empty");

      val = strtol(arg, &end, 10);
      if (arg == end || *end != '\0')
        argp_error(state, "value is not a valid integer");
      if (errno == EINVAL)
        argp_error(state, "value must be in base 10");
      if (errno == ERANGE || val < 0x00 || val > 0xff)
        argp_error(state, "value is out of range [0, 255]");

      args->cmd = CMD_DDCCI_MAKE(key);
      args->ddcci.val = (vi_u08)(val);
    } break;

    case ARGP_KEY_END: {
      if (!args->cmd)
        argp_error(state, "at least one option is required");
    } break;

    default:
      return ARGP_ERR_UNKNOWN;
  }

  return 0;
}

static error_t
args_parse(args_t *args, int argc, char **argv)
{
  struct argp_option opts[] = {
    argp_option_group("I2C:", 1),
      { "i2c-probe", KEY_I2C_PROBE, 0, 0,
        "Detect and display i2c devices used by monitors.", 0 },
      { "i2c-setup", KEY_I2C_SETUP, 0, 0,
        "Detect i2c devices used by monitors and instantiate ddcci character devices for them.", 0 },
    argp_option_group("DDCCI VCP:", 2),
      { "vcp-get-info", KEY_DDCCI_VCP_GET_INFO, 0, 0,
        "Get current values of controls.", 0 },
      { "vcp-set-brightness", KEY_DDCCI_VCP_SET_BRIGHTNESS, "V", 0,
        "Set brightness value.", 0 },
      { "vcp-set-contrast", KEY_DDCCI_VCP_SET_CONTRAST, "V", 0,
        "Set contrast value.", 0 },
    argp_option_sentinel()
  };

  struct argp argp = {
    .parser  = args_parser,
    .options = opts,
  };

  vi_val_zero(*args);
  return argp_parse(&argp, argc, argv, 0, 0, args);
}

#endif/* << arguments parsing */

#if 1 /* >> i2c processing */
#include <linux/i2c.h>
#include <linux/i2c-dev.h>

#define I2C_IDX_MAX        0xff
#define I2C_DEV_ADDR_DDCCI 0x37
#define I2C_DEV_ADDR_EDID  0x50

static int
i2c_dev_probe_addr(int fd, unsigned long funcs, unsigned short addr)
{
  /* Prioritize SMBus over I2C if supported. */
  if (funcs & I2C_FUNC_SMBUS_READ_BYTE) {
    struct i2c_smbus_ioctl_data io;
    union  i2c_smbus_data       data;

    io.read_write = I2C_SMBUS_READ;
    io.command    = 0;
    io.size       = I2C_SMBUS_BYTE;
    io.data       = &data;

    if (ioctl(fd, I2C_SLAVE, addr) < 0)
      return -1;

    if (ioctl(fd, I2C_SMBUS, &io) < 0)
      return -1;

    return 0;
  }

  /* Fallback on I2C if supported. */
  if (funcs & I2C_FUNC_I2C) {
    struct i2c_rdwr_ioctl_data io;
    struct i2c_msg             msg;
    unsigned char              byte;

    io.msgs  = &msg;
    io.nmsgs = 1;

    msg.addr  = addr;
    msg.flags = I2C_M_RD;
    msg.buf   = &byte;
    msg.len   = 1;

    if (ioctl(fd, I2C_RDWR, &io) < 0)
      return -1;

    return 0;
  }

  return -1;
}

static int
i2c_dev_probe_ddcci(int fd)
{
  unsigned long funcs;

  if (ioctl(fd, I2C_SLAVE, I2C_DEV_ADDR_DDCCI) < 0)
    return -1;

  if (ioctl(fd, I2C_FUNCS, &funcs) < 0)
    return -1;

  if (!(funcs & I2C_FUNC_SMBUS_READ_BYTE)
   || !(funcs & I2C_FUNC_I2C))
    return -1;

  if (i2c_dev_probe_addr(fd, funcs, I2C_DEV_ADDR_EDID)  < 0
   || i2c_dev_probe_addr(fd, funcs, I2C_DEV_ADDR_DDCCI) < 0)
    return -1;

  return 0;
}

static int
i2c_dev_probe_ddcci_by_path(char const *path)
{
  int rc, fd;

  fd = open(path, O_RDWR);
  if (fd < 0)
    return -ENODEV;

  rc = i2c_dev_probe_ddcci(fd);
  close(fd);

  return rc;
}

static int
i2c_sys_new_device(char const *sys_path, char const *name, unsigned int addr)
{
  FILE *file;
  char *path;
  int   rc;

  path = vi_str_fmt("%s/new_device", sys_path);
  file = fopen(path, "w");
  if (!file)
    goto err;

  rc = fprintf(file, "%s 0x%x\n", name, addr);
  fclose(file);

  return rc;

err:
  free(path);
  return -1;
}

static inline int
i2c_dev_probe_access(char **out_dev_path, size_t idx)
{
  return vi_access(out_dev_path, F_OK, "/dev/i2c-%zu", idx);
}

static inline int
i2c_sys_probe_access(char **out_sys_path, size_t idx)
{
  return vi_access(out_sys_path, F_OK, "/sys/bus/i2c/devices/i2c-%zu", idx);
}

typedef struct {
  vi_list  node;
  size_t   idx;
  char    *dev_path;
  char    *sys_path;
} i2c_ctx;

static size_t
i2c_ctx_list_init(vi_list *ctxs)
{
  size_t idx, nctxs = 0;

  vi_list_init(ctxs);
  for (idx = 0; idx <= I2C_IDX_MAX; ++idx) {
    char    *dev_path = NULL;
    char    *sys_path = NULL;
    i2c_ctx *ctx      = NULL;

    if (i2c_dev_probe_access(&dev_path, idx)  < 0
     || i2c_dev_probe_ddcci_by_path(dev_path) < 0
     || i2c_sys_probe_access(&sys_path, idx)  < 0)
      goto err;

    ctx = calloc(1, sizeof(*ctx));
    if (!ctx)
      goto err;

    ctx->idx      = idx;
    ctx->dev_path = dev_path;
    ctx->sys_path = sys_path;

    vi_list_insert_tail(ctxs, &ctx->node);
    nctxs += 1;
    continue;

  err:
    vi_ptr_free(ctx);
    vi_ptr_free(sys_path);
    vi_ptr_free(dev_path);
  }

  return nctxs;
}

static void
i2c_ctx_list_fini(vi_list *ctxs)
{
  i2c_ctx *ctx, *tmp;

  if (vi_list_empty(ctxs))
    return;

  vi_list_each_data_safe(ctx, tmp, ctxs, node) {
    vi_list_unlink(&ctx->node);
    vi_ptr_free(ctx->dev_path);
    vi_ptr_free(ctx->sys_path);
    vi_ptr_free(ctx);
  }
}

typedef struct {
  pthread_t  tid;
  i2c_ctx   *ctx;
  vi_u16     cmd;
} i2c_wrk;

static void *
i2c_wrk_routine(void *arg)
{
  i2c_wrk *wrk = arg;
  i2c_ctx *ctx = wrk->ctx;

  switch (KEY_I2C_MAKE(wrk->cmd)) {
    case KEY_I2C_PROBE: {
      msg_dbg("%s: i2c.probe", ctx->dev_path);
      msg_inf("%s %s", ctx->dev_path, ctx->sys_path);
    } break;

    case KEY_I2C_SETUP: {
      char *ddcci_dev_path;

      msg_dbg("%s: i2c.setup", ctx->dev_path);
      if (i2c_sys_new_device(ctx->sys_path, "ddcci", I2C_DEV_ADDR_DDCCI) < 0) {
        msg_err("%s: failed to create new ddcci device", ctx->dev_path);
        break;
      }

      ddcci_dev_path = vi_str_fmt("/dev/bus/ddcci/%zu", ctx->idx);
      if (access(ddcci_dev_path, F_OK) != 0)
        msg_err("%s: failed to create new ddcci device", ctx->dev_path);

      msg_inf("%s: new device at: %s", ctx->dev_path, ddcci_dev_path);
      free(ddcci_dev_path);
    } break;

    default: {
      msg_err("unknown i2c command");
    } break;
  }

  return NULL;
}

static int
i2c_proc(args_t *args)
{
  vi_list  ctxs;
  i2c_ctx *ctx;
  i2c_wrk *wrks, *w;
  size_t   nctxs;

  nctxs = i2c_ctx_list_init(&ctxs);
  if (!nctxs)
    return 0;

  wrks = calloc(nctxs, sizeof(*wrks));
  if (!wrks)
    goto out;

  w = wrks;
  vi_list_each_data(ctx, &ctxs, node) {
    w->ctx = ctx;
    w->cmd = args->cmd;
    pthread_create(&w->tid, NULL, i2c_wrk_routine, w);
    w++;
  }

  w = wrks;
  vi_list_each_data(ctx, &ctxs, node) {
    pthread_join(w->tid, NULL);
    w++;
  }

  free(wrks);

out:
  i2c_ctx_list_fini(&ctxs);
  return 0;
}

#endif/* << i2c processing */

#if 1 /* >> ddcci processing */

#define DDCCI_IDX_MAX        0xff
#define DDCCI_VCP_BRIGHTNESS 0x10
#define DDCCI_VCP_CONTRAST   0x12

static ssize_t
ddcci_dsp_vcp_read(int fd, vi_u08 vcp, vi_u08 *out_val, vi_u08 *out_max)
{
  vi_u08  buf[8];
  ssize_t rc;

  buf[0] = 0x01;
  buf[1] = vcp;
  rc = write(fd, buf, 2);
  if (rc < 0)
    return rc;

  rc = read(fd, buf, sizeof(buf));
  if (rc < 0)
    return rc;

  *out_val = buf[7];
  *out_max = buf[5];
  return 0;
}

static ssize_t
ddcci_dsp_vcp_write(int fd, vi_u08 vcp, vi_u08 val)
{
  vi_u08 buf[4] = { 0x03, vcp, 0x00, val };
  return write(fd, buf, sizeof(buf));
}

static ssize_t
ddcci_dsp_vcp_set(int fd, vi_u08 vcp, vi_u08 *p_new, vi_u08 *p_old, vi_u08 *p_max)
{
  vi_u08  cur, max;
  ssize_t rc;

  cur = max = 0;
  rc = ddcci_dsp_vcp_read(fd, vcp, &cur, &max);
  if (rc < 0)
    return rc;

  *p_old = cur;
  *p_max = max;

  *p_new = *p_new > max ? max : *p_new;
  if (*p_new == cur)
    return 0;

  return ddcci_dsp_vcp_write(fd, vcp, *p_new);
}

static int
ddcci_dsp_probe_access(char **out_dev_path, size_t idx)
{
  return vi_access(out_dev_path, F_OK, "/dev/bus/ddcci/%zu/display", idx);
}

typedef struct {
  vi_list node;
  size_t  idx;
  char   *dsp_path;
} ddcci_ctx;

static size_t
ddcci_ctx_list_init(vi_list *ctxs)
{
  size_t idx, nctxs = 0;

  vi_list_init(ctxs);
  for (idx = 0; idx <= DDCCI_IDX_MAX; ++idx) {
    char      *dsp_path = NULL;
    ddcci_ctx *ctx      = NULL;

    if (ddcci_dsp_probe_access(&dsp_path, idx) < 0)
      goto err;

    ctx = calloc(1, sizeof(*ctx));
    if (!ctx)
      goto err;

    ctx->idx      = idx;
    ctx->dsp_path = dsp_path;

    vi_list_insert_tail(ctxs, &ctx->node);
    nctxs += 1;
    continue;

  err:
    vi_ptr_free(ctx);
    vi_ptr_free(dsp_path);
  }

  return nctxs;
}

static void
ddcci_ctx_list_fini(vi_list *ctxs)
{
  ddcci_ctx *ctx, *tmp;

  if (vi_list_empty(ctxs))
    return;

  vi_list_each_data_safe(ctx, tmp, ctxs, node) {
    vi_list_unlink(&ctx->node);
    vi_ptr_free(ctx->dsp_path);
    vi_ptr_free(ctx);
  }
}

typedef struct {
  pthread_t  tid;
  ddcci_ctx *ctx;
  vi_u16     cmd;
  vi_u08     val;
} ddcci_wrk;

static void *
ddcci_wrk_routine(void *arg)
{
  ddcci_wrk *wrk = arg;
  ddcci_ctx *ctx = wrk->ctx;
  int          fd;

  fd = open(ctx->dsp_path, O_RDWR);
  if (fd < 0)
    return NULL;

  switch (KEY_DDCCI_MAKE(wrk->cmd)) {
    case KEY_DDCCI_VCP_GET_INFO: {
      vi_u08 b_cur, b_max;
      vi_u08 c_cur, c_max;
      int    rc;

      b_cur = b_max = c_cur = c_max = 0;
      msg_dbg("%s: ddcci.vcp-get-info", ctx->dsp_path);

      rc = ddcci_dsp_vcp_read(fd, DDCCI_VCP_BRIGHTNESS, &b_cur, &b_max);
      if (rc < 0) {
        msg_err("%s: failed to get brightness value", ctx->dsp_path);
        break;
      }
      rc = ddcci_dsp_vcp_read(fd, DDCCI_VCP_CONTRAST, &c_cur, &c_max);
      if (rc < 0) {
        msg_err("%s: failed to get contrast value", ctx->dsp_path);
        break;
      }

      msg_inf("%s: brightness: %3u / %3u", ctx->dsp_path, b_cur, b_max);
      msg_inf("%s: contrast:   %3u / %3u", ctx->dsp_path, c_cur, c_max);
    } break;

    case KEY_DDCCI_VCP_SET_BRIGHTNESS: {
      vi_u08 b_new, b_old, b_max;

      b_new = wrk->val;
      b_old = b_max = 0;
      msg_dbg("%s: ddcci.vcp-set-brightness: %u", ctx->dsp_path, b_new);

      if (ddcci_dsp_vcp_set(fd, DDCCI_VCP_BRIGHTNESS, &b_new, &b_old, &b_max) < 0) {
        msg_err("%s: failed to set brightness value", ctx->dsp_path);
        break;
      }

      msg_inf("%s: brightness: (%u -> %u) / %u",
        ctx->dsp_path, b_old, b_new, b_max);
    } break;

    case KEY_DDCCI_VCP_SET_CONTRAST: {
      vi_u08 c_new, c_old, c_max;

      c_new = wrk->val;
      c_old = c_max = 0;
      msg_dbg("%s: ddcci.vcp-set-contrast: %u", ctx->dsp_path, c_new);

      if (ddcci_dsp_vcp_set(fd, DDCCI_VCP_CONTRAST, &c_new, &c_old, &c_max) < 0) {
        msg_err("%s: failed to set contrast value", ctx->dsp_path);
        break;
      }

      msg_inf("%s: contrast: (%u -> %u) / %u",
        ctx->dsp_path, c_old, c_new, c_max);
    } break;

    default: {
      msg_err("%s: unknown ddcci command", ctx->dsp_path);
    } break;
  }

  close(fd);
  return NULL;
}

static int
ddcci_proc(args_t *args)
{
  vi_list    ctxs;
  ddcci_ctx *ctx;
  ddcci_wrk *wrks, *w;
  size_t     nctxs;

  nctxs = ddcci_ctx_list_init(&ctxs);
  if (!nctxs)
    return 0;

  wrks = calloc(nctxs, sizeof(*wrks));
  if (!wrks)
    goto out;

  w = wrks;
  vi_list_each_data(ctx, &ctxs, node) {
    w->ctx = ctx;
    w->cmd = args->cmd;
    w->val = args->ddcci.val;
    pthread_create(&w->tid, NULL, ddcci_wrk_routine, w);
    w++;
  }

  w = wrks;
  vi_list_each_data(ctx, &ctxs, node) {
    pthread_join(w->tid, NULL);
    w++;
  }

  free(wrks);

out:
  ddcci_ctx_list_fini(&ctxs);
  return 0;
}

#endif/* << ddcci processing */

int
main(int argc, char **argv)
{
  args_t args;
  args_parse(&args, argc, argv);

  if (args.cmd & CMD_I2C_MASK)
    return i2c_proc(&args);

  if (args.cmd & CMD_DDCCI_MASK)
    return ddcci_proc(&args);

  return EXIT_FAILURE;
}
