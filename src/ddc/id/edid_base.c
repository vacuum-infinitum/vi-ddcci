#include "edid_base.h"
#include "edid_base_struct.h"

#include <vi-lib/vi-lib.h>

/* Supported versions of EDID structure
   defined by VESA E-EDID Standard */
#define EDID_VERSION_SUPPORT             \
  {                                      \
    { 1, 3 }, /* E-EDID Standard rA.1 */ \
    { 1, 4 }, /* E-EDID Standard rA.2 */ \
  }

i32
edid_base_validate(struct edid_base *edid)
{
  u8               const header[]   = EDID_BASE_HEADER;
  struct {u8 v,r;} const versions[] = EDID_VERSION_SUPPORT;
  usize            const nversions  = count_of(versions);
  usize                  i;

  if (memcmp(edid->header, header, size_of(edid->header)))
    return -EINVAL;

  for (i = 0; i < nversions; ++i) {
    if (edid->version  == versions[i].v
     && edid->revision == versions[i].r)
      break;
  }
  if (i == nversions)
    return -ENOTSUP;

  return 0;
}
