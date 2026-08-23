#ifndef __APP__PROCESSOR_STRUCT_H
#define __APP__PROCESSOR_STRUCT_H

#include "ddc/ci_dev_struct.h"

struct reporter;

struct processor {
  struct ddcci_dev  dev;
  struct reporter  *rp;
};

#endif // __APP__PROCESSOR_STRUCT_H
