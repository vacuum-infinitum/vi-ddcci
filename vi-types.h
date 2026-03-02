#ifndef __VI_TYPES_H
#define __VI_TYPES_H

#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdbool.h>

typedef int8_t   vi_s08;
typedef int16_t  vi_s16;
typedef int32_t  vi_s32;
typedef int64_t  vi_s64;

typedef uint8_t  vi_u08;
typedef uint16_t vi_u16;
typedef uint32_t vi_u32;
typedef uint64_t vi_u64;

typedef float    vi_f32;
typedef double   vi_f64;

#define vi_null(type)                ((type *)(0))
#define vi_member(type, member)      (vi_null(type)->member)
#define vi_member_type(type, member) typeof(vi_member(type, member))
#define vi_member_size(type, member) sizeof(vi_member(type, member))

#ifdef offsetof
# define vi_member_offset(type, member) ((size_t)(offsetof(type, member)))
#else
# define vi_member_offset(type, member) ((size_t)(&vi_member(type, member)))
#endif

#ifdef container_of
# define vi_member_container(base, type, member) container_of(base, type, member)
#else
# define vi_member_container(base, type, member)                        \
  ({                                                                    \
    const vi_member_type(type, member) *__tm_base = (base);             \
    (type *)((vi_u08 *)(__tm_base) - vi_member_offset(type, member)); \
  })
#endif

#endif//__VI_TYPES_H
