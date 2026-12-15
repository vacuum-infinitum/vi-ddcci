#include "edid_base_parser.h"
#include "edid_base_struct.h"

#include <vi-lib/vi-lib.h>
#include <time.h>

edid_base_manufacturer
edid_base_parse_manufacturer(struct edid_base const *edid)
{
  edid_base_manufacturer res;
  u16                    pnpid;

  pnpid = (edid->manufacturer[0] << 8)
        | (edid->manufacturer[1] << 0);

  res.str[0] = '@' | (char)((pnpid & 0x7C00) >> 10);
  res.str[1] = '@' | (char)((pnpid & 0x03E0) >>  5);
  res.str[2] = '@' | (char)((pnpid & 0x001F) >>  0);
  res.str[3] = '\0';
  return res;
}

edid_base_product_code
edid_base_parse_product_code(struct edid_base const *edid)
{
  return as_u16(edid->product_code[0] << 0)
       | as_u16(edid->product_code[1] << 8);
}

edid_base_serial_number
edid_base_parse_serial_number(struct edid_base const *edid)
{
  return as_u32(edid->serial_number[0] <<  0)
       | as_u32(edid->serial_number[1] <<  8)
       | as_u32(edid->serial_number[2] << 16)
       | as_u32(edid->serial_number[3] << 24);
}

static always_inline u16
get_edid_base_manufacture_year(struct edid_base const *edid)
{ return 1990 + edid->manufacture_year; }

static char const *
get_edid_base_manufacture_month(struct edid_base const *edid)
{
  static char const * const month[] = {
    "Jan", "Feb", "Mar", "Apr", "May", "Jun",
    "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
  };

  if (edid->manufacture_week < 0x01 || edid->manufacture_week > 0x36)
    return nullptr;

  struct tm tm = {
    .tm_year  = (1990 + edid->manufacture_year) - 1900,
    .tm_mon   = 0,
    .tm_mday  = 1 + (edid->manufacture_week - 1) * 7,
    .tm_isdst = -1,
  };

  if (mktime(&tm) == (time_t)(-1) || tm.tm_mon < 0 || tm.tm_mon > 11)
    return nullptr;

  return month[tm.tm_mon];
}

edid_base_manufacture_date
edid_base_parse_manufacture_date(struct edid_base const *edid)
{
  edid_base_manufacture_date date;

  if (edid->manufacture_week == 0xFF) {
    snprintf(date.str, size_of(date.str),
             "Model Year %u",
             get_edid_base_manufacture_year(edid));
  } else {
    char const *month = get_edid_base_manufacture_month(edid);
    if (month) {
      snprintf(date.str, size_of(date.str),
               "Manufacture Year %u Week %u (%s)",
               get_edid_base_manufacture_year(edid),
               edid->manufacture_week,
               month);
    } else {
      snprintf(date.str, size_of(date.str),
               "Manufacture Year %u",
               get_edid_base_manufacture_year(edid));
    }
  }

  return date;
}

edid_base_version
edid_base_parse_version(struct edid_base const *edid)
{
  edid_base_version version;

  __diag_push();
  __diag_ignore(all, "-Wformat-truncation");
  snprintf(version.str, size_of(version.str),
           "%u.%u", edid->version, edid->revision);
  __diag_pop();

  return version;
}
