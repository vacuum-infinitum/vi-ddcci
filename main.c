#include <vi-log/vi-log.h>
#include <vi-lib/vi-lib.h>

#include <inttypes.h>

int
main(int argc, char **argv)
{
  char const *sub0, *subN, *target = "this is a make skeleton";

  vi_str_for_each_substr(target, sub0, subN, " ", 1) {
    vi_log_inf("%.*s", (int)(subN - sub0), sub0);
  }

  return 0;
}
