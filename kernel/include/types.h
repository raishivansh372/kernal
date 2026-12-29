/* kernal/types.h — core types used across the kernel */
#ifndef KERNAL_TYPES_H
#define KERNAL_TYPES_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

typedef int8_t   i8;
typedef int16_t  i16;
typedef int32_t  i32;
typedef int64_t  i64;

/* NULL-safe bool alias so headers stay dependency-light */
typedef bool     kbool;

#endif /* KERNAL_TYPES_H */