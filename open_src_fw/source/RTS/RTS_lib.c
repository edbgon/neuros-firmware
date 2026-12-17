/*****************************************************************************
    RTS_lib.c - bobris: the C library functions the firmware uses, replacing
    the members of TI's rts500EXT.lib (see RTS_helpers.asm for the compiler's
    arithmetic helpers).

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.

    On the C54x a char is 16 bits, so these move and compare words.
    memcpy, memmove and memset run often (decoder buffers, DSP/BIOS
    mailboxes) and stay in on-chip program memory (.text); the rest run
    rarely and live in external SRAM3.
 *****************************************************************************/
typedef unsigned int size_t;

/*-- memory -----------------------------------------------------------------*/
void * memcpy(void * dst, const void * src, size_t n)
{
	char * d = (char *)dst;
	const char * s = (const char *)src;
	while(n--) *d++ = *s++;
	return dst;
}

void * memmove(void * dst, const void * src, size_t n)
{
	char * d = (char *)dst;
	const char * s = (const char *)src;
	if(d <= s || d >= s + n)
	{
		while(n--) *d++ = *s++;
	}
	else
	{
		d += n;
		s += n;
		while(n--) *--d = *--s;
	}
	return dst;
}

void * memset(void * dst, int c, size_t n)
{
	char * d = (char *)dst;
	while(n--) *d++ = (char)c;
	return dst;
}

#pragma CODE_SECTION(memcmp, ".sram3_resident")
int memcmp(const void * a, const void * b, size_t n)
{
	const unsigned char * p = (const unsigned char *)a;
	const unsigned char * q = (const unsigned char *)b;
	for(; n; n--, p++, q++)
		if(*p != *q) return *p < *q ? -1 : 1;
	return 0;
}

/*-- strings ----------------------------------------------------------------*/
#pragma CODE_SECTION(strlen, ".sram3_resident")
size_t strlen(const char * s)
{
	const char * p = s;
	while(*p) p++;
	return (size_t)(p - s);
}

#pragma CODE_SECTION(strcpy, ".sram3_resident")
char * strcpy(char * dst, const char * src)
{
	char * d = dst;
	while((*d++ = *src++) != 0) ;
	return dst;
}

#pragma CODE_SECTION(strcat, ".sram3_resident")
char * strcat(char * dst, const char * src)
{
	char * d = dst;
	while(*d) d++;
	while((*d++ = *src++) != 0) ;
	return dst;
}

#pragma CODE_SECTION(strcmp, ".sram3_resident")
int strcmp(const char * a, const char * b)
{
	for(;; a++, b++)
	{
		unsigned char x = (unsigned char)*a, y = (unsigned char)*b;
		if(x != y) return x < y ? -1 : 1;
		if(x == 0) return 0;
	}
}

#pragma CODE_SECTION(strncmp, ".sram3_resident")
int strncmp(const char * a, const char * b, size_t n)
{
	for(; n; n--, a++, b++)
	{
		unsigned char x = (unsigned char)*a, y = (unsigned char)*b;
		if(x != y) return x < y ? -1 : 1;
		if(x == 0) break;
	}
	return 0;
}

#pragma CODE_SECTION(toupper, ".sram3_resident")
/* bobris: also the Latin-1 letters (0xE0..0xFE except 0xF7), for the
   accented titles neuros-db writes; 0xDF and 0xFF have no capital here. */
int toupper(int c)
{
	if(c >= 'a' && c <= 'z') return c - ('a' - 'A');
	if(c >= 0xE0 && c <= 0xFE && c != 0xF7) return c - 0x20;
	return c;
}

/*-- random numbers (RAND_MAX 32767) ----------------------------------------*/
static unsigned long randNext = 1;

#pragma CODE_SECTION(rand, ".sram3_resident")
int rand(void)
{
	randNext = randNext * 1103515245UL + 12345UL;
	return (int)((randNext >> 16) & 0x7FFF);
}

#pragma CODE_SECTION(srand, ".sram3_resident")
void srand(unsigned int seed)
{
	randNext = seed;
}

/*-- lock hooks -------------------------------------------------------------*/
/* DSP/BIOS registers its task lock here at start-up, for library functions
** that keep state between calls. None of these needs one (rand's state is
** only used to shuffle), so they are kept and never called. */
void _nop(void) { }
void (*_lock)(void) = _nop;
void (*_unlock)(void) = _nop;

#pragma CODE_SECTION(_register_lock, ".sram3_resident")
void _register_lock(void (*f)(void)) { _lock = f; }

#pragma CODE_SECTION(_register_unlock, ".sram3_resident")
void _register_unlock(void (*f)(void)) { _unlock = f; }
