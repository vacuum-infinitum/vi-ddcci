#include "id.h"
#include "id_struct.h"
#include "id/edid.h"

#include <vi-lib/vi-lib.h>

void
ddc_id_dtor(struct ddc_id *id)
{
  if (id->type & DDC_ID_TYPE_EDID)
    edid_dtor(&id->edid);

  if (id->type & DDC_ID_TYPE_DisplayID)
    noop(); /*TODO: display_id_fini(&id->display_id) */

  memzero(id);
}
