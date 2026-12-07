/*****************************************************************************
    OGGV_misc.c - bobris: the Ogg decoder's memory (replaces OGGV_misc.obj
    of Neuros's closed ogg.lib).

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.

    One fixed heap (OGG_HEAP_SIZE words in the Ogg data area) holds two
    stacks: stack 0 grows up from the bottom (the framing, OGGV_stream.c,
    and the glue's seek milestones; freed by _ogg_ripcord(0) at reset),
    stack 1 grows down from the top (the decoder: setup, codebooks, work
    buffers; freed by vorbis_shutdown). Gapless playback restarts the
    decoder while the framing runs on, so the two are kept apart.
    _ogg_free gives a block back when it is the last one taken from its
    stack (temporary tables while unpacking headers); other blocks wait for
    the ripcord. Sizes are in sizeof units (words on the DSP); every block
    is a whole number of longs, so long fields stay at even addresses.
    A full heap gives NULL.
 *****************************************************************************/
#include "OGGV_os_types.h"
#include "OGGV_misc.h"

#ifdef OGGV_HOST
#define HEAP_UNITS	(OGG_HEAP_SIZE * 8L)		/* host structs are larger */
typedef unsigned long long cell;				/* host pointers want 8 bytes */
#else
typedef ogg_uint32_t cell;
#define HEAP_UNITS	OGG_HEAP_SIZE
#pragma DATA_SECTION(ogg_heap, ".ogg_heap")
#endif

typedef struct {			/* in front of every block */
	cell units;				/* the whole block in cells, header included */
	cell stack;
} blockhead;

#define HEAD_UNITS	((ogg_uint32_t)sizeof(blockhead))
#define LONGS(n)	(((n) + sizeof(cell) - 1) / sizeof(cell))
#define CELLS		(HEAP_UNITS / sizeof(cell))

static cell			ogg_heap[CELLS];
static ogg_uint32_t	low = 0;					/* stack 0: next free long */
static ogg_uint32_t	high = CELLS;	/* stack 1: first used long */
ogg_uint32_t		ogg_heap_peak;				/* most longs in use (tests) */

#ifdef OGGV_HOST	/* on the player: OGGV_misca.asm */
void *_ogg_bzero(void *s, ogg_uint32_t n)
{
	ogg_uint16_t *p = (ogg_uint16_t *)s;
	n /= sizeof(ogg_uint16_t);
	while(n--) *p++ = 0;
	return s;
}
#endif

void *_ogg_alloc(int stack, ogg_uint32_t n)
{
	ogg_uint32_t	longs = LONGS(n + HEAD_UNITS);
	blockhead *		h;

	if(high - low < longs) return 0;
	if(stack == 0) { h = (blockhead *)&ogg_heap[low]; low += longs; }
	else           { high -= longs; h = (blockhead *)&ogg_heap[high]; }
	h->units = longs;
	h->stack = (ogg_uint32_t)stack;
	if(low + (CELLS - high) > ogg_heap_peak)
		ogg_heap_peak = low + (CELLS - high);
	return h + 1;
}

void *_ogg_calloc(int stack, ogg_uint32_t n)
{
	void *p = _ogg_alloc(stack, n);
	if(p) _ogg_bzero(p, n);
	return p;
}

void _ogg_free(void *ptr)
{
	blockhead *		h;
	ogg_uint32_t	at;

	if(!ptr) return;
	h = (blockhead *)ptr - 1;
	at = (ogg_uint32_t)((cell *)h - ogg_heap);
	if(h->stack == 0) { if(at + h->units == low) low = at; }
	else              { if(at == high) high += h->units; }
}

void _ogg_ripcord(int stack)
{
	if(stack == 0) low = 0;
	else           high = CELLS;
}

/* n bytes from byte sp of src to byte dp of d (two bytes per word, the
   first in the high half), for the framing (OGGV_stream.c) */
void ogg_copybytes(ogg_uint16_t *d, ogg_uint16_t dp, const ogg_uint16_t *src,
                   ogg_uint16_t sp, ogg_uint16_t n)
{
	ogg_uint16_t	*q;
	const ogg_uint16_t *p;
	if(!n) return;
	if(!((dp ^ sp) & 1))
	{	/* the same half: whole words in the middle */
		if(sp & 1)
		{
			d[dp >> 1] = (d[dp >> 1] & 0xff00) | (src[sp >> 1] & 0x00ff);
			sp++; dp++; n--;
		}
		q = d + (dp >> 1);
		p = src + (sp >> 1);
		dp += n & 0xfffe;
		sp += n & 0xfffe;
		for(; n >= 2; n -= 2) *q++ = *p++;
		if(n) d[dp >> 1] = (d[dp >> 1] & 0x00ff) | (src[sp >> 1] & 0xff00);
		return;
	}
	while(n--)
	{
		ogg_uint16_t b = (sp & 1) ? (src[sp >> 1] & 0xff) : (src[sp >> 1] >> 8);
		if(dp & 1) d[dp >> 1] = (d[dp >> 1] & 0xff00) | b;
		else       d[dp >> 1] = (d[dp >> 1] & 0x00ff) | (b << 8);
		sp++; dp++;
	}
}
