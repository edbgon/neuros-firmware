/*****************************************************************************
    FLAC_enc.c - bobris: FLAC encoder for recording, see FLAC_enc.h.
    Fixed predictors (order 0..4), 8 Rice partitions, left/right or
    left/side or mid/side.
    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
 *****************************************************************************/
#include "FLAC_enc.h"

#define PARTS	8
#define PLEN	(FE_BLOCK / PARTS)

/* v: nothing above the low `bits` (1..16) bits */
#ifndef FLACENC_HOST
#pragma CODE_SECTION(put, ".wavr_code")
#endif
static void put(FLACenc *e, fe_u16 v, fe_s16 bits)
{
	fe_s16 left = e->b.room - bits;
	if(left > 0) { e->b.cur = (fe_u16)(e->b.cur << bits) | v; e->b.room = left; return; }
	/* (bits that belong to the word written are shifted out of cur later) */
	*e->b.out++ = (e->b.room == 16 ? 0 : (fe_u16)(e->b.cur << e->b.room)) | (v >> -left);
	e->b.cur = v;
	e->b.room = left + 16;
}

#ifndef FLACENC_HOST
#pragma CODE_SECTION(puts17, ".wavr_code")
#endif
static void puts17(FLACenc *e, fe_s32 v, fe_s16 bps)
{
	if(bps > 16) put(e, (fe_u16)(v >> 16) & 1, 1);
	put(e, (fe_u16)v, 16);
}

#ifndef FLACENC_HOST
#pragma CODE_SECTION(fe_init, ".wavr_code")
#endif
void fe_init(FLACenc *e)
{
	fe_s16 i, b;
	e->frame = 0;
	for(i = 0; i < 256; i++)
	{
		fe_u16 c = i << 8, d = i;
		for(b = 0; b < 8; b++)
		{
			c = (c & 0x8000) ? (fe_u16)(c << 1) ^ 0x8005 : (fe_u16)(c << 1);
			d = (d & 0x80) ? ((d << 1) & 0xff) ^ 7 : (fe_u16)(d << 1);
		}
		e->t16[i] = c;
		e->t8[i] = d;
	}
}

/* the bytes in the buffer so far (word or half word ends only) */
#ifndef FLACENC_HOST
#pragma CODE_SECTION(bytesof, ".wavr_code")
#endif
static fe_u16 bytesof(FLACenc *e, const fe_u16 *out)
{
	fe_u16 n = (fe_u16)(e->b.out - out) * 2;
	if(e->b.room != 16) { *e->b.out = (fe_u16)(e->b.cur << e->b.room); n += (16 - e->b.room) >> 3; }
	return n;
}

#ifndef FLACENC_HOST
#pragma CODE_SECTION(crc16, ".wavr_code")
#endif
static fe_u16 crc16(const FLACenc *e, const fe_u16 *p, fe_u16 bytes)
{
	const fe_u16 *t = e->t16;
	fe_u16 c = (bytes >> 1) ? fe_crc(p, bytes >> 1, t) : 0;
	p += bytes >> 1;
	if(bytes & 1) c = (fe_u16)(c << 8) ^ t[(c >> 8) ^ (*p >> 8)];
	return c;
}

#define absv(v)	((v) < 0 ? (fe_u32)-(v) : (fe_u32)(v))

/* one channel, samples in e->w */
#ifndef FLACENC_HOST
#pragma CODE_SECTION(subframe, ".wavr_code")
#endif
static void subframe(FLACenc *e, fe_s16 bps)
{
	fe_s32	*w = e->w, st[9], res[2];
	fe_u32	bits;
	fe_s16	i, j, p, order = 0, k[PARTS], small[PARTS], first, kk;
	fe_u16	mask;

	for(i = 1; i < FE_BLOCK && w[i] == w[0]; i++) ;
	if(i == FE_BLOCK) { put(e, 0, 8); puts17(e, w[0], bps); return; }

	for(i = 0; i < 9; i++) st[i] = 0;
	fe_sums(w, 4, st);
	for(i = 0; i < 9; i += 2) st[i] = 0;
	fe_sums(w + 4, FE_BLOCK - 4, st);
	for(i = 1; i < 5; i++) if(st[2 * i] < st[2 * order]) order = i;

	/* differences in place, from the end */
	for(j = 0; j < order; j++) fe_diff(&w[FE_BLOCK - 1], FE_BLOCK - 1 - j);
	/* (the first `order` words are differences too; the warm-up is rebuilt below) */

	bits = 0;
	for(p = 0; p < PARTS; p++)
	{
		fe_u32 s, t;
		fe_s16 a = p ? p * PLEN : order, b = (p + 1) * PLEN, kk = 0;
		fe_part(&w[a], b - a, res);
		s = (fe_u32)res[0];
		t = b - a;
		while(kk < 14 && t < s) { kk++; t <<= 1; }
		k[p] = kk;
		small[p] = res[1] < 0x4000;
		bits += ((s << 1) >> kk) + (fe_u32)(b - a) * (kk + 1);	/* at most */
	}
	if(bits + 4 * PARTS + 6 + order * bps >= (fe_u32)bps * FE_BLOCK)
	{
		for(j = order; j > 0; j--) for(i = j; i < FE_BLOCK; i++) w[i] += w[i - 1];
		put(e, 2, 8);
		for(i = 0; i < FE_BLOCK; i++) puts17(e, w[i], bps);
		return;
	}
	put(e, (fe_u16)(8 + order) << 1, 8);
	/* warm-up: undo the differences on the first words only */
	for(j = order; j > 0; j--) for(i = j; i < order; i++) w[i] += w[i - 1];
	for(i = 0; i < order; i++) puts17(e, w[i], bps);
	put(e, 3, 6);							/* Rice, 2^3 partitions */
	for(p = 0; p < PARTS; p++)
	{
		first = p ? p * PLEN : order;
		kk = k[p];
		mask = (1 << kk) - 1;
		put(e, kk, 4);
		if(small[p]) { fe_rice(&e->b, &w[first], (p + 1) * PLEN - first, kk); continue; }
		for(i = first; i < (p + 1) * PLEN; i++)
		{
			fe_u32 z = w[i] < 0 ? ((fe_u32)-w[i] << 1) - 1 : (fe_u32)w[i] << 1;
			fe_u16 q = (fe_u16)(z >> kk);
			while(q >= 16) { put(e, 0, 16); q -= 16; }
			put(e, 1, (fe_s16)q + 1);
			if(kk) put(e, (fe_u16)z & mask, kk);
		}
	}
}

#ifdef FE_C_LOOPS
#ifndef FLACENC_HOST
#pragma CODE_SECTION(fe_sums, ".wavr_code")
#endif
void fe_sums(const fe_s32 *w, fe_s16 n, fe_s32 *st)
{
	fe_s16 j;
	while(n--)
	{
		fe_s32 d = *w++, t;
		for(j = 0; j < 8; j += 2) { st[j] += absv(d); t = d - st[j + 1]; st[j + 1] = d; d = t; }
		st[8] += absv(d);
	}
}
#ifndef FLACENC_HOST
#pragma CODE_SECTION(fe_stereo, ".wavr_code")
#endif
void fe_stereo(const fe_s16 *l, const fe_s16 *r, fe_s16 n, fe_s32 *sum)
{
	for(; n--; l++, r++)
	{
		fe_s32 x = (fe_s32)l[0] - 2 * (fe_s32)l[1] + l[2], y = (fe_s32)r[0] - 2 * (fe_s32)r[1] + r[2], t;
		sum[0] += absv(x); sum[1] += absv(y);
		t = x - y; sum[2] += absv(t);
		t = (x + y) >> 1; sum[3] += absv(t);
	}
}
#ifndef FLACENC_HOST
#pragma CODE_SECTION(fe_diff, ".wavr_code")
#endif
void fe_diff(fe_s32 *p, fe_s16 n) { for(; n--; p--) p[0] -= p[-1]; }
#ifndef FLACENC_HOST
#pragma CODE_SECTION(fe_part, ".wavr_code")
#endif
void fe_part(const fe_s32 *w, fe_s16 n, fe_s32 *res)
{
	res[0] = res[1] = 0;
	for(; n--; w++) { res[0] += absv(*w); res[1] |= absv(*w); }
}
#ifndef FLACENC_HOST
#pragma CODE_SECTION(put2, ".wavr_code")
#endif
static void put2(fe_bits *b, fe_u16 v, fe_s16 bits)
{
	fe_s16 left = b->room - bits;
	if(left > 0) { b->cur = (fe_u16)(b->cur << bits) | v; b->room = left; return; }
	*b->out++ = (b->room == 16 ? 0 : (fe_u16)(b->cur << b->room)) | (v >> -left);
	b->cur = v;
	b->room = left + 16;
}
#ifndef FLACENC_HOST
#pragma CODE_SECTION(fe_rice, ".wavr_code")
#endif
void fe_rice(fe_bits *b, const fe_s32 *w, fe_s16 n, fe_s16 k)
{
	for(; n--; w++)
	{
		fe_u16 z = *w < 0 ? (fe_u16)(-2 * *w - 1) : (fe_u16)(2 * *w), q = z >> k;
		if(q + 1 + k > 16) { while(q >= 16) { put2(b, 0, 16); q -= 16; } if(q) put2(b, 0, q); q = 0; }
		put2(b, (1 << k) | (z & ((1 << k) - 1)), q + 1 + k);
	}
}
#ifndef FLACENC_HOST
#pragma CODE_SECTION(fe_crc, ".wavr_code")
#endif
fe_u16 fe_crc(const fe_u16 *p, fe_u16 n, const fe_u16 *t)
{
	fe_u16 c = 0, v;
	while(n--)
	{
		v = *p++;
		c = (fe_u16)(c << 8) ^ t[(c >> 8) ^ (v >> 8)];
		c = (fe_u16)(c << 8) ^ t[(c >> 8) ^ (v & 0xff)];
	}
	return c;
}
#ifndef FLACENC_HOST
#pragma CODE_SECTION(fe_shift, ".wavr_code")
#endif
void fe_shift(fe_u16 *p, fe_u16 n, fe_u16 carry)
{
	fe_u16 v;
	for(; n--; carry = (fe_u16)(v << 8)) { v = *p; *p++ = carry | (v >> 8); }
}
#endif

#ifndef FLACENC_HOST
#pragma CODE_SECTION(fe_header, ".sram3_resident")
#endif
void fe_header(fe_u16 *o, fe_u32 rate, fe_s16 ch)
{
	fe_s16 i;
	for(i = 0; i < FE_HDRWORDS; i++) o[i] = 0;
	o[0] = 0x664c; o[1] = 0x6143;			/* fLaC */
	o[2] = 0x8000; o[3] = 34;				/* STREAMINFO, the last block */
	o[4] = o[5] = FE_BLOCK;
	/* frame sizes 0 = unknown: o[6..8]; rate 20, channels-1 3, bits-1 5 */
	o[9] = (fe_u16)(rate >> 4);
	o[10] = (fe_u16)((rate & 15) << 12) | (fe_u16)((ch - 1) << 9) | (15 << 4);
	/* total samples and MD5 0 = unknown */
}

/* the frame number (UTF-8 style, up to 2^21 frames) */
#ifndef FLACENC_HOST
#pragma CODE_SECTION(putnum, ".wavr_code")
#endif
static void putnum(FLACenc *e, fe_u32 f)
{
	if(f < 0x80) put(e, (fe_u16)f, 8);
	else if(f < 0x800) { put(e, 0xc0 | (fe_u16)((f >> 6)), 8); put(e, 0x80 | (fe_u16)((f & 63)), 8); }
	else if(f < 0x10000UL) { put(e, 0xe0 | (fe_u16)((f >> 12)), 8); put(e, 0x80 | (fe_u16)(((f >> 6) & 63)), 8); put(e, 0x80 | (fe_u16)((f & 63)), 8); }
	else { put(e, 0xf0 | (fe_u16)((f >> 18)), 8); put(e, 0x80 | (fe_u16)(((f >> 12) & 63)), 8); put(e, 0x80 | (fe_u16)(((f >> 6) & 63)), 8); put(e, 0x80 | (fe_u16)((f & 63)), 8); }
}

/* the frame header's CRC-8, after the header so far */
#ifndef FLACENC_HOST
#pragma CODE_SECTION(putcrc8, ".wavr_code")
#endif
static void putcrc8(FLACenc *e, const fe_u16 *out)
{
	fe_u16 bytes = bytesof(e, out), c, i;
	for(c = 0, i = 0; i < bytes; i++) c = e->t8[c ^ ((i & 1) ? out[i >> 1] & 0xff : out[i >> 1] >> 8)];
	put(e, c, 8);
}

#ifndef FLACENC_HOST
#pragma CODE_SECTION(fe_tail, ".wavr_code")
#endif
fe_u16 fe_tail(FLACenc *e, fe_s16 ch, fe_u16 bytes, fe_u16 *out)
{
	fe_u32	f = e->frame++;
	fe_s16	big, i;
	/* sync 2, codes 2, number, CRC-8 1, then the channels and CRC-16 2 */
	fe_s16	n = (fe_s16)bytes - 5 - (f < 0x80 ? 1 : f < 0x800 ? 2 : f < 0x10000UL ? 3 : 4)
				- 3 * (ch - 1) - 2 - 2;
	big = n - 1 > 256;					/* block size in 16 bits, not 8 */
	n -= 1 + big;
	e->b.out = out; e->b.cur = 0; e->b.room = 16;
	put(e, 0xfff8, 16);
	put(e, big ? 0x70 : 0x60, 8);					/* size at the end; rate from STREAMINFO */
	put(e, (fe_u16)((ch - 1) << 4) | 8, 8);		/* independent channels, 16 bits */
	putnum(e, f);
	put(e, (fe_u16)(n - 1), big ? 16 : 8);
	putcrc8(e, out);
	for(i = 1; i < ch; i++) { put(e, 0, 8); put(e, 0, 16); }	/* constant 0 */
	put(e, 3, 8);									/* verbatim, wasted bits: */
	put(e, 1, 8);									/* 8 of them, 8 bits a sample */
	for(i = 0; i < n; i++) put(e, 0, 8);
	put(e, crc16(e, out, bytesof(e, out)), 16);
	bytesof(e, out);								/* (writes an odd last byte) */
	return (fe_u16)n;
}

#ifndef FLACENC_HOST
#pragma CODE_SECTION(fe_frame, ".wavr_code")
#endif
fe_u16 fe_frame(FLACenc *e, const fe_s16 *l, const fe_s16 *r, fe_u16 *out)
{
	fe_s16	i, mode = 0;
	fe_u32	a = 0, b = 0, s = 0, m = 0, f = e->frame++;
	fe_u16	bytes, c;

	if(r)
	{
		fe_s32 q[4];
		q[0] = q[1] = q[2] = q[3] = 0;
		fe_stereo(l, r, FE_BLOCK - 2, q);
		a = q[0]; b = q[1]; s = q[2]; m = q[3];
		mode = 1;
		if(a + s < a + b && a <= m) mode = 8;
		else if(m + s < a + b) mode = 10;
	}
	e->b.out = out; e->b.cur = 0; e->b.room = 16;
	put(e, 0xfff8, 16);
	put(e, 0xa0, 8);						/* 1024; rate from STREAMINFO */
	put(e, (fe_u16)(mode << 4) | 8, 8);				/* 16 bits */
	putnum(e, f);
	putcrc8(e, out);

	for(i = 0; i < FE_BLOCK; i++) e->w[i] = mode == 10 ? ((fe_s32)l[i] + r[i]) >> 1 : (fe_s32)l[i];
	subframe(e, 16);
	if(r)
	{
		for(i = 0; i < FE_BLOCK; i++) e->w[i] = mode == 1 ? (fe_s32)r[i] : (fe_s32)l[i] - r[i];
		subframe(e, mode == 1 ? 16 : 17);
	}
	i = e->b.room & 7;
	if(i) put(e, 0, i);
	bytes = bytesof(e, out);
	c = crc16(e, out, bytes);
	put(e, c, 16);
	return bytesof(e, out);
}
