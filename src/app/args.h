#ifndef __APP__ARGS_H
#define __APP__ARGS_H

#include "i2c/dev_num.h"
#include "cmds.h"

struct_array(i2c_num_array, i2c_num);

void
args_init(int argc, char **argv);

void
args_fini();

struct i2c_num_array const *
arg__dev_nums();

cmd_code
arg__cmd_code();

struct cmd_vcp const *
arg__cmd_vcp();

bool
arg__verbose();

char const *
arg__cache_prefix();

bool
arg__force();

size_t
arg__jobs();

#endif // __APP__ARGS_H
