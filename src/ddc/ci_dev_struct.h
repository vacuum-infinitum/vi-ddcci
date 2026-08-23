#ifndef __DDC_CI__DEV_STRUCT_H
#define __DDC_CI__DEV_STRUCT_H

#include "dev_struct.h"
#include "ci/caps_struct.h"

struct ddcci_dev {
  struct ddc_dev    ddc;
  struct ddcci_caps caps;
};

static __always_inline 
struct ddc_dev *
ddcci_to_ddc(struct ddcci_dev *dev)
{
  return &dev->ddc;
}

static __always_inline 
struct i2c_dev *
ddcci_to_i2c(struct ddcci_dev *dev)
{
  return ddc_to_i2c(ddcci_to_ddc(dev));
}

static __always_inline 
i2c_num
ddcci_dev_num(struct ddcci_dev *dev)
{
  return ddc_dev_num(ddcci_to_ddc(dev));
}

static __always_inline 
ddc_type
ddcci_dev_type(struct ddcci_dev *dev)
{
  return ddc_dev_type(ddcci_to_ddc(dev));
}

static __always_inline 
struct ddc_id const *
ddcci_dev_id(struct ddcci_dev *dev)
{
  return ddc_dev_id(ddcci_to_ddc(dev));
}

static __always_inline 
struct edid const *
ddcci_dev_edid(struct ddcci_dev *dev)
{
  return ddc_dev_edid(ddcci_to_ddc(dev));
}

static __always_inline 
struct edid_base const *
ddcci_dev_edid_base(struct ddcci_dev *dev)
{
  return ddc_dev_edid_base(ddcci_to_ddc(dev));
}

static __always_inline 
struct edid_extension const *
ddcci_dev_edid_extensions(struct ddcci_dev *dev)
{
  return ddc_dev_edid_extensions(ddcci_to_ddc(dev));
}

static __always_inline 
size_t
ddcci_dev_edid_extensions_count(struct ddcci_dev *dev)
{
  return ddc_dev_edid_extensions_count(ddcci_to_ddc(dev));
}

static __always_inline 
struct ddcci_caps const *
ddcci_dev_caps(struct ddcci_dev *dev)
{
  return &dev->caps;
}

static __always_inline 
struct string_view
ddcci_dev_caps_string_view(struct ddcci_dev *dev)
{
  return ddcci_caps_string_view(ddcci_dev_caps(dev));
}

#endif // __DDC_CI__DEV_STRUCT_H
