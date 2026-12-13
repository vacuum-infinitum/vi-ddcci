#ifndef __DDC__DEV_H
#define __DDC__DEV_H

#include "i2c/dev_num.h"

struct ddc_dev;

i32
ddc_dev_ctor(struct ddc_dev *dev, i2c_num num);

void
ddc_dev_dtor(struct ddc_dev *dev);

i32
ddc_dev_init_id_base(struct ddc_dev *dev);

i32
ddc_dev_init_id_extensions(struct ddc_dev *dev);

#endif // __DDC__DEV_H
