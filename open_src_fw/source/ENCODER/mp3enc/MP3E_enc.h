/*****************************************************************************
    MP3E_enc.h - bobris: our MP3 encoder (MPEG-1 Layer III, 44.1 kHz,
    stereo or joint stereo, 64 to 160 kbit/s, constant bitrate).

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.

    Polyphase analysis filter and 18-point MDCT (long blocks only), alias
    reduction, one global gain per granule for both channels found by a
    binary search, no scalefactors (no psychoacoustic model), Huffman
    tables picked by size, a low pass by bitrate, M/S stereo when the
    channels are alike. No bit reservoir: each frame holds its own data.

    me_init() once, then me_granule() for each 576 samples of each channel;
    every second call puts out a frame.
 *****************************************************************************/
#ifndef MP3E_ENC_H
#define MP3E_ENC_H

#ifdef MP3E_HOST
#include <stdint.h>
typedef int16_t  me_s16;
typedef uint16_t me_u16;
typedef int32_t  me_s32;
typedef uint32_t me_u32;
#else
typedef short          me_s16;
typedef unsigned short me_u16;
typedef long           me_s32;
typedef unsigned long  me_u32;
#endif

#define ME_GRAN		576
#define ME_MAXFRAME	262			/* words of the largest frame (160 kbit/s, padded) */
#define ME_MDWORDS	250			/* main data of a frame, words */

typedef struct {
	me_u16	part23, bigv, gain, tsel[3], r0, r1, c1sel;
} me_gch;

typedef struct {
	/* the analysis filter: per channel the last 512 samples, then the granule's 576 */
	me_s16	hist[2][512 + ME_GRAN];
	/* subband samples, [ch][sb][36]: the granule before, then this one */
	me_s16	z[2][32][36];
	me_s32	xr[2][ME_GRAN];			/* MDCT lines */
	me_s32	xr34[2][ME_GRAN];		/* |xr|^(3/4) */
	me_s32	x34max[2];
	me_s16	ix[2][ME_GRAN];			/* quantized, magnitudes */
	me_s16	y[64], a[32], s[32];	/* filter scratch */

	/* the frame being made */
	me_gch	si[2][2];				/* side info [gr][ch] */
	me_u16	md[ME_MDWORDS + 2];		/* main data, bits */
	me_u16	mdn;					/* bits in md */
	me_u16	gr;						/* 0 or 1: the granule */
	me_u16	ms;						/* M/S stereo in this frame */
	me_s16	lastg;					/* the last granule's global gain */

	/* the stream */
	me_u16	kbps, brindex, lines;	/* bitrate, its index, low pass (lines) */
	me_u16	fbytes;					/* frame bytes without padding */
	me_u16	pad;					/* this frame is padded */
	me_s32	padrem, padstep;		/* padding: remainder, step (of 44100) */
	me_u16	obit;					/* bits waiting in ocur */
	me_u16	ocur;
} MP3enc;

void	me_init(MP3enc *e, me_u16 kbps);
/* pcm: 576 samples of the left channel then 576 of the right. Puts out the
   finished words at out (at most ME_MAXFRAME), returns how many. */
me_u16	me_granule(MP3enc *e, const me_s16 *pcm, me_u16 *out);

/* the quantizer of a global gain: ix = sat16(((xr34 * step) >> 16) + rc) >> sh) */
typedef struct { me_s32 rc; me_u16 step; me_s16 sh; } me_q;

/* the loops (MP3E_dsp.asm on the player) */
void	me_window(const me_s16 *x, me_s16 *y);			/* x: the newest sample */
void	me_matrix(const me_s16 *y, me_s16 *a, me_s16 *s);	/* a: scratch of 32 */
void	me_mdct(const me_s16 *z, me_s32 *xr);
void	me_alias(me_s32 *xr);
void	me_pow34(const me_s32 *xr, me_s32 *xr34, me_u16 n);
void	me_quant(const me_s32 *xr34, me_s16 *ix, me_u16 n, const me_q *q);
me_u16	me_pairbits(const me_s16 *ix, me_u16 npairs, const me_u16 *len, me_u16 xlen, me_u16 lb);

#endif
