#include "args.h"
#include "version.h"

#include <vi-lib/vi-lib.h>
#include <vi-log/vi-log.h>

#include <vi-lib/misc/argp.h>

#include <limits.h>
#include <sys/dir.h>
#include <sys/stat.h>
#include <sys/unistd.h>

char const *argp_program_version     = VI_DDCCI_NAME " " VI_DDCCI_VERSION_FULL;
char const *argp_program_bug_address = "<" VI_DDCCI_BUG_ADDRESS ">";

/* Reserved option keys:
   1. GNU `argp` internal parser keys (`<argp.h>`):
        ARGP_KEY_ARG     (0)
        ARGP_KEY_END     (0x1000001)
        ARGP_KEY_NO_ARGS (0x1000002)
        ARGP_KEY_INIT    (0x1000003)
        ARGP_KEY_SUCCESS (0x1000004)
        ARGP_KEY_ERROR   (0x1000005)
        ARGP_KEY_ARGS    (0x1000006)
        ARGP_KEY_FINI    (0x1000007)

   2. GNU `argp` built-in standard options (unless `ARGP_NO_HELP` is set):
        '?'  (--help)
        'V'  (--version, claimed automatically when `argp_program_version` is set)
             (--usage, long-only, key -3)

   3. Child `argp` parsers (`vi-log`, see `<vi-log/vi-log.h>`):
        'L'  (--log-level)
        'Q'  (--log-quiet)

   4. Long-only custom keys (`arg_key_custom(i)` -> `0x100 + i`):
        Must stay in `[0x100 .. 0xFFFF]` so they never collide with printable ASCII
        short flags (`0x01..0xFF`) or `ARGP_KEY_*` constants (`>= 0x1000000`). */

#define arg_key_custom(i)           (0x100 + (i))

#define ARG_KEY_PROBE               arg_key_custom(0)
#define ARG_KEY_CAPABILITIES        arg_key_custom(1)
#define ARG_KEY_VCP                 arg_key_custom(2)

#define ARG_KEY_LUMINANCE           'l'
#define ARG_KEY_BRIGHTNESS          'b'
#define ARG_KEY_CONTRAST            'c'
#define ARG_KEY_COLOR_PRESET        's'
#define ARG_KEY_DISPLAY_APPLICATION 'a'

#define ARG_KEY_DEVICE              'd'
#define ARG_KEY_JOBS                'j'
#define ARG_KEY_FORCE               'f'
#define ARG_KEY_VERBOSE             'v'

#define ARG_KEY_NO_CACHE            arg_key_custom(3)
#define ARG_KEY_CACHE_PREFIX        arg_key_custom(4)

static i2c_num           __dev_nums[I2C_NUM_MAX_COUNT]       = {0};
static usize             __n_dev_nums                        = 0;
static bool              __dev_nums_specified                = false;
static cmd_code          __cmd_code                          = CMD_NONE;
static struct cmd_vcp_op __cmd_vcp_ops[CMD_VCP_OP_MAX_COUNT] = {0};
static usize             __n_cmd_vcp_ops                     = {0};
static usize             __jobs                              = {0};
static bool              __force                             = false;
static bool              __verbose                           = false;
static bool              __no_cache                          = false;
static char             *__cache_prefix                      = nullptr;
static char              __home_cache_s[PATH_MAX]            = {0};

struct i2c_num_span
arg__dev_nums()
{ return make_span_v(struct i2c_num_span, __dev_nums, __n_dev_nums); }

bool
arg__dev_nums_specified()
{ return __dev_nums_specified; }

cmd_code
arg__cmd_code()
{ return __cmd_code; }

struct cmd_vcp_op_span
arg__cmd_vcp_ops()
{ return make_span_v(struct cmd_vcp_op_span, __cmd_vcp_ops, __n_cmd_vcp_ops); }

usize
arg__jobs()
{ return __jobs; }

bool
arg__force()
{ return __force; }

bool
arg__verbose()
{ return __verbose; }

char const *
arg__cache_prefix()
{ return __cache_prefix; }

#ifndef NDEBUG
#include <vi-lib/utility/string_builder.h>

static inline char const *
__cmd_code_s(cmd_code code)
{
  switch (code) {
    case CMD_PROBE:        return "probe";
    case CMD_CAPABILITIES: return "capabilities";
    case CMD_VCP:          return "vcp";
    default:               return "<empty>";
  }
}

static inline char const *
__cmd_vcp_set_mode_s(cmd_vcp_set_mode mode)
{
  switch (mode) {
    case CMD_VCP_SET_INC: return "+";
    case CMD_VCP_SET_DEC: return "-";
    case CMD_VCP_SET_ABS:
    default:              return "";
  }
}

static void
args_debug()
{
  struct string_builder sb;
  struct string_view    sv;

  if (log_level_current() < LOG_LEVEL_DBG || log_quiet())
    return;

  if (sb_ctor(&sb) < 0)
    return;

  discard(sb_append(&sb, "parsed arguments:\n"));
  discard(sb_append(&sb, "  cmd_code:     %s\n", __cmd_code_s(__cmd_code)));
  discard(sb_append(&sb, "  jobs:         %zu\n", __jobs));
  discard(sb_append(&sb, "  force:        %s\n", bool2s(__force)));
  discard(sb_append(&sb, "  verbose:      %s\n", bool2s(__verbose)));
  discard(sb_append(&sb, "  no_cache:     %s\n", bool2s(__no_cache)));
  discard(sb_append(&sb, "  cache_prefix: %s\n", __cache_prefix ?: "<empty>"));

  if (!__n_dev_nums) {
    discard(sb_append(&sb, "  i2c_devs:     <empty>\n"));
  } else {
    discard(sb_append(&sb, "  i2c_devs:\n"));
    for (usize i = 0; i < __n_dev_nums; ++i)
      discard(sb_append(&sb, "    /dev/i2c-%u\n", __dev_nums[i]));
  }

  if (!__n_cmd_vcp_ops) {
    discard(sb_append(&sb, "  cmd_vcps:     <empty>"));
  } else {
    struct cmd_vcp_op const *op;
    u16               const *op_set_value;
    discard(sb_append(&sb, "  cmd_vcps:\n"));
    for (usize i = 0; i < __n_cmd_vcp_ops; ++i) {
      op           = &__cmd_vcp_ops[i];
      op_set_value = opt_try_get(&op->set_value);
      if (op_set_value)
        discard(sb_append(&sb, "    [0x%02x] set %s%u (0x%04x)\n",
                          op->code, __cmd_vcp_set_mode_s(op->set_mode), *op_set_value, *op_set_value));
      else
        discard(sb_append(&sb, "    [0x%02x] get\n", op->code));
    }
  }

  sv = sb_view(&sb);
  sv_rtrim(&sv);
  LogD("%.*s", sv_pr_arg(&sv));

  sb_dtor(&sb);
}
#else
#define args_debug() noop()
#endif

static void
__cmd_code_set(struct argp_state *state, cmd_code code)
{
  if (__cmd_code != CMD_NONE
   && __cmd_code != code)
    argp_error(state, "expected only one command");

  __cmd_code = code;
}

static i32
__i2c_num_cmp(void const *__lhs, void const *__rhs)
{
  i2c_num const lhs = *(i2c_num const *)(__lhs);
  i2c_num const rhs = *(i2c_num const *)(__rhs);
  return (lhs > rhs) - (lhs < rhs);
}

static void
__dev_nums_postprocess(struct argp_state *state)
{
  DIR           *dir;
  struct dirent *ent;

  discard(state);

  if (__n_dev_nums) {
    __dev_nums_specified = true;
    return;
  }

  dir = opendir("/dev");
  if (!dir) {
    LogErrno("failed to open /dev", errno);
    return;
  }

  while ((ent = readdir(dir))) {
    umax num;

    if (strncmp(ent->d_name, "i2c-", 4) != 0)
      continue;

    if (strtoumax_in_range(&num, ent->d_name + 4, 10, 0, I2C_NUM_MAX) < 0)
      continue;

    __dev_nums[__n_dev_nums++] = as(i2c_num, num);
  }
  closedir(dir);

  if (__n_dev_nums >= 2)
    qsort(__dev_nums, __n_dev_nums, size_of(*__dev_nums), __i2c_num_cmp);
}

static void
__cache_postprocess(struct argp_state *state)
{
  char *tmp;

  if (__no_cache) {
    LogI("cache disabled by user");

    if (__cache_prefix) {
      LogW("user provided cache prefix '%s' will be ignored",
           __cache_prefix);
      __cache_prefix = nullptr;
    }
    return;
  }

  while (!__cache_prefix && (tmp = getenv("VI_DDCCI_CACHE_PREFIX"))) {
    if (tmp[0] != '/')
      argp_error(state, "VI_DDCCI_CACHE_PREFIX must be an absolute path");

    if (access(tmp, W_OK | R_OK) == -1)
      argp_error(state, "can't read/write to specified "
                        "VI_DDCCI_CACHE_PREFIX, or it doesn't exist");

    __cache_prefix = tmp;
    return;
  }

  while (!__cache_prefix && (tmp = getenv("XDG_CACHE_HOME"))) {
    if (tmp[0] != '/') {
      LogW("XDG_CACHE_HOME was ignored: is not an absolute path");
      break;
    }
    if (access(tmp, W_OK | R_OK) == -1) {
      LogW("XDG_CACHE_HOME was ignored: can't read/write, or it doesn't exist");
      break;
    }

    __cache_prefix = tmp;
    return;
  }

  while (!__cache_prefix && (tmp = getenv("HOME"))) {
    i32 n;

    if (tmp[0] != '/') {
      LogW("HOME was ignored: is not an absolute path");
      break;
    }

    n = snprintf(__home_cache_s, size_of(__home_cache_s), "%s/.cache", tmp);
    if (n < 0 || as_usize(n) >= size_of(__home_cache_s)) {
      LogW("HOME/.cache path exceeds PATH_MAX, ignored");
      break;
    }

    if (mkdir(__home_cache_s, 0755) == -1 && errno != EEXIST) {
      LogW("failed to create \"%s\": %s", __home_cache_s, strerror(errno));
      break;
    }

    if (access(__home_cache_s, W_OK | R_OK) == -1) {
      LogW("\"%s\" was ignored: can't read/write, or is not a directory",
           __home_cache_s);
      break;
    }

    __cache_prefix = __home_cache_s;
    return;
  }

  while (!__cache_prefix && (tmp = getenv("TMPDIR"))) {
    if (tmp[0] != '/') {
      LogW("TMPDIR was ignored: is not an absolute path");
      break;
    }
    if (access(tmp, W_OK | R_OK) == -1) {
      LogW("TMPDIR was ignored: can't read/write, or it doesn't exist");
      break;
    }

    __cache_prefix = tmp;
    return;
  }

  while (!__cache_prefix && (tmp = "/tmp")) {
    if (access(tmp, W_OK | R_OK) == -1) {
      LogW("\"/tmp\" was ignored: can't read/write, or it doesn't exist");
      break;
    }

    __cache_prefix = tmp;
    return;
  }

  if (!__cache_prefix)
    LogW("failed to select cache prefix (cache implicitly disabled)");
}

static error_t
args_parser(i32 key, char *arg, struct argp_state *state)
{
  switch (key) {
    case ARG_KEY_PROBE:
      __cmd_code_set(state, CMD_PROBE);
      break;

    case ARG_KEY_CAPABILITIES:
      __cmd_code_set(state, CMD_CAPABILITIES);
      break;

    case ARG_KEY_VCP:                 __fallthrough;
    case ARG_KEY_LUMINANCE:           __fallthrough;
    case ARG_KEY_BRIGHTNESS:          __fallthrough;
    case ARG_KEY_COLOR_PRESET:        __fallthrough;
    case ARG_KEY_DISPLAY_APPLICATION: __fallthrough;
    case ARG_KEY_CONTRAST: {
      struct cmd_vcp_op  arg_op;
      char              *arg_set_value;

      __cmd_code_set(state, CMD_VCP);

      if (key == ARG_KEY_VCP) {
        umax code;
        i32  rc;

        if ((arg_set_value = strchr(arg, '='))) {
          if (!*(arg_set_value + 1))
            argp_error(state, "vcp value can't be empty");

          *arg_set_value++ = '\0';
        }
        if ((rc = strtoumax_in_range(&code, arg, 0, 0, DDCCI_VCP_OP_CODE_MAX_COUNT - 1)) < 0)
          argp_error(state,
            (rc == -EINVAL) ? "vcp op code is invalid" :
            (rc == -ERANGE) ? "vcp op code is out of standard range [0x00..0xFF]" :
                              "vcp op code parsing error");

        arg_op.code = code;
      } else {
        switch (key) {
          case ARG_KEY_LUMINANCE:  __fallthrough;
          case ARG_KEY_BRIGHTNESS:
            arg_op.code = 0x10;
            break;
          case ARG_KEY_CONTRAST:
            arg_op.code = 0x12;
            break;
          case ARG_KEY_COLOR_PRESET:
            arg_op.code = 0x14;
            break;
          case ARG_KEY_DISPLAY_APPLICATION:
            arg_op.code = 0xdc;
            break;
        }
        arg_set_value = arg;
      }

      if (!arg_set_value) {
        arg_op.set_mode = CMD_VCP_SET_ABS;
        opt_reset(&arg_op.set_value);
      } else {
        umax set_value;
        i32  rc;

        switch (*arg_set_value) {
          case '+': {
            arg_op.set_mode = CMD_VCP_SET_INC;
            ++arg_set_value;
          } break;
          case '-': {
            arg_op.set_mode = CMD_VCP_SET_DEC;
            ++arg_set_value;
          } break;
          default: {
            arg_op.set_mode = CMD_VCP_SET_ABS;
          } break;
        }

        if (!*arg_set_value)
          argp_error(state, "vcp set value can't be empty");

        if ((rc = strtoumax_in_range(&set_value, arg_set_value, 0, 0, 0xFFFF)) < 0)
          argp_error(state,
            (rc == -EINVAL) ? "vcp set value is invalid" :
            (rc == -ERANGE) ? "vcp set value is out of range [0x0000..0xFFFF]" :
                              "vcp set value parsing error");

        opt_emplace(&arg_op.set_value, set_value);
      }

      { /* replace or append */
        usize i;
        for (i = 0; i < __n_cmd_vcp_ops; ++i) {
          struct cmd_vcp_op *op = &__cmd_vcp_ops[i];
          if (op->code == arg_op.code) {
            op->set_mode = arg_op.set_mode;
            opt_swap(&op->set_value, &arg_op.set_value);
            break;
          }
        }
        if (i == __n_cmd_vcp_ops)
          __cmd_vcp_ops[__n_cmd_vcp_ops++] = arg_op;
      }
    } break;

    case ARG_KEY_DEVICE: {
      umax  num;
      i32   rc;
      usize i;

      if ((rc = strtoumax_in_range(&num, arg, 10, 0, I2C_NUM_MAX)) < 0)
        argp_error(state,
          (rc == -EINVAL) ? "device number is invalid" :
          (rc == -ERANGE) ? "device number is out of range [0..255]" :
                            "device number parsing error");

      for (i = 0; i < __n_dev_nums; ++i) {
        if (__dev_nums[i] == as(i2c_num, num))
          break;
      }
      if (i == __n_dev_nums)
        __dev_nums[__n_dev_nums++] = as(i2c_num, num);
    } break;

    case ARG_KEY_JOBS: {
      umax jobs;
      i32  rc;
      if ((rc = strtoumax_in_range(&jobs, arg, 10, 0, SIZE_MAX)) < 0)
        argp_error(state,
          (rc == -EINVAL) ? "jobs number is invalid" :
          (rc == -ERANGE) ? "jobs number is out of range [0..SIZE_MAX]" :
                            "jobs number parsing error");
      __jobs = as_usize(jobs);
    } break;

    case ARG_KEY_FORCE:
      __force = true;
      break;

    case ARG_KEY_VERBOSE:
      __verbose = true;
      break;

    case ARG_KEY_NO_CACHE:
      __no_cache = true;
      break;

    case ARG_KEY_CACHE_PREFIX: {
      if (arg[0] != '/')
        argp_error(state, "cache prefix must be an absolute path");

      if (access(arg, W_OK | R_OK) == -1)
        argp_error(state, "can't read/write at specified "
                          "cache prefix, or it doesn't exist");

      __cache_prefix = arg;
    } break;

    case ARGP_KEY_FINI: {
      if (__cmd_code == CMD_NONE) {
        argp_state_help(state, stdout, ARGP_HELP_STD_HELP);
        unreachable();
      }

      __dev_nums_postprocess(state);
      __cache_postprocess(state);
    } break;

    default:
      return ARGP_ERR_UNKNOWN;
  }

  return 0;
}

void
args_init(i32 argc, char **argv)
{
#define next_group __LINE__
#define same_group 0

  struct argp_option options[] = {
    argp_options_group("COMMANDS", next_group),
      { "probe", ARG_KEY_PROBE,
        nullptr, 0,
        "List /dev/i2c-* buses supporting DDC/CI (includes EDID info with -v).",
        same_group },

      { "caps", ARG_KEY_CAPABILITIES,
        nullptr, 0,
        "Print raw DDC/CI capabilities (parsed details with -v).",
        next_group },
      { "capabilities", 0,
        nullptr, OPTION_ALIAS,
        nullptr,
        same_group },

      { "vcp", ARG_KEY_VCP,
        "<code[=val]>", 0,
        "Get or set VCP feature <code>. "
        "Prefix <val> with '+' or '-' for relative adjustment.",
        next_group },

    argp_options_group("COMMAND ALIASES", next_group),
      { "luminance", ARG_KEY_LUMINANCE,
        "<val>", OPTION_ARG_OPTIONAL,
        "Get or set luminance / brightness (VCP 0x10).",
        same_group },
      { "brightness", ARG_KEY_BRIGHTNESS,
        nullptr, OPTION_ALIAS,
        nullptr,
        same_group },

      { "contrast", ARG_KEY_CONTRAST,
        "<val>", OPTION_ARG_OPTIONAL,
        "Get or set contrast (VCP 0x12).",
        next_group },

      { "color-preset", ARG_KEY_COLOR_PRESET,
        "<val>", OPTION_ARG_OPTIONAL,
        "Get or set color preset (VCP 0x14).",
        next_group },

      { "display-application", ARG_KEY_DISPLAY_APPLICATION,
        "<val>", OPTION_ARG_OPTIONAL,
        "Get or set display application mode (VCP 0xDC).",
        next_group },

    argp_options_group("OPTIONS", next_group),
      { "device", ARG_KEY_DEVICE,
        "<num>", 0,
        "Target /dev/i2c-<num>; repeatable (default: all DDC/CI devices).",
        same_group },

      { "jobs", ARG_KEY_JOBS,
        "<jobs>", 0,
        "Max concurrent worker threads (default: CPU count).",
        next_group },

      { "force", ARG_KEY_FORCE,
        nullptr, 0,
        "Bypass cache and VCP capability/range safety checks.",
        next_group },

      { "verbose", ARG_KEY_VERBOSE,
        nullptr, 0,
        "Show detailed output (EDID, VCP names, and value ranges).",
        next_group },

      { "no-cache", ARG_KEY_NO_CACHE,
        nullptr, 0,
        "Disable reading and writing the capabilities cache.",
        next_group },

      { "cache-prefix", ARG_KEY_CACHE_PREFIX,
        "<dir>", 0,
        "Base directory for capabilities cache (default: $XDG_CACHE_HOME or ~/.cache).",
        next_group },

    argp_option_sentinel()
  };

  struct argp_child children[] = {
    { log_argp(), 0, "LOGGER", next_group },
    argp_child_sentinel()
  };

#undef next_group
#undef same_group

  struct argp argp = {
    .options  = options,
    .parser   = args_parser,
    .children = children,
    .args_doc = "<COMMAND>",
    .doc      = "Control external monitor settings (brightness, contrast, color presets, "
                "and VCP features) via the VESA DDC/CI protocol over Linux /dev/i2c-* buses.",
  };

  argp_parse(&argp, argc, argv, 0, 0, nullptr);
  args_debug();
}

void
args_fini()
{ noop(); }
