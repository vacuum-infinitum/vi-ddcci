#ifndef __DDC_ID__EDID_BASE_PARSER_H
#define __DDC_ID__EDID_BASE_PARSER_H

#include <vi-lib/compiler/types.h>
struct edid_base;

typedef struct {
  char str[4];
} edid_base_manufacturer;

edid_base_manufacturer
edid_base_parse_manufacturer(struct edid_base const *edid);


typedef u16 edid_base_product_code;

edid_base_product_code
edid_base_parse_product_code(struct edid_base const *edid);


typedef u32 edid_base_serial_number;

edid_base_serial_number
edid_base_parse_serial_number(struct edid_base const *edid);


typedef struct {
  char str[64];
} edid_base_manufacture_date;

edid_base_manufacture_date
edid_base_parse_manufacture_date(struct edid_base const *edid);


typedef struct {
  char str[7];
} edid_base_version;

edid_base_version
edid_base_parse_version(struct edid_base const *edid);

#endif // __DDC_ID__EDID_BASE_PARSER_H
