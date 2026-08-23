#ifndef __DDC_ID__EDID_STRUCT_H
#define __DDC_ID__EDID_STRUCT_H

#include "edid_base_struct.h"
#include "edid_extension_struct.h"

struct edid {
  struct edid_base       base;
  struct edid_extension *extensions;
};

#endif // __DDC_ID__EDID_STRUCT_H
