/* bobris 2026: C library header for the Neuros firmware (C54x: 16-bit
   char and int, 32-bit long). Written from the C standard; declares what
   the firmware and source/RTS use. Same licence as the rest of the firmware. */
#ifndef _STDIO
#define _STDIO

/* Types only, plus the few calls test code may name: the firmware has no
   stdio (FAT_fopen and friends are its file layer). */
#include <stddef.h>

typedef struct _FILE FILE;	/* only used through pointers */

typedef long fpos_t;

#define EOF      (-1)
#define BUFSIZ   256
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

int fprintf(FILE *fp, const char *fmt, ...);
int printf(const char *fmt, ...);
int sprintf(char *s, const char *fmt, ...);
int puts(const char *s);
int putchar(int c);

#endif
