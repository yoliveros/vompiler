#pragma once

#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>

#if defined(__linux__)
#define OS_LINUX 1
#elif defined(_WIN32)
#define OS_WIN 1
#endif

typedef int8_t i8;
typedef int16_t i16;
typedef int32_t i32;
typedef int64_t i64;
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

typedef size_t usize;

typedef i8 b8;
typedef i32 b32;

typedef float_t f32;
typedef double_t f64;

typedef struct {
  char *str;
  u64 len;
} string8;

#define STRING8_FMT(s8) (i32)(s8).len, (s8).str

#define STRING8_LIT(txt) (string8){.str = txt, .len = sizeof(txt) - 1}

#define STRING8_PTR(txt)                                                       \
  (string8) { .str = txt, .len = strlen(txt) }

static inline u64 KiB(u64 n) { return n << 10; }
static inline u64 MiB(u64 n) { return n << 20; }
static inline u64 GiB(u64 n) { return n << 30; }

static inline u64 MIN(i32 a, i32 b) { return a < b ? a : b; }
static inline u64 MAX(i32 a, i32 b) { return a > b ? a : b; }
static inline u64 ALIGN_UP_POW2(u64 n, u64 p) {
  return (n + (p - 1)) & ~(p - 1);
}
