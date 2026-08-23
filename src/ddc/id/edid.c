#include "edid.h"
#include "edid_struct.h"

#include <vi-lib/vi-lib.h>

void
edid_dtor(struct edid *edid)
{
  setfree(edid->extensions);
  memzero(edid);
}
