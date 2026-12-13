#ifndef __DDC__DEV_STRUCT_H
#define __DDC__DEV_STRUCT_H

#include "i2c/dev_struct.h"
#include "type.h"
#include "id_struct.h"

struct ddc_dev {
  struct i2c_dev i2c;
  ddc_type       type;
  struct ddc_id  id;
};

static always_inline struct i2c_dev *
ddc_to_i2c(struct ddc_dev *dev)
{ return &dev->i2c; }

static always_inline i2c_num
ddc_dev_num(struct ddc_dev *dev)
{ return i2c_dev_num(ddc_to_i2c(dev)); }

static always_inline ddc_type
ddc_dev_type(struct ddc_dev *dev)
{ return dev->type; }

static always_inline struct ddc_id const *
ddc_dev_id(struct ddc_dev *dev)
{ return &dev->id; }

static always_inline struct edid const *
ddc_dev_edid(struct ddc_dev *dev)
{ return &ddc_dev_id(dev)->edid; }

static always_inline struct edid_base const *
ddc_dev_edid_base(struct ddc_dev *dev)
{ return &ddc_dev_edid(dev)->base; }

static always_inline struct edid_extension const *
ddc_dev_edid_extensions(struct ddc_dev *dev)
{ return ddc_dev_edid(dev)->extensions; }

static always_inline usize
ddc_dev_edid_extensions_count(struct ddc_dev *dev)
{ return ddc_dev_edid_base(dev)->extensions_count; }

#endif // __DDC__DEV_STRUCT_H
