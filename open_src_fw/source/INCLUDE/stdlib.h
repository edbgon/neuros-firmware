/* bobris 2026: C library header for the Neuros firmware (C54x: 16-bit
   char and int, 32-bit long). Written from the C standard; declares what
   the firmware and source/RTS use. Same licence as the rest of the firmware. */
#ifndef _STDLIB
#define _STDLIB

#include <stddef.h>

typedef struct { int quot, rem; } div_t;
typedef struct { long quot, rem; } ldiv_t;

#define EXIT_FAILURE 1
#define EXIT_SUCCESS 0
#define RAND_MAX     32767
#define MB_CUR_MAX   1

int    abs(int x);
long   labs(long x);
div_t  div(int num, int den);
ldiv_t ldiv(long num, long den);

int    atoi(const char *s);
long   atol(const char *s);
long   strtol(const char *s, char **end, int base);
unsigned long strtoul(const char *s, char **end, int base);

int    rand(void);
void   srand(unsigned int seed);

void  *malloc(size_t size);
void  *calloc(size_t num, size_t size);
void  *realloc(void *p, size_t size);
void   free(void *p);

void   abort(void);
void   exit(int status);
int    atexit(void (*fn)(void));
char  *getenv(const char *name);

void   qsort(void *base, size_t n, size_t size,
             int (*cmp)(const void *, const void *));
void  *bsearch(const void *key, const void *base, size_t n, size_t size,
               int (*cmp)(const void *, const void *));

#endif
