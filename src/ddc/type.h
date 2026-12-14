#ifndef __DDC__TYPE_H
#define __DDC__TYPE_H

#include <vi-lib/compiler/types.h>
#include <vi-lib/compiler/attributes.h>

/* DDC Type defines DDC capability of a display */
typedef u8 ddc_type;
#define DDC_TYPE_NONE 0
#define DDC_TYPE_DDC  1
#define DDC_TYPE_EDDC 2

#endif // __DDC__TYPE_H
