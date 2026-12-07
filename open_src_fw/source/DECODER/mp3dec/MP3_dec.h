/*****************************************************************************
    MP3_dec.h - bobris: our MPEG-1/2/2.5 Layer III decoder for the Neuros
    (replaces TI's closed mp3_far.lib).

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.

    Fixed point, 16-bit int: data 32-bit (Q26 of the reference float scale
    of minimp3, which this follows: lieff/minimp3, CC0), coefficients
    16-bit, every product an exact 32x16 (M3_MULU / M3_MULS) that maps
    onto the DSP's multiplier. One call decodes one granule (576 samples
    per channel) into planar output (left 0..575, right 576..1151; mono is
    copied to both). The input is the player's word-packed stream (two
    bytes per word, the first in the high half).
 *****************************************************************************/
#ifndef MP3_DEC_H
#define MP3_DEC_H

#ifdef MP3_HOST
#include <stdint.h>
typedef int16_t  m3_s16;
typedef uint16_t m3_u16;
typedef int32_t  m3_s32;
typedef uint32_t m3_u32;
#else
typedef short          m3_s16;
typedef unsigned short m3_u16;
typedef long           m3_s32;
typedef unsigned long  m3_u32;
#endif

#define M3_OK		0	/* a granule decoded into out */
#define M3_SKIP		1	/* a frame used without output (no reservoir yet) */
#define M3_NODATA	2	/* not enough input for a whole frame */
#define M3_NOSYNC	(-1)	/* no frame in the input */

#define M3_MDW		((512 + 1441 + 1) / 2 + 6)	/* words: reservoir + one frame + zeros after */

typedef struct {
	m3_u16	part_23_length, big_values, scalefac_compress;
	m3_s16	global_gain, block_type, mixed_block_flag, n_long_sfb, n_short_sfb;
	m3_s16	table_select[3], region_count[3], subblock_gain[3];
	m3_s16	preflag, scalefac_scale, count1_table, scfsi;
	const m3_u16 *sfbtab;
} m3_gr;

typedef struct {
	/* stream info (also for the firmware's status) */
	m3_s32	rate;			/* Hz */
	m3_s32	bitrate;		/* bits per second */
	m3_s16	nch;			/* channels of the frame */
	m3_u16	frame_bytes;	/* the last frame's length */

	/* the frame being decoded */
	m3_u16	hdr[4];			/* header bytes; hdr[0] == 0 before the first */
	m3_s16	ngr, gr;		/* granules in the frame, the next one */
	m3_s16	have;			/* main data of the frame available */
	m3_u32	bitpos;			/* in md, for the next granule */
	m3_u16	md_end;			/* byte in md after the data */
	m3_gr	gi[4];			/* [granule * nch + ch] */

	/* the bit reservoir and the frame's main data, packed (two bytes per
	   word, the first in the high half) */
	m3_u16	reserv;			/* reservoir bytes before md_end */
	m3_u16	md[M3_MDW];

	/* granule work and filter state */
	m3_s32	grbuf[2][576];
	m3_s32	overlap[2][9 * 32];
	m3_s32	syn[(15 + 18) * 64];	/* synthesis state (15 * 64) and work */
	m3_s16	scf[40];		/* per band: dequantising exponent (quarter steps) */
	m3_u16	ist_pos[2][39];
} M3dec;

/* the Huffman loops' state (MP3_huff.asm uses the offsets in words) */
typedef struct {
	const m3_u16 *	p;			/* 0: bit position: word, */
	m3_u16			r;			/* 1: offset 0..15 */
	m3_s32 *		dst;		/* 2 */
	const m3_s16 *	cb;			/* 3: codebook */
	m3_s16			linbits;	/* 4 */
	m3_s16			pairs;		/* 5 */
	m3_s32 *		vt;			/* 6: values of 0..15 in this band */
	const m3_u16 *	tab1;		/* 7: count1 codebook */
	const m3_u16 *	limp;		/* 8: limit: word, */
	m3_u16			limr;		/* 9: offset */
	m3_s32			one;		/* 10: value of 1 (count1) */
	m3_s16			np;			/* 12: pairs left in the band (count1) */
	m3_u16			mu;			/* 13: gain mantissa */
	m3_s16			a26;		/* 14: gain shift */
	const m3_u16 *	sfb;		/* 15 */
	const m3_s16 *	scf;		/* 16 */
} m3_hstate;

void	m3_reset(M3dec *d);
/* Decode from byte 'bytepos' of the word-packed input w (avail bytes from
   there): one granule into out (1152 words, planar). *used: input bytes
   taken (a whole frame at its first granule, else 0). */
m3_s16	m3_decode(M3dec *d, const m3_u16 *w, m3_u32 bytepos, m3_u32 avail,
				  m3_s16 *out, m3_u32 *used);

/* exact (x * c) >> 16, c unsigned 16-bit (Q16 coefficient) / signed */
#ifdef MP3_HOST
#define M3_LSMPY(a, b)	(((m3_s32)(a) * (b)) * 2)
#else
#define M3_LSMPY(a, b)	_lsmpy((a), (b))
#endif
static
#ifndef MP3_HOST
inline
#endif
m3_s32 M3_MULU(m3_s32 x, m3_u16 c)
{
	m3_s16	hi = (m3_s16)(x >> 16);
	m3_u16	lo = (m3_u16)x;
	return M3_LSMPY(hi, (m3_s16)(c >> 1)) + (hi & -(m3_s16)(c & 1))
	     + (m3_s32)(((m3_u32)lo * (m3_u32)c) >> 16);
}
static
#ifndef MP3_HOST
inline
#endif
m3_s32 M3_MULS(m3_s32 x, m3_s16 c)
{
	m3_s16	hi = (m3_s16)(x >> 16);
	m3_u16	lo = (m3_u16)x;
	/* lo * c with lo unsigned: (lo >> 1) * c * 2 + (lo & 1) * c */
	m3_s32	lc = M3_LSMPY((m3_s16)(lo >> 1), c) + (c & -(m3_s16)(lo & 1));
	return (m3_s32)hi * c + (lc >> 16);
}

/* exact (x * c) >> 15, 0 <= c < 32768 (Q15 coefficient; the transforms) */
static
#ifndef MP3_HOST
inline
#endif
m3_s32 M3_MULW(m3_s32 x, m3_s16 c)
{
	m3_s16	hi = (m3_s16)(x >> 16);
	m3_u16	lo = (m3_u16)x;
	return M3_LSMPY(hi, c) + (m3_s32)(((m3_u32)lo * (m3_u32)(m3_u16)c) >> 15);
}

#endif
