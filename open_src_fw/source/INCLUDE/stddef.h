/* bobris 2026: C library header for the Neuros firmware (C54x: 16-bit
   char and int, 32-bit long). Written from the C standard; declares what
   the firmware and source/RTS use. Same licence as the rest of the firmware. */
#ifndef _STDDEF
#define _STDDEF

#ifndef NULL
#define NULL 0
#endif

#ifndef _SIZE_T
#define _SIZE_T
typedef unsigned int size_t;
#endif

typedef int ptrdiff_t;

#ifndef _WCHAR_T
#define _WCHAR_T
typedef unsigned int wchar_t;
#endif

#ifdef __TI_COMPILER_VERSION__
/* cl500 only takes an address as a constant through its __intaddr__ */
#define offsetof(type, member) ((size_t)__intaddr__(&(((type *)0)->member)))
#else
#define offsetof(type, member) ((size_t)&(((type *)0)->member))
#endif

#endif
