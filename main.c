#include "vi-lib/vi-lib.h"
#include "vi-log/vi-log.h"

int
main(int argc, char **argv)
{
  vi_log_inf("template has args: %s", vi_cstr_bool(argc));
  return 0;
}
