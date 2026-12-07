/*****************************************************************************
    FLAC_enc.h - bobris: FLAC encoder for recording (OPEN_SOURCE_ROADMAP.md
    step 6A). Written from the public format (RFC 9639).
    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
 *****************************************************************************/
#ifndef FLAC_ENC_H
#define FLAC_ENC_H
#ifdef FLACENC_HOST
#include <stdint.h>
typedef int16_t fe_s16; typedef uint16_t fe_u16; typedef int32_t fe_s32; typedef uint32_t fe_u32;
#else
typedef int fe_s16; typedef unsigned int fe_u16; typedef long fe_s32; typedef unsigned long fe_u32;
#endif
#define FE_BLOCK	1024	/* 4 outputs of the sample-rate converter */
#define FE_HDRWORDS	21		/* "fLaC" + STREAMINFO, 42 bytes */
/* most words a frame can take: verbatim stereo (side 17 bits) + headers */
#define FE_MAXWORDS	2200
/* words: two bytes each, the first in the high half */
typedef struct {		/* (FLAC_loops.asm knows the order) */
	fe_u16	cur;			/* bits of the current word, at the bottom */
	fe_s16	room;			/* bits still free in it, 1..16 */
	fe_u16 *out;
} fe_bits;
typedef struct {
	fe_u32	frame;			/* number of the next frame */
	fe_bits	b;
	fe_s32	w[FE_BLOCK];	/* a channel being coded */
	fe_u16	t16[256], t8[256];	/* CRC tables */
} FLACenc;
/* the loops: FLAC_loops.asm, or C with FE_C_LOOPS */
void	fe_sums(const fe_s32 *w, fe_s16 n, fe_s32 *st);
void	fe_stereo(const fe_s16 *l, const fe_s16 *r, fe_s16 n, fe_s32 *sum);
void	fe_diff(fe_s32 *last, fe_s16 n);
void	fe_part(const fe_s32 *w, fe_s16 n, fe_s32 *res);
void	fe_rice(fe_bits *b, const fe_s32 *w, fe_s16 n, fe_s16 k);
fe_u16	fe_crc(const fe_u16 *p, fe_u16 n, const fe_u16 *t);
void	fe_shift(fe_u16 *p, fe_u16 n, fe_u16 carry);
void	fe_init(FLACenc *e);
void	fe_header(fe_u16 *out, fe_u32 rate, fe_s16 ch);
/* One frame of FE_BLOCK samples; r == 0 for mono. Returns the bytes written;
   an odd last byte is in the high half of the last word. */
fe_u16	fe_frame(FLACenc *e, const fe_s16 *l, const fe_s16 *r, fe_u16 *out);
/* The last frame: silence, exactly `bytes` long (FE_TAILMIN to 1100), so the
   stream ends on a block boundary with no zeros after it. Each channel but
   the last is a constant subframe (3 bytes), the last a verbatim one with 8
   wasted bits (2 + n bytes). Returns its samples, n. */
#define FE_TAILMIN	24
fe_u16	fe_tail(FLACenc *e, fe_s16 ch, fe_u16 bytes, fe_u16 *out);
#endif
