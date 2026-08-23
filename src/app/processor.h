#ifndef __APP__PROCESSOR_H
#define __APP__PROCESSOR_H

#include "i2c/dev_num.h"

struct processor;
struct reporter;

bool
processor_init(struct processor *proc, i2c_num num, struct reporter *rp);

void
processor_fini(struct processor *proc);

void
processor_exec(struct processor *proc);

#endif // __APP__PROCESSOR_H
