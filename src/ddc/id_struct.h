#ifndef __DDC__ID_STRUCT_H
#define __DDC__ID_STRUCT_H

#include "id/edid_struct.h"

typedef u8 ddc_id_type;
#define DDC_ID_TYPE_NONE      0b00000000
#define DDC_ID_TYPE_EDID      0b00000001
#define DDC_ID_TYPE_DisplayID 0b00000010

/* This structure represents collection of
   display identifiers: EDID, DisplayID, etc. */
struct ddc_id {
  ddc_id_type type;
  struct edid edid;
/*TODO:       display_id */
};

#endif // __DDC__ID_STRUCT_H
