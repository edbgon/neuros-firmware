/*****************************************************************************
    WMA_dec.h - bobris: our WMA (version 1 and 2) decoder for the Neuros,
    with its own ASF reader (replaces the closed wma_tni lib).

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.

    Fixed point, 16-bit int. The input is the player's word-packed stream
    (two bytes per word, the first in the high half), read from the start
    of the file. One call gives one frame (frame_len samples per channel,
    interleaved stereo; mono is copied to both).

    Numbers: spectral values and the transform are 32-bit, Q9 of the 16-bit
    output (as our Vorbis decoder); the scale factors are kept as a 15-bit
    mantissa and a power of two (wm_pf), so no floating point is used.
 *****************************************************************************/
#ifndef WMA_DEC_H
#define WMA_DEC_H

#ifdef WMA_HOST
#include <stdint.h>
typedef int16_t  wm_s16;
typedef uint16_t wm_u16;
typedef int32_t  wm_s32;
typedef uint32_t wm_u32;
#else
typedef short          wm_s16;
typedef unsigned short wm_u16;
typedef long           wm_s32;
typedef unsigned long  wm_u32;
#endif

#define WMA_OK		0	/* a frame decoded into out */
#define WMA_NODATA	2	/* more input needed */
#define WMA_END		3	/* the end of the audio data */
#define WMA_BADFILE	(-1)	/* not a WMA file this decoder plays */

#define WMA_FRAME_MAX	2048		/* samples per channel */
/* the carry (a frame begun in the last units), then the object (one or
   more units); sized to what the player has room for */
#define WMA_BUF_W		7552
#define WMA_CARRY_MIN	1024		/* words: the carry gets at least this */
#define WMA_OBJ_W		(WMA_BUF_W - 4 - WMA_CARRY_MIN)	/* words: the largest unit */

/* a positive number m * 2^(e - 15), m in 0x4000..0x7fff (or 0) */
typedef struct { wm_u16 m; wm_s16 e; } wm_pf;

typedef struct {
	/* stream (also for the firmware's status) */
	wm_s32	rate;			/* Hz */
	wm_s32	bitrate;		/* bits per second (from bytes/s) */
	wm_s16	nch;
	wm_s16	version;		/* 1 or 2 */
	wm_u16	block_align;	/* bytes per audio object */
	wm_u16	flags2;
	wm_u32	packet_size;	/* bytes */
	wm_u32	packets;		/* in the data object (0: unknown) */
	wm_u32	data_start;		/* file byte of the first packet */
	wm_u32	duration_ms;	/* play duration (0: unknown) */
	wm_s16	stream;			/* the audio stream's number */

	/* ASF reading */
	wm_s16	st, ret;		/* state, the state after a skip */
	wm_u32	pos;			/* file byte of the next input byte */
	wm_u32	skip;			/* bytes still to skip */
	wm_u32	objend;			/* header object: file byte after it */
	wm_u32	pkt_start;		/* file byte of the packet being read */
	wm_u32	pkt_no;			/* packets read */
	wm_s16	pl_left;		/* payloads left in the packet */
	wm_s16	pl_lentype;		/* their length type */
	wm_u16	prop;			/* property flags of the packet */
	wm_u32	pad;			/* padding at the packet's end */
	wm_u32	copy_left;		/* payload bytes still to copy */
	wm_u32	copy_at;		/* where in the object they go (bytes) */
	wm_s16	copy_mine;		/* the payload is audio */
	wm_s16	subpl;			/* compressed payload: in sub-payloads */
	wm_u32	obj_size;		/* the audio object being put together */
	wm_u32	obj_have;		/* its bytes so far */
	wm_s16	obj_no;			/* its number */
	wm_u16	objw;			/* the word in buf where objects go (after the carry) */
	wm_u32	unit_at, unit_end;	/* the object's block_align units: next, end (bytes) */
	wm_u16	unit_len;		/* the unit being decoded (bytes) */

	/* codec setup */
	wm_s16	frame_len_bits, frame_len, nb_block_sizes;
	wm_s16	use_exp_vlc, use_bit_reservoir, use_var_block, use_noise;
	wm_s16	byte_offset_bits, coefs_start;
	wm_s16	coefs_end[5], high_band_start[5];
	wm_s16	exponent_sizes[5], exponent_high_sizes[5];
	wm_u16	exponent_bands[5][25], exponent_high_bands[5][25];
	wm_u16	coef_tree[2];		/* where the two coefficient trees start */
	wm_s16	noise_k;			/* noise: Q15 of sqrt(3) * noise_mult * 2 */
	wm_s32	noise_lg;			/* -log2(noise_mult), Q16 */

	/* frame state */
	wm_s16	prev_bits, block_bits, next_bits, reset_block_lengths;
	wm_s16	block_pos;
	wm_s16	ms_stereo;
	wm_s16	channel_coded[2], exponents_bsize[2], exponents_init[2];
	wm_s16	exp_max[2];			/* VLC: the largest exponent (code + 60) */
	wm_s16	high_band_coded[2][25], high_band_values[2][25];
	wm_u32	noise_seed;
	wm_u16	noise_index;

	/* superframe: frames left in the object, the bit reader */
	wm_s16	frames_left;
	wm_s16	have_obj;			/* an object waits for its frames */
	wm_u32	bp, bend;			/* bit position, end (in buf) */
	wm_u32	carry_s, carry_e;	/* bits of a frame begun in the last object */
	wm_u32	next_bp;			/* where the object's own frames start */
	wm_u32	org;				/* a byte boundary for the reader (version 1) */
	wm_s16	carried;			/* the frame being decoded is the carried one */
	wm_u16	saved[2];			/* the carry's bits under the next object's header */
	wm_s16	err;
	wm_s16	resync;				/* after a seek: no frame start known yet */
	wm_s16	quiet;				/* after a seek: the first frame silent */

	/* a block's scratch (here, not on the subcoder's small stack) */
	wm_s16	segend[28], segshift[28];	/* coded stretches of the spectrum */
	wm_pf	pw[25];						/* noise bands' power */

	/* data */
	wm_s32	coefs[2][WMA_FRAME_MAX];
	wm_u16	exps[2][WMA_FRAME_MAX];	/* VLC: exponent + 60; LSP: Q15 of max */
	wm_s16	fout[2 * 2 * WMA_FRAME_MAX];	/* two frames, interleaved by channel */
	wm_u16	buf[WMA_BUF_W];			/* carry, then the audio object */
} WMAdec;

void	wma_reset(WMAdec *d);
/* After a seek: the input starts again at file byte pos, which must be
   the start of a packet. */
void	wma_seek(WMAdec *d, wm_u32 pos);
/* Read from byte 'bytepos' of the word-packed input w (avail bytes):
   one frame into out (2 * frame_len words). *used: bytes taken. */
wm_s16	wma_decode(WMAdec *d, const wm_u16 *w, wm_u32 bytepos, wm_u32 avail,
				   wm_s16 *out, wm_u32 *used);

/* tables (WMA_tables.c; the far ones: WMA_tables.h) */
extern const wm_u16 WMA_windows[], WMA_windowAt[5], WMA_exp2tab[65], WMA_log2tab[65];
#ifdef WMA_HOST
extern const wm_u16 WMA_farTab[];
#else
wm_u16 WMA_far(wm_u16 i);		/* WMA_dsp.asm: word i of the far tables */
#endif

#endif
