#ifndef __APP__CACHE_H
#define __APP__CACHE_H

#include "i2c/dev_num.h"

struct ddcci_dev;

void
cache_init(char const *prefix);

void
cache_fini();

int
cache_load(struct ddcci_dev *dev);

int
cache_store(struct ddcci_dev *dev);

int
cache_purge(i2c_num dev_num);

#endif // __APP__CACHE_H
