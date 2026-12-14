#ifndef __APP__ARGS_H
#define __APP__ARGS_H

#include <vi-lib/compiler/attributes.h>

#include "i2c/dev_num.h"
#include "cmds.h"

struct_array(i2c_num_array, i2c_num);

void
args_init(i32 argc, char **argv);

void
args_fini();

extern_inline struct i2c_num_array const *
arg__dev_nums();

extern_inline bool
arg__dev_nums_specified();

extern_inline cmd_code
arg__cmd_code();

extern_inline struct cmd_vcp const *
arg__cmd_vcp();

extern_inline usize
arg__jobs();

extern_inline bool
arg__force();

extern_inline bool
arg__verbose();

extern_inline char const *
arg__cache_prefix();

#endif // __APP__ARGS_H
