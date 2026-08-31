#include "args.h"

#include <vi-lib/vi-lib.h>
#include <vi-log/vi-log.h>

#include <vi-lib/misc/argp.h>

#include <unistd.h>

/* occupied keys:
   vi-log
     --log-level 'L'
     --log-level 'Q' */

#define arg_key_custom(i)           (0x100 + (i))

#define ARG_KEY_PROBE               'P'
#define ARG_KEY_CAPABILITIES        'C'
#define ARG_KEY_VCP                 'V'

#define ARG_KEY_LUMINANCE           'l'
#define ARG_KEY_BRIGHTNESS          'b'
#define ARG_KEY_CONTRAST            'c'
#define ARG_KEY_COLOR_PRESET        's'
#define ARG_KEY_DISPLAY_APPLICATION 'a'

#define ARG_KEY_DEVICE              'd'
#define ARG_KEY_JOBS                'j'
#define ARG_KEY_FORCE               'f'
#define ARG_KEY_VERBOSE             'v'

#define ARG_KEY_NO_CACHE            arg_key_custom(0)
#define ARG_KEY_CACHE_PREFIX        arg_key_custom(1)

static struct i2c_num_array  __dev_nums     = {0};
static cmd_code              __cmd_code     = CMD_NONE;
static struct cmd_vcp        __cmd_vcp      = {0};
static size_t                __jobs         = {0};
static bool                  __force        = false;
static bool                  __verbose      = false;
static bool                  __no_cache     = false;
static char                 *__cache_prefix = nullptr;


struct i2c_num_array const *
arg__dev_nums()
{
  return &__dev_nums;
}

cmd_code
arg__cmd_code()
{
  return __cmd_code;
}

struct cmd_vcp const *
arg__cmd_vcp()
{
  return &__cmd_vcp;
}

size_t
arg__jobs()
{
  return __jobs;
}

bool
arg__force()
{
  return __force;
}

bool
arg__verbose()
{
  return __verbose;
}

char const *
arg__cache_prefix()
{
  return __cache_prefix;
}

#ifndef NDEBUG
static inline char const *
__cmd_code_s()
{
  switch (__cmd_code) {
    case CMD_PROBE:        return "probe";
    case CMD_CAPABILITIES: return "capabilities";
    case CMD_VCP:          return "vcp";
    default:               return "<empty>";
  }
}

static void
args_debug(int x __unused)
{
  int indent = 0;
#define IndentEnter ++indent
#define IndentLeave --indent
#define LogD_indent(format, args...) \
  LogD("%*s" format, (indent * 4), "", ##args)

  if (array_empty(&__dev_nums)) {
    LogD_indent("i2c_devs: <empty>");
  } else {
    LogD_indent("i2c_devs:");
    IndentEnter; {
      i2c_num *dev_num;
      array_for_each(dev_num, &__dev_nums) {
        LogD_indent("/dev/i2c-%u", *dev_num);
      }
    IndentLeave; }
  }

  LogD_indent("cmd_code: %s", __cmd_code_s());

  if (array_empty(&__cmd_vcp)) {
    LogD_indent("cmd_vcps: <empty>");
  } else {
    LogD_indent("cmd_vcps:");
    IndentEnter; {
      struct cmd_vcp_op *op;
      array_for_each(op, &__cmd_vcp) {
        u16 *value;
        if ((value = opt_try_get(&op->set_value)))
          LogD_indent("set 0x%02x to %u", op->code, *value);
        else
          LogD_indent("get 0x%02x", op->code);
      }
    IndentLeave; }
  }

  LogD_indent("verbose: %s", bool2s(__verbose));
  LogD_indent("cache_prefix: \"%s\"", __cache_prefix ?: "<empty>");

#undef LogD_indent
#undef IndentLeave
#undef IndentEnter
}
#else
#define args_debug(...) discard(__VA_ARGS__)
#endif

static void
__cmd_code_set(struct argp_state *state, cmd_code code)
{
  if (__cmd_code != CMD_NONE
   && __cmd_code != code)
    argp_error(state, "expected only one command");

  __cmd_code = code;
}

static void
__dev_nums_postprocess(struct argp_state *state)
{
  char    dev_path[32] = {0};
  i2c_num dev_num;

  discard(state);

  if (!array_empty(&__dev_nums))
    return;

  for (dev_num = 0; dev_num <= I2C_NUM_MAX; ++dev_num) {
    snprintf(dev_path, size_of(dev_path), "/dev/i2c-%u", dev_num);
    if (access(dev_path, F_OK) != 0)
      continue;

    array_push_back(&__dev_nums, &dev_num);
  }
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
args_parser(int key, char *arg, struct argp_state *state)
{
  switch (key) {
    case ARG_KEY_PROBE:
      __cmd_code_set(state, CMD_PROBE);
      break;

    case ARG_KEY_CAPABILITIES:
      __cmd_code_set(state, CMD_CAPABILITIES);
      break;

    case ARG_KEY_VCP:                 fallthrough;
    case ARG_KEY_LUMINANCE:           fallthrough;
    case ARG_KEY_BRIGHTNESS:          fallthrough;
    case ARG_KEY_COLOR_PRESET:        fallthrough;
    case ARG_KEY_DISPLAY_APPLICATION: fallthrough;
    case ARG_KEY_CONTRAST:   {
      struct cmd_vcp_op arg_vcp;
      char          *arg_set_value;

      __cmd_code_set(state, CMD_VCP);

      if (key == ARG_KEY_VCP) {
        umax code;
        int  rc;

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

        arg_vcp.code = code;
      } else {
        switch (key) {
          case ARG_KEY_LUMINANCE:  fallthrough;
          case ARG_KEY_BRIGHTNESS:
            arg_vcp.code = 0x10;
            break;
          case ARG_KEY_CONTRAST:
            arg_vcp.code = 0x12;
            break;
          case ARG_KEY_COLOR_PRESET:
            arg_vcp.code = 0x14;
            break;
          case ARG_KEY_DISPLAY_APPLICATION:
            arg_vcp.code = 0xdc;
            break;
        }
        arg_set_value = arg;
      }

      if (!arg_set_value)
        opt_reset(&arg_vcp.set_value);
      else {
        umax set_value;
        int  rc;
        if ((rc = strtoumax_in_range(&set_value, arg_set_value, 0, 0, 0xFFFF)) < 0)
          argp_error(state,
            (rc == -EINVAL) ? "vcp set value is invalid" :
            (rc == -ERANGE) ? "vcp set value is out of range [0x0000..0xFFFF]" :
                              "vcp set value parsing error");

        opt_emplace(&arg_vcp.set_value, set_value);
      }

      { /* replace or append */
        struct cmd_vcp_op *vcp;
        array_for_each(vcp, &__cmd_vcp) {
          if (vcp->code == arg_vcp.code) {
            opt_swap(&vcp->set_value, &arg_vcp.set_value);
            break;
          }
        }
        if (vcp == array_it_end(&__cmd_vcp))
          array_push_back(&__cmd_vcp, &arg_vcp);
      }
    } break;

    case ARG_KEY_DEVICE: {
      umax  dev_num;
      int   rc;
      if ((rc = strtoumax_in_range(&dev_num, arg, 10, 0, I2C_NUM_MAX)) < 0)
        argp_error(state,
          (rc == -EINVAL) ? "device number is invalid" :
          (rc == -ERANGE) ? "device number is out of range [0..255]" :
                            "device number parsing error");

      array_emplace_back(&__dev_nums, dev_num);
    } break;

    case ARG_KEY_JOBS: {
      umax jobs;
      int  rc;
      if ((rc = strtoumax_in_range(&jobs, arg, 10, 0, UINTMAX_MAX)) < 0)
        argp_error(state,
          (rc == -EINVAL) ? "jobs number is invalid" :
          (rc == -ERANGE) ? "jobs number is out of range [0..UMAX_MAX]" :
                            "jobs number parsing error");
      __jobs = (size_t)(jobs);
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
        argp_error(state, "cache prefix must be an absoulte path");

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
args_init(int argc, char **argv)
{
#define next_group __LINE__
#define same_group 0

  struct argp_option options[] = {
    argp_options_group("COMMANDS", next_group),
      { "probe", ARG_KEY_PROBE,
        nullptr, 0,
        "Prints \"/dev/i2c-*\" device(-s) that have "
        "DDC/CI support. "
        "For --verbose also prints some info from "
        "EDID Base Block.",
        same_group },

      { "caps", ARG_KEY_CAPABILITIES,
        nullptr, 0,
        "Prints DDC/CI capability string(-s).",
        next_group },
      { "capabilities", 0,
        nullptr, OPTION_ALIAS,
        nullptr,
        same_group },

      { "vcp", ARG_KEY_VCP,
        "<op_code>[=<set_value>]", 0,
        "Either prints current and maximum values, "
        "or sets current value to <set_value> for <op_code>.",
        next_group },

    argp_options_group("COMMAND ALIASES", next_group),
      { "luminance", ARG_KEY_LUMINANCE,
        "<val>", OPTION_ARG_OPTIONAL,
        "Alias for \"--vcp 0x10[=<val>]\"",
        same_group },
      { "brightness", ARG_KEY_BRIGHTNESS,
        nullptr, OPTION_ALIAS,
        nullptr,
        same_group },

      { "contrast", ARG_KEY_CONTRAST,
        "<val>", OPTION_ARG_OPTIONAL,
        "Alias for \"--vcp 0x12[=<val>]\"",
        next_group },

      { "color-preset", ARG_KEY_COLOR_PRESET,
        "<val>", OPTION_ARG_OPTIONAL,
        "Alias for \"--vcp 0x14[=<val>]\"",
        next_group },

      { "display-application", ARG_KEY_DISPLAY_APPLICATION,
        "<val>", OPTION_ARG_OPTIONAL,
        "Alias for \"--vcp 0xDC[=<val>]\"",
        next_group },

    argp_options_group("OPTIONS", next_group),
      { "device", ARG_KEY_DEVICE,
        "<num>", 0,
        "Specifies \"/dev/i2c-<num>\" device to work with.\n"
        "Default behaviour is to work with every device "
        "that supports DDC/CI.",
        same_group },

      { "jobs", ARG_KEY_JOBS,
        "<jobs>", 0,
        "Specifies the number of jobs to run simultaneously.",
        next_group, },

      { "force", ARG_KEY_FORCE,
        nullptr, 0,
        "Ignore cache, all safety checks, and try to execute "
        "DDC/CI command forcefully. ",
        next_group, },

      { "verbose", ARG_KEY_VERBOSE,
        nullptr, 0,
        "Print verbose output.",
        next_group, },

      { "no-cache", ARG_KEY_NO_CACHE,
        nullptr, 0,
        "Disables caching entirely.",
        next_group },

      { "cache-prefix", ARG_KEY_CACHE_PREFIX,
        "<dir>", 0,
        "Specifies prefix path for cache directory.\n"
        "Each cache entry is a directory named "
        "\"i2c-<num>\" that contains sysfs-like property-files.",
        next_group, },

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
  };

  array_ctor_capped(&__dev_nums, 8);
  array_ctor_capped(&__cmd_vcp,  8);

  argp_parse(&argp, argc, argv, 0, 0, nullptr);
  args_debug(0);
}

void
args_fini()
{
  array_dtor(&__cmd_vcp);
  array_dtor(&__dev_nums);
}
