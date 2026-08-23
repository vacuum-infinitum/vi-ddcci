#include "caps_string.h"
#include "caps_string_struct.h"

#include <vi-lib/vi-lib.h>

void
ddcci_caps_string_dtor(struct ddcci_caps_string *string)
{
  setfree(string->data);
  memzero(string);
}