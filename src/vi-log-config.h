#ifndef __VI_LOG_CONFIG_H
#define __VI_LOG_CONFIG_H

#include "vi-log/vi-log-common.h"

#ifdef NDEBUG
# define VI_LOG_CFG_LEVEL       LOG_LEVEL_OFF
# define VI_LOG_CFG_LEVEL_LIMIT LOG_LEVEL_TRC
#endif

#define VI_LOG_CFG_AGENT_STDERR 1
#define VI_LOG_CFG_AGENT_STDERR_FORMAT \
  LOG_FMTARR_LINE(                     \
    LOG_FMTSYM_MESSAGE_LEVEL_STR,      \
    ' ',                               \
    '[',                               \
    LOG_FMTSYM_SOURCE_FILE_NAME,       \
    ':',                               \
    LOG_FMTSYM_SOURCE_FILE_LINE,       \
    ']',                               \
    ' ',                               \
    LOG_FMTSYM_SOURCE_FUNCTION_NAME,   \
    ':',                               \
    ' ',                               \
    LOG_FMTSYM_MESSAGE_CONTENT         \
  )

#define VI_LOG_CFG_INITFINI_ARRAY 1

#define VI_LOG_CFG_MISC 1

#endif // __VI_LOG_CONFIG_H
