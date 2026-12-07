/* bobris 2026: C library header for the Neuros firmware (C54x: 16-bit
   char and int, 32-bit long). Written from the C standard; declares what
   the firmware and source/RTS use. Same licence as the rest of the firmware. */
#ifndef _STDINT_H_
#define _STDINT_H_

/* no 8-bit type: the smallest unit is 16 bits */
typedef          int   int16_t;
typedef unsigned int  uint16_t;
typedef          long  int32_t;
typedef unsigned long uint32_t;

typedef  int16_t  int_least8_t;
typedef uint16_t uint_least8_t;
typedef  int16_t  int_least16_t;
typedef uint16_t uint_least16_t;
typedef  int32_t  int_least32_t;
typedef uint32_t uint_least32_t;

typedef  int16_t  int_fast8_t;
typedef uint16_t uint_fast8_t;
typedef  int16_t  int_fast16_t;
typedef uint16_t uint_fast16_t;
typedef  int32_t  int_fast32_t;
typedef uint32_t uint_fast32_t;

typedef          long  intptr_t;
typedef unsigned long uintptr_t;
typedef          long  intmax_t;
typedef unsigned long uintmax_t;

#define INT16_MAX   32767
#define INT16_MIN   (-INT16_MAX-1)
#define UINT16_MAX  65535u
#define INT32_MAX   2147483647L
#define INT32_MIN   (-INT32_MAX-1)
#define UINT32_MAX  4294967295uL

#define INT_LEAST16_MAX  INT16_MAX
#define INT_LEAST16_MIN  INT16_MIN
#define UINT_LEAST16_MAX UINT16_MAX
#define INT_LEAST32_MAX  INT32_MAX
#define INT_LEAST32_MIN  INT32_MIN
#define UINT_LEAST32_MAX UINT32_MAX

#define INTPTR_MAX   INT32_MAX
#define INTPTR_MIN   INT32_MIN
#define UINTPTR_MAX  UINT32_MAX
#define INTMAX_MAX   INT32_MAX
#define INTMAX_MIN   INT32_MIN
#define UINTMAX_MAX  UINT32_MAX
#define SIZE_MAX     UINT16_MAX

#define INT16_C(x)   (x)
#define UINT16_C(x)  (x ## u)
#define INT32_C(x)   (x ## L)
#define UINT32_C(x)  (x ## uL)
#define INTMAX_C(x)  (x ## L)
#define UINTMAX_C(x) (x ## uL)

#endif
