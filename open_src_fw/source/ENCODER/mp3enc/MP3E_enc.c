/*****************************************************************************
    MP3E_enc.c - bobris: our MP3 encoder (see MP3E_enc.h).

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.

    Written from the MPEG-1 audio standard's description of Layer III; the
    tables are in MP3E_tables.c.

    Number formats: samples and subband samples are 16 bits (the subband
    samples at half scale), MDCT lines 32 bits. The loops marked "asm" are
    MP3E_dsp.asm on the player; the C here is their exact model (the PC
    test runs it, or the assembly through tools/mp3test/asm2c.py).
 *****************************************************************************/
#include <string.h>
#ifdef MP3E_HOST
#include <stdio.h>
#endif
#include "MP3E_enc.h"
#include "MP3E_tables.h"

#ifdef MP3E_HOST
typedef int64_t me_acc;			/* the DSP's 40-bit accumulator */
#define ME_CODE
#else
#define ME_CODE
#endif

/* G0: the global gain at which a line of our MDCT scale is quantized to
   |xr|^(3/4) / 2^7 (the scale of xr34); found by measuring (tools/mp3enctest) */
#ifndef ME_G0
#define ME_G0		98
#endif
#define ME_MAXIX	8206		/* 15 + 2^13 - 1 */

static const me_u16 brTab[] = { 64, 5, 96, 7, 128, 9, 160, 10 };
/* the low pass (lines of 38.3 Hz) by bitrate */
static const me_u16 lpTab[] = { 64, 274, 96, 366, 128, 418, 160, 458 };

/*-- bits ---------------------------------------------------------------------------*/

typedef struct { me_u16 *p; me_u16 cur, n; } me_bw;

static void put(me_bw *b, me_u16 v, me_u16 n)
{
	if(n == 0) return;
	v &= (me_u16)(0xffffu >> (16 - n));
	if(b->n + n < 16)
	{
		b->cur = (me_u16)((b->cur << n) | v);
		b->n += n;
		return;
	}
	n = b->n + n - 16;				/* bits left over */
	*b->p++ = (me_u16)((b->n ? (me_u16)(b->cur << (16 - b->n)) : 0) | (v >> n));
	b->cur = v;						/* the low n bits count */
	b->n = n;
}

/* a * c / 2^15, rounded down (exactly; as the assembly does it) */
static me_s32 m15(me_s32 a, me_s16 c)
{
	me_s32 lo = (me_s32)((me_u32)a & 0xffff) * c;		/* fits: 65535 * 32768 */
	return (me_s32)((me_u32)((me_s32)(me_s16)(a >> 16) * c) << 1) + (lo >> 15);
}

/*-- the loops (asm) ----------------------------------------------------------------*/

#if defined(MP3E_HOST) && !defined(ME_ASMMODEL)

static me_s32 sat32(me_acc v)
{
	return v > 0x7fffffffL ? 0x7fffffffL : v < -0x7fffffffL - 1 ? -0x7fffffffL - 1 : (me_s32)v;
}

/* y[i] = sum over j of win[i][j] * x[-i - 64 j] */
void me_window(const me_s16 *x, me_s16 *y)
{
	int i, j;
	for(i = 0; i < 64; i++)
	{
		me_acc a = 0;
		for(j = 0; j < 8; j++) a += (me_acc)me_win[i * 8 + j] * x[-i - 64 * j];
		y[i] = (me_s16)(sat32(a + 0x8000) >> 16);
	}
}

static me_s16 sat16(me_s32 v)
{
	return (me_s16)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
}

/* the matrix's symmetry takes the 64 y to 32 a; then
   s[k] = sum over m of a[m] cos((2k+1) m pi / 64) */
void me_matrix(const me_s16 *y, me_s16 *a, me_s16 *s)
{
	int k, m;
	a[0] = y[16];
	for(m = 1; m < 16; m++) a[m] = sat16((me_s32)y[16 + m] + y[16 - m]);
	a[16] = sat16((me_s32)y[32] + y[0]);
	for(m = 17; m < 32; m++) a[m] = sat16((me_s32)y[16 + m] - y[80 - m]);
	for(k = 0; k < 32; k++)
	{
		me_acc v = 0;
		for(m = 0; m < 32; m++) v += (me_acc)a[m] * me_cos[k * 32 + m];
		s[k] = (me_s16)(sat32((v >> 3) + 0x8000) >> 16);
	}
}

/* 18 lines from 36 subband samples */
void me_mdct(const me_s16 *z, me_s32 *xr)
{
	int k, n;
	for(k = 0; k < 18; k++)
	{
		me_acc v = 0;
		for(n = 0; n < 36; n++) v += (me_acc)z[n] * me_mdctt[k * 36 + n];
		xr[k] = sat32(v >> 4);
	}
}

void me_alias(me_s32 *xr)
{
	int sb, i;
	for(sb = 1; sb < 32; sb++)
		for(i = 0; i < 8; i++)
		{
			me_s32 a = xr[18 * sb - 1 - i], b = xr[18 * sb + i];
			xr[18 * sb - 1 - i] = m15(a, me_aliast[i]) - m15(b, me_aliast[8 + i]);	/* ca < 0: the table has |ca| */
			xr[18 * sb + i]     = m15(b, me_aliast[i]) + m15(a, me_aliast[8 + i]);
		}
}

/* xr34 = |xr|^(3/4) * 2^7 (from a table of (1 + k/256)^(3/4) and 2^(q/4)) */
void me_pow34(const me_s32 *xr, me_s32 *xr34, me_u16 n)
{
	me_u16 i;
	for(i = 0; i < n; i++)
	{
		me_u32 v = xr[i] < 0 ? (me_u32)0 - (me_u32)xr[i] : (me_u32)xr[i], t;
		me_s16 e, sh;
		me_u16 k, f, p;
		if(v > 0x7fffffffUL) v = 0x7fffffffUL;
		if(v == 0) { xr34[i] = 0; continue; }
		for(e = 0; !(v & 0x40000000UL); e++) v <<= 1;	/* v = 1.xxx * 2^30, |xr| = v / 2^e */
		k = (me_u16)(v >> 22) & 255;
		f = (me_u16)(v >> 6);
		p = (me_u16)(me_pow34t[k] + (me_u16)(((me_u32)(me_u16)(me_pow34t[k + 1] - me_pow34t[k]) * f) >> 16));
		t = ((me_u32)p * (me_u16)me_p34x[2 * e]) >> 6;	/* Q24 */
		sh = me_p34x[2 * e + 1];
		xr34[i] = (me_s32)(sh >= 0 ? t << sh : t >> -sh);
	}
}

void me_quant(const me_s32 *xr34, me_s16 *ix, me_u16 n, const me_q *q)
{
	me_u16 i;
	for(i = 0; i < n; i++)
	{
		me_u32 x = (me_u32)xr34[i];
		me_u32 t = ((x >> 16) * q->step) + (((x & 0xffff) * q->step) >> 16);
		t = (t + (me_u32)q->rc) >> q->sh;
		ix[i] = (me_s16)(t > 32767 ? 32767 : t);
	}
}

/* bits of n pairs with a table: len[x * xlen + y] (low byte: with the sign
   bits), lb linbits (x, y >= 15 take 15 and lb more bits) */
me_u16 me_pairbits(const me_s16 *ix, me_u16 n, const me_u16 *len, me_u16 xlen, me_u16 lb)
{
	me_u16 bits = 0;
	for(; n; n--, ix += 2)
	{
		me_u16 x = ix[0], y = ix[1];
		if(lb)
		{
			if(x >= 15) { x = 15; bits += lb; }
			if(y >= 15) { y = 15; bits += lb; }
		}
		bits += len[x * xlen + y] & 255;
	}
	return bits;
}

#endif

/*-- the filter bank ----------------------------------------------------------------*/

/* 576 samples of one channel to 576 MDCT lines */
static void analyse(MP3enc *e, int ch, const me_s16 *pcm)
{
	me_s16 *h = e->hist[ch];
	int t, i;

	memcpy(h + 512, pcm, ME_GRAN * sizeof(me_s16));
	for(t = 0; t < 18; t++)
	{
		me_window(h + 512 + 32 * t + 31, e->y);
		me_matrix(e->y, e->a, e->s);
		/* odd subbands: odd samples negated (the frequency inversion) */
		for(i = 0; i < 32; i++)
			e->z[ch][i][18 + t] = (me_s16)(((i & t) & 1) ? -e->s[i] : e->s[i]);
	}
	memmove(h, h + ME_GRAN, 512 * sizeof(me_s16));
	for(i = 0; i < 32; i++)
	{
		me_mdct(e->z[ch][i], e->xr[ch] + 18 * i);
		memcpy(e->z[ch][i], e->z[ch][i] + 18, 18 * sizeof(me_s16));
	}
	me_alias(e->xr[ch]);
	for(i = e->lines; i < ME_GRAN; i++) e->xr[ch][i] = 0;
}

/*-- quantizing ---------------------------------------------------------------------*/


/* the quantizer for global gain g: ix = (xr34 * step / 2^16 + rc) >> sh;
   0 if g is outside what the shifts can do */
static int qparams(me_s16 g, me_q *q)
{
	me_s16 n = (me_s16)(g - ME_G0), r, Q;
	Q = (me_s16)((3 * n) >> 4);			/* rounded down */
	r = (me_s16)(3 * n - 16 * Q);
	q->step = me_step[r];
	q->sh = (me_s16)(7 + Q);
	if(q->sh < 1) return 0;
	if(q->sh > 30) { q->sh = 30; q->step = 0; }	/* all lines 0 */
	q->rc = 26568L;						/* 0.4054, Q16 */
	q->rc = q->sh >= 16 ? q->rc << (q->sh - 16) : q->rc >> (16 - q->sh);
	return 1;
}

/*-- Huffman ------------------------------------------------------------------------*/

static const me_u16 lin16[8] = { 1, 2, 3, 4, 6, 8, 10, 13 };
static const me_u16 lin24[8] = { 4, 5, 6, 7, 8, 9, 11, 13 };

/* bits of the pairs ix[a..b) with table t */
static me_u16 pairBits(const me_s16 *ix, me_u16 a, me_u16 b, me_u16 t)
{
	return me_pairbits(ix + a, (me_u16)((b - a) >> 1), me_hlen + me_htab[3 * t], me_htab[3 * t + 1], me_htab[3 * t + 2]);
}

/* the cheapest table for ix[a..b) whose largest is mx; its bits in *bits */
static me_u16 pickTable(const me_s16 *ix, me_u16 a, me_u16 b, me_s16 mx, me_u16 *bits)
{
	static const me_u16 cand[] = { 0, 0, 0,  1, 0, 0,  2, 3, 0,  5, 6, 0,  7, 8, 9,  7, 8, 9,
								   10, 11, 12,  10, 11, 12 };
	me_u16 c[3], nc = 0, i, best = 0, bb = 0xffff;
	if(mx == 0 || a >= b) { *bits = 0; return 0; }
	if(mx <= 7) { for(i = 0; i < 3; i++) if(cand[3 * mx + i]) c[nc++] = cand[3 * mx + i]; }
	else if(mx <= 15) { c[0] = 13; c[1] = 15; nc = 2; }
	else
	{
		me_u16 need = (me_u16)(mx - 15);
		for(i = 0; i < 8 && ((1u << lin16[i]) - 1) < need; i++) ;
		c[nc++] = 16 + i;
		for(i = 0; i < 8 && ((1u << lin24[i]) - 1) < need; i++) ;
		c[nc++] = 24 + i;
	}
	for(i = 0; i < nc; i++)
	{
		me_u16 n = pairBits(ix, a, b, c[i]);
		if(n < bb) { bb = n; best = c[i]; }
	}
	*bits = bb;
	return best;
}

static me_s16 maxOf(const me_s16 *ix, me_u16 a, me_u16 b)
{
	me_s16 m = 0;
	for(; a < b; a++) if(ix[a] > m) m = ix[a];
	return m;
}

/* the layout of a granule's lines and its bits (the part 2+3 length) */
static me_u16 layout(const me_s16 *ix, me_u16 lines, me_gch *g)
{
	me_u16 rz = lines, c1, nb, b0, b1, e0, e1, bits = 0, n, ca = 0, cb = 0, i;
	me_s16 m0, m1, m2;
	while(rz >= 2 && ix[rz - 1] == 0 && ix[rz - 2] == 0) rz -= 2;
	c1 = rz;
	while(c1 >= 4 && ix[c1 - 1] <= 1 && ix[c1 - 2] <= 1 && ix[c1 - 3] <= 1 && ix[c1 - 4] <= 1) c1 -= 4;
	g->bigv = c1 >> 1;
	/* count1: table A or B */
	for(i = c1; i < rz; i += 4)
	{
		me_u16 q = (me_u16)(ix[i] * 8 + ix[i + 1] * 4 + ix[i + 2] * 2 + ix[i + 3]);
		me_u16 s = (me_u16)(ix[i] + ix[i + 1] + ix[i + 2] + ix[i + 3]);
		ca += me_qlen[q] + s;
		cb += 4 + s;
	}
	g->c1sel = cb < ca;
	bits = g->c1sel ? cb : ca;
	/* big values: three regions on band edges */
	for(nb = 0; nb < 22 && me_sfb[nb] < c1; nb++) ;
	b0 = (me_u16)((nb + 1) / 3); if(b0 < 1) b0 = 1; if(b0 > 16) b0 = 16;
	b1 = (me_u16)((nb + 1) / 3); if(b1 < 1) b1 = 1; if(b1 > 8) b1 = 8;
	if(b0 + b1 > 22) b1 = (me_u16)(22 - b0);
	g->r0 = (me_u16)(b0 - 1);
	g->r1 = (me_u16)(b1 - 1);
	e0 = me_sfb[b0] < c1 ? me_sfb[b0] : c1;
	e1 = me_sfb[b0 + b1] < c1 ? me_sfb[b0 + b1] : c1;
	m0 = maxOf(ix, 0, e0); m1 = maxOf(ix, e0, e1); m2 = maxOf(ix, e1, c1);
	if(m0 > ME_MAXIX || m1 > ME_MAXIX || m2 > ME_MAXIX) return 0xffff;	/* g too small */
	g->tsel[0] = pickTable(ix, 0, e0, m0, &n);  bits += n;
	g->tsel[1] = pickTable(ix, e0, e1, m1, &n); bits += n;
	g->tsel[2] = pickTable(ix, e1, c1, m2, &n); bits += n;
	g->part23 = bits;
	return bits;
}

static void putPairs(me_bw *b, const me_s16 *ix, const me_s32 *xr, me_u16 a, me_u16 e, me_u16 t)
{
	const me_u16 *code = me_hcode + me_htab[3 * t], *len = me_hlen + me_htab[3 * t];
	me_u16 xlen = me_htab[3 * t + 1], lb = me_htab[3 * t + 2];
	if(t == 0) return;
	for(; a < e; a += 2)
	{
		me_u16 x = ix[a], y = ix[a + 1], xx = x, yy = y, l, c, n;
		if(lb) { if(xx > 15) xx = 15; if(yy > 15) yy = 15; }
		l = len[xx * xlen + yy];
		c = code[xx * xlen + yy];
		n = (me_u16)((l & 255) - (xx != 0) - (yy != 0));	/* the table counts the sign bits too */
		if(n > 16) { put(b, (me_u16)(l >> 8), (me_u16)(n - 16)); put(b, c, 16); }
		else put(b, c, n);
		if(lb && x >= 15) put(b, (me_u16)(x - 15), lb);
		if(x) put(b, xr[a] < 0, 1);
		if(lb && y >= 15) put(b, (me_u16)(y - 15), lb);
		if(y) put(b, xr[a + 1] < 0, 1);
	}
}

/* the granule's Huffman data into the main data */
static void putGranule(me_bw *b, const me_s16 *ix, const me_s32 *xr, const me_gch *g, me_u16 lines)
{
	me_u16 c1 = (me_u16)(2 * g->bigv), e0, e1, i, rz;
	e0 = me_sfb[g->r0 + 1] < c1 ? me_sfb[g->r0 + 1] : c1;
	e1 = me_sfb[g->r0 + g->r1 + 2] < c1 ? me_sfb[g->r0 + g->r1 + 2] : c1;
	putPairs(b, ix, xr, 0, e0, g->tsel[0]);
	putPairs(b, ix, xr, e0, e1, g->tsel[1]);
	putPairs(b, ix, xr, e1, c1, g->tsel[2]);
	rz = lines;
	while(rz >= 2 && ix[rz - 1] == 0 && ix[rz - 2] == 0) rz -= 2;
	for(i = c1; i < rz; i += 4)
	{
		me_u16 q = (me_u16)(ix[i] * 8 + ix[i + 1] * 4 + ix[i + 2] * 2 + ix[i + 3]), k;
		if(g->c1sel) put(b, (me_u16)(15 - q), 4);
		else put(b, me_qcode[q], me_qlen[q]);
		for(k = 0; k < 4; k++) if(ix[i + k]) put(b, xr[i + k] < 0, 1);
	}
}

/*-- a granule ----------------------------------------------------------------------*/

/* bits of both channels at global gain g (0xffff: g is too small) */
#ifdef MP3E_HOST
long me_tries;			/* for the PC test: tryGain calls */
#endif
static me_u16 tryGain(MP3enc *e, me_s16 g)
{
	me_q q;
	me_u16 bits = 0, ch;
#ifdef MP3E_HOST
	me_tries++;
#endif
	if(!qparams(g, &q)) return 0xffff;
	for(ch = 0; ch < 2; ch++)
	{	/* the largest line must quantize to at most ME_MAXIX (me_quant's
		   shifts would overflow for much larger ones) */
		me_u32 x = (me_u32)e->x34max[ch];
		me_u32 t = ((x >> 16) * q.step) + (((x & 0xffff) * q.step) >> 16);
		if(((t + (me_u32)q.rc) >> q.sh) > ME_MAXIX) return 0xffff;
	}
	for(ch = 0; ch < 2; ch++)
	{
		me_u16 n;
		me_quant(e->xr34[ch], e->ix[ch], e->lines, &q);
		n = layout(e->ix[ch], e->lines, &e->si[e->gr][ch]);
		if(n > 4095) return 0xffff;
		bits += n;
	}
	for(ch = 0; ch < 2; ch++) e->si[e->gr][ch].gain = (me_u16)g;
	return bits;
}

static void msStereo(MP3enc *e)
{
	me_s32 *l = e->xr[0], *r = e->xr[1];
	me_u16 i;
	for(i = 0; i < e->lines; i++)
	{
		me_s32 a = (l[i] >> 1) + (r[i] >> 1), b = (l[i] >> 1) - (r[i] >> 1);
		l[i] = m15(a, 23170) << 1;		/* (L+R)/sqrt(2) */
		r[i] = m15(b, 23170) << 1;
	}
}

static me_u16 msWanted(MP3enc *e)
{
	me_u32 m = 0, s = 0;
	me_u16 i;
	for(i = 0; i < e->lines; i++)
	{
		me_s32 a = (e->xr[0][i] >> 1) + (e->xr[1][i] >> 1), b = (e->xr[0][i] >> 1) - (e->xr[1][i] >> 1);
		m += (me_u32)((a < 0 ? -a : a) >> 10);
		s += (me_u32)((b < 0 ? -b : b) >> 10);
	}
	return s < m / 2;
}

void me_init(MP3enc *e, me_u16 kbps)
{
	me_u16 i;
	memset(e, 0, sizeof(*e));
	for(i = 0; i < 8 && brTab[i] != kbps; i += 2) ;
	if(i == 8) { i = 4; kbps = 128; }
	e->kbps = kbps;
	e->brindex = brTab[i + 1];
	e->lines = lpTab[i + 1];
	e->fbytes = (me_u16)(144000UL * kbps / 44100UL);
	e->padstep = (me_s32)(144000UL * kbps % 44100UL);
	e->lastg = 150;
}

me_u16 me_granule(MP3enc *e, const me_s16 *pcm, me_u16 *out)
{
	me_u16 mdbits, budget, ch, got;
	me_bw bw;

	analyse(e, 0, pcm);
	analyse(e, 1, pcm + ME_GRAN);

	if(e->gr == 0)
	{	/* a new frame: its size and its stereo */
		e->padrem += e->padstep;
		e->pad = e->padrem >= 44100L;
		if(e->pad) e->padrem -= 44100L;
		e->ms = msWanted(e);
		e->mdn = 0;
	}
	if(e->ms) msStereo(e);
	mdbits = (me_u16)((e->fbytes + e->pad) * 8 - 32 - 256);
	budget = e->gr == 0 ? mdbits / 2 : (me_u16)(mdbits - e->mdn);

	/* the smallest global gain that fits */
	for(ch = 0; ch < 2; ch++)
	{
		me_u16 i;
		me_s32 m = 0;
		me_pow34(e->xr[ch], e->xr34[ch], e->lines);
		for(i = 0; i < e->lines; i++) if(e->xr34[ch][i] > m) m = e->xr34[ch][i];
		e->x34max[ch] = m;
	}
	/* from the last granule's gain: out in growing steps, then halving */
	{
		me_s16 lo, hi, g = e->lastg, step = 1, last;
		me_u16 b = tryGain(e, g);
		last = g;
		if(b <= budget)
		{
			hi = g; got = b;
			for(;;)
			{
				lo = (me_s16)(hi - step);
				if(lo < 0) { lo = -1; break; }
				b = tryGain(e, lo); last = lo;
				if(b > budget) break;
				hi = lo; got = b; step <<= 1;
			}
		}
		else
		{
			lo = g;
			for(;;)
			{
				hi = (me_s16)(lo + step);
				if(hi >= 255) { hi = 255; got = tryGain(e, hi); last = hi; break; }
				b = tryGain(e, hi); last = hi;
				if(b <= budget) { got = b; break; }
				lo = hi; step <<= 1;
			}
		}
		while(hi - lo > 1)		/* bits(hi) fit, bits(lo) do not (or lo is -1) */
		{
			me_s16 mid = (me_s16)((lo + hi) >> 1);
			b = tryGain(e, mid); last = mid;
			if(b <= budget) { hi = mid; got = b; }
			else lo = mid;
		}
		if(last != hi) got = tryGain(e, hi);	/* ix and the side info of hi */
		e->lastg = hi;
	}

	/* the Huffman data */
	bw.p = e->md + (e->mdn >> 4);
	bw.n = e->mdn & 15;
	bw.cur = (me_u16)(bw.n ? *bw.p >> (16 - bw.n) : 0);
	for(ch = 0; ch < 2; ch++)
	{
#ifdef MP3E_HOST
		me_u16 *p0 = bw.p, n0 = bw.n, got1;
		putGranule(&bw, e->ix[ch], e->xr[ch], &e->si[e->gr][ch], e->lines);
		got1 = (me_u16)((bw.p - p0) * 16 + bw.n - n0);
		if(got1 != e->si[e->gr][ch].part23)
			fprintf(stderr, "gr %d ch %d: wrote %u bits, counted %u (bigv %u t %u %u %u c1 %u)\n", e->gr, ch, got1,
					e->si[e->gr][ch].part23, e->si[e->gr][ch].bigv, e->si[e->gr][ch].tsel[0], e->si[e->gr][ch].tsel[1],
					e->si[e->gr][ch].tsel[2], e->si[e->gr][ch].c1sel);
#else
		putGranule(&bw, e->ix[ch], e->xr[ch], &e->si[e->gr][ch], e->lines);
#endif
	}
	if(bw.n) *bw.p = (me_u16)(bw.cur << (16 - bw.n));
	e->mdn += got;

	if(e->gr == 0) { e->gr = 1; return 0; }
	e->gr = 0;

	/* the frame: header, side info, main data, zeros to the end */
	{
		me_bw o;
		me_u16 gr, i, n, fbits;
		o.p = out; o.cur = e->ocur; o.n = e->obit;
		put(&o, 0xfffb, 16);
		put(&o, (me_u16)((e->brindex << 4) | (e->pad << 1)), 8);
		put(&o, (me_u16)(0x40 | (e->ms ? 0x20 : 0) | 0x04), 8);	/* joint stereo, original */
		put(&o, 0, 9);						/* main_data_begin */
		put(&o, 0, 3);						/* private */
		put(&o, 0, 8);						/* scfsi */
		for(gr = 0; gr < 2; gr++)
			for(ch = 0; ch < 2; ch++)
			{
				me_gch *g = &e->si[gr][ch];
				put(&o, g->part23, 12);
				put(&o, g->bigv, 9);
				put(&o, g->gain, 8);
				put(&o, 0, 4);				/* scalefac_compress */
				put(&o, 0, 1);				/* window switching */
				put(&o, g->tsel[0], 5);
				put(&o, g->tsel[1], 5);
				put(&o, g->tsel[2], 5);
				put(&o, g->r0, 4);
				put(&o, g->r1, 3);
				put(&o, 0, 2);				/* preflag, scalefac_scale */
				put(&o, g->c1sel, 1);
			}
		for(i = 0; i < (e->mdn >> 4); i++) put(&o, e->md[i], 16);
		if(e->mdn & 15) put(&o, (me_u16)(e->md[i] >> (16 - (e->mdn & 15))), (me_u16)(e->mdn & 15));
		fbits = (me_u16)((e->fbytes + e->pad) * 8);
		for(n = (me_u16)(fbits - 32 - 256 - e->mdn); n; )
		{
			me_u16 k = n > 16 ? 16 : n;
			put(&o, 0, k);
			n -= k;
		}
		e->ocur = o.cur; e->obit = o.n;
		return (me_u16)(o.p - out);
	}
}
