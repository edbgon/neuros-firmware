/*****************************************************************************
    WMA_dec.c - bobris: our WMA (version 1 and 2) decoder, with its own ASF
    reader. See WMA_dec.h.

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.

    The format follows FFmpeg's wmadec.c, which was used as the reference
    (output compared on the PC); the code here is written for the DSP:
    16-bit int, fixed point, no floating point, no allocations.

    Superframes (bit reservoir): a frame may begin in one audio object and
    end in the next. The bits it has in the old object (the carry) are moved
    to just in front of where the next object goes, ending where that
    object's superframe header ends; the header's bits are put back over
    them after the header is read, so the frame reads straight on.
 *****************************************************************************/
#include "WMA_dec.h"
#include "WMA_tables.h"
#ifdef WMA_TRACE
#include <stdio.h>
#include <stdlib.h>
#endif
#ifndef WMA_HOST
/* on the player: the Vorbis transform's copy for WMA (made by build.py) */
#define mdct_backward	wmdct_backward
#endif
#include "../vorbis/OGGV_mdct.h"

#ifdef WMA_HOST
#include <string.h>
#else
#include <string.h>
#endif
/* n elements */
#define MEMSET(p, v, n)	memset((p), (v), (n) * sizeof(*(p)))
#define MEMMOVE(d, s, n) memmove((d), (s), (n) * sizeof(*(d)))

#define OBJBIT		((wm_u32)d->objw * 16)	/* bit in buf where objects go */

/* word i of the far tables (on the player: in external memory) */
#ifdef WMA_HOST
#define FAR(i)		WMA_farTab[i]
#else
#define FAR(i)		WMA_far(i)
#endif

/*== numbers ================================================================*/

/* (c * m) >> 15, exact (floor), without a 64-bit product */
static wm_s32 MUL15(wm_s32 c, wm_u16 m)
{
	wm_s16	hi = (wm_s16)(c >> 16);
	wm_u16	lo = (wm_u16)c;
	return ((wm_s32)hi * m << 1) + (wm_s32)(((wm_u32)lo * m) >> 15);
}

/* (c * m) >> 16, exact (floor) */
static wm_s32 MUL16(wm_s32 c, wm_u16 m)
{
	wm_s16	hi = (wm_s16)(c >> 16);
	wm_u16	lo = (wm_u16)c;
	return (wm_s32)hi * m + (wm_s32)(((wm_u32)lo * m) >> 16);
}

static wm_s16 sat16(wm_s32 v)
{
	if(v > 32767) return 32767;
	if(v < -32768) return -32768;
	return (wm_s16)v;
}

/* 2^(x / 65536) */
static wm_pf pf_exp2(wm_s32 x)
{
	wm_pf	r;
	wm_u16	f = (wm_u16)x;
	wm_s16	k = f >> 10;
	wm_u16	a = WMA_exp2tab[k], b = WMA_exp2tab[k + 1];
	wm_u32	m = a + (((wm_u32)(b - a) * (f & 1023) + 512) >> 10);
	r.e = (wm_s16)(x >> 16) + 1;
	if(m >= 32768) { m >>= 1; r.e++; }
	r.m = (wm_u16)m;
	return r;
}

/* log2 of a, Q16 */
static wm_s32 pf_log2(wm_pf a)
{
	wm_u16	f = (a.m - 16384) << 2;		/* the fraction above 1.0, Q16 */
	wm_s16	k = f >> 10;
	wm_u16	p = WMA_log2tab[k], q = WMA_log2tab[k + 1];
	wm_u32	l = p + (((wm_u32)(q - p) * (f & 1023) + 512) >> 10);	/* Q15 */
	return ((wm_s32)(a.e - 1) << 16) + (wm_s32)(l << 1);
}

static wm_pf pf_mul(wm_pf a, wm_pf b)
{
	wm_pf	r;
	wm_u32	p;
	if(a.m == 0 || b.m == 0) { r.m = 0; r.e = 0; return r; }
	p = ((wm_u32)a.m * b.m + 16384) >> 15;
	r.e = a.e + b.e;
	if(p < 16384) { p <<= 1; r.e--; }
	r.m = (wm_u16)p;
	return r;
}

static wm_pf pf_add(wm_pf a, wm_pf b)
{
	wm_u32	s;
	wm_s16	d;
	if(b.m == 0) return a;
	if(a.m == 0) return b;
	if(a.e < b.e) { wm_pf t = a; a = b; b = t; }
	d = a.e - b.e;
	if(d > 15) return a;
	s = (wm_u32)a.m + (b.m >> d);
	if(s >= 32768) { s >>= 1; a.e++; }
	a.m = (wm_u16)s;
	return a;
}

static wm_pf pf_div(wm_pf a, wm_pf b)
{
	wm_pf	r;
	wm_u32	q;
	if(a.m == 0 || b.m == 0) { r.m = 0; r.e = 0; return r; }
	q = ((wm_u32)a.m << 15) / b.m;
	r.e = a.e - b.e;
	if(q >= 32768) { q >>= 1; r.e++; }
	r.m = (wm_u16)q;
	return r;
}

static wm_pf pf_sqrt(wm_pf a)
{
	wm_pf	r;
	wm_u32	x, s, bit;
	wm_s16	e = a.e;
	if(a.m == 0) return a;
	x = a.m;
	if(!(e & 1)) { x <<= 1; e--; }
	x <<= 16;
	s = 0;
	for(bit = 1UL << 30; bit; bit >>= 2)
	{	/* integer square root */
		if(x >= s + bit) { x -= s + bit; s = (s >> 1) + bit; }
		else s >>= 1;
	}
	r.m = (wm_u16)(s >> 1);
	r.e = (wm_s16)((e - 15) / 2 + 8);
	if(r.m < 16384) { r.m <<= 1; r.e--; }
	return r;
}

static wm_pf pf_int(wm_u32 v)
{
	wm_pf	r;
	r.e = 15;
	if(v == 0) { r.m = 0; r.e = 0; return r; }
	while(v >= 32768) { v >>= 1; r.e++; }
	while(v < 16384) { v <<= 1; r.e--; }
	r.m = (wm_u16)v;
	return r;
}

/* c (Q16) times f, to Q9: c * f / 2^16 */
static wm_s32 apply(wm_s32 c, wm_pf f)
{
	wm_s32	x = MUL15(c, f.m);
	wm_s16	s = f.e - 16;
	if(s >= 0)
	{
		if(s > 14) s = 14;
		if(x > (0x7fffffffL >> s)) return 0x7fffffffL;
		if(x < -(0x7fffffffL >> s)) return -0x7fffffffL;
		return x << s;
	}
	if(s < -31) return 0;
	return x >> -s;
}

#define LG_TEN20(x)	(((wm_s32)(x) * 174163L + 8) >> 4)	/* x * log2(10) / 20, Q16 */
#define LG_TEN16(x)	(((wm_s32)(x) * 217704L + 8) >> 4)	/* x * log2(10) / 16, Q16 */

/* the transform's gain against FFmpeg's, log2 Q16 (see wmatest) */
#define LG_MDCT		0L

/*== bits ===================================================================*/

static wm_u16 gb(WMAdec *d, wm_s16 n)
{
	wm_u16	i = (wm_u16)(d->bp >> 4);
	wm_u32	v;
	if(n == 0) return 0;
	if(d->bp + n > d->bend) { d->err = 1; d->bp = d->bend; return 0; }
	v = ((wm_u32)d->buf[i] << 16) | d->buf[i + 1];
	v <<= (wm_s16)(d->bp & 15);
	d->bp += n;
	return (wm_u16)(v >> (32 - n));
}

static wm_u16 gb1(WMAdec *d)
{
	wm_u16 i = (wm_u16)(d->bp >> 4);
	wm_u16 b;
	if(d->bp >= d->bend) { d->err = 1; return 0; }
	b = (d->buf[i] >> (15 - (wm_s16)(d->bp & 15))) & 1;
	d->bp++;
	return b;
}

/* walk the far tree at t; returns the first word of the leaf */
static wm_u16 huff(WMAdec *d, wm_u16 t)
{
	wm_u16 e = 0, v;
	wm_s16 n;
	for(n = 0; n < 24; n++)
	{
		v = FAR(t + 2 * e + gb1(d));
		if(v & 0x8000) return FAR(t + 2 * (v & 0x7fff));
		e = v;
	}
	d->err = 1;
	return 0;
}

/*== bit moves in buf =======================================================*/

static wm_u16 bit_get(const wm_u16 *b, wm_u32 p)
{
	return (b[(wm_u16)(p >> 4)] >> (15 - (wm_s16)(p & 15))) & 1;
}

static void bit_put(wm_u16 *b, wm_u32 p, wm_u16 v)
{
	wm_u16 m = 0x8000 >> (wm_s16)(p & 15);
	if(v) b[(wm_u16)(p >> 4)] |= m;
	else  b[(wm_u16)(p >> 4)] &= ~m;
}

/* move n bits from src to dst (any overlap) */
static void bit_move(wm_u16 *b, wm_u32 dst, wm_u32 src, wm_u32 n)
{
	wm_u32 i;
	if(dst == src || n == 0) return;
	if(dst < src)
	{
		/* forward; whole words when both are aligned alike */
		for(i = 0; i < n && ((dst + i) & 15); i++) bit_put(b, dst + i, bit_get(b, src + i));
		if(((src + i) & 15) == 0)
		{
			for(; i + 16 <= n; i += 16) b[(wm_u16)((dst + i) >> 4)] = b[(wm_u16)((src + i) >> 4)];
		}
		else
		{
			wm_s16 sh = (wm_s16)((src + i) & 15);
			for(; i + 16 <= n; i += 16)
			{
				wm_u16 k = (wm_u16)((src + i) >> 4);
				b[(wm_u16)((dst + i) >> 4)] = (wm_u16)((b[k] << sh) | (b[k + 1] >> (16 - sh)));
			}
		}
		for(; i < n; i++) bit_put(b, dst + i, bit_get(b, src + i));
	}
	else
	{
		for(i = n; i > 0; i--) bit_put(b, dst + i - 1, bit_get(b, src + i - 1));
	}
}

/*== setup ==================================================================*/

static const wm_u16 critical_freqs[25] = {
	100, 200, 300, 400, 510, 630, 770, 920, 1080, 1270, 1480, 1720, 2000, 2320,
	2700, 3150, 3700, 4400, 5300, 6400, 7700, 9500, 12000, 15500, 24500
};

static const wm_u16 coef_trees[6] = {
	WMA_FT_COEF0, WMA_FT_COEF1, WMA_FT_COEF2, WMA_FT_COEF3, WMA_FT_COEF4, WMA_FT_COEF5
};

static wm_s16 codec_init(WMAdec *d)
{
	wm_s32	rate = d->rate, br = d->bitrate;
	wm_u32	chr = (wm_u32)d->nch * rate;
	wm_s16	k, i, f = 100, tab;
	wm_s32	rate1;

	if(rate <= 0 || rate > 48000 || d->nch < 1 || d->nch > 2 || br <= 0) return 0;
	d->use_exp_vlc = d->flags2 & 1;
	d->use_bit_reservoir = (d->flags2 >> 1) & 1;
	d->use_var_block = (d->flags2 >> 2) & 1;
	if(d->version == 2 && d->flags2 == 0x000d) d->use_var_block = 0;	/* as FFmpeg */

	if(rate <= 16000) d->frame_len_bits = 9;
	else if(rate <= 22050 || (rate <= 32000 && d->version == 1)) d->frame_len_bits = 10;
	else d->frame_len_bits = 11;
	d->frame_len = 1 << d->frame_len_bits;

	if(d->use_var_block)
	{
		wm_s16 nb = ((d->flags2 >> 3) & 3) + 1;
		if(br / d->nch >= 32000) nb += 2;
		if(nb > d->frame_len_bits - 7) nb = d->frame_len_bits - 7;
		d->nb_block_sizes = nb + 1;
	}
	else d->nb_block_sizes = 1;

	/* bps = br / (nch * rate), bps1 = bps * 1.6 for stereo; compared as
	   br * 10 (16) against threshold * 10 * nch * rate */
#define BPS_GE(t100)	((wm_u32)br * 100 >= (wm_u32)(t100) * chr)
#define BPS1_GE(t100)	((wm_u32)br * (d->nch == 2 ? 160 : 100) >= (wm_u32)(t100) * chr)
	d->use_noise = 1;
	rate1 = rate;
	if(d->version == 2)
	{
		if(rate1 >= 44100) rate1 = 44100;
		else if(rate1 >= 22050) rate1 = 22050;
		else if(rate1 >= 16000) rate1 = 16000;
		else if(rate1 >= 11025) rate1 = 11025;
		else if(rate1 >= 8000) rate1 = 8000;
	}
	if(rate1 == 44100)
	{
		if(BPS1_GE(61)) d->use_noise = 0; else f = 40;
	}
	else if(rate1 == 22050)
	{
		if(BPS1_GE(116)) d->use_noise = 0;
		else if(BPS1_GE(72)) f = 70;
		else f = 60;
	}
	else if(rate1 == 16000)
	{
		f = ((wm_u32)br * 100 > 50UL * chr) ? 50 : 30;
	}
	else if(rate1 == 11025) f = 70;
	else if(rate1 == 8000)
	{
		if(!((wm_u32)br * 1000 > 625UL * chr)) f = 50;
		else if((wm_u32)br * 100 > 75UL * chr) d->use_noise = 0;
		else f = 65;
	}
	else
	{
		if(BPS_GE(80)) f = 75;
		else if(BPS_GE(60)) f = 60;
		else f = 50;
	}

	/* byte_offset_bits = log2(bps * frame_len / 8 + 0.5) + 2 */
	{
		wm_u32	v = ((wm_u32)br * d->frame_len + 4 * chr) / (8 * chr);
		wm_s16	l = 0;
		while(v > 1) { v >>= 1; l++; }
		d->byte_offset_bits = l + 2;
		if(d->use_bit_reservoir && 4 + 4 + d->byte_offset_bits + 3 > 32) return 0;
	}

	d->coefs_start = (d->version == 1) ? 3 : 0;
	for(k = 0; k < d->nb_block_sizes; k++)
	{
		wm_s16	block_len = d->frame_len >> k, n, j, pos, lpos;
		wm_u16	t = 0;
		if(d->version == 1)
		{
			lpos = 0;
			for(i = 0; i < 25; i++)
			{
				pos = (wm_s16)(((wm_u32)block_len * 2 * critical_freqs[i] + (rate >> 1)) / rate);
				if(pos > block_len) pos = block_len;
				d->exponent_bands[0][i] = pos - lpos;
				if(pos >= block_len) { i++; break; }
				lpos = pos;
			}
			d->exponent_sizes[0] = i;
		}
		else
		{
			wm_s16 a = d->frame_len_bits - 7 - k;
			if(a < 3)
			{
				if(rate >= 44100) t = WMA_FT_BANDS + 150 + 25 * a;
				else if(rate >= 32000) t = WMA_FT_BANDS + 75 + 25 * a;
				else if(rate >= 22050) t = WMA_FT_BANDS + 25 * a;
			}
			if(t)
			{
				n = FAR(t);
				for(i = 0; i < n; i++) d->exponent_bands[k][i] = FAR(t + 1 + i);
				d->exponent_sizes[k] = n;
			}
			else
			{
				j = 0;
				lpos = 0;
				for(i = 0; i < 25; i++)
				{
					pos = (wm_s16)(((wm_u32)block_len * 2 * critical_freqs[i] + ((wm_u32)rate << 1)) / (4 * (wm_u32)rate));
					pos <<= 2;
					if(pos > block_len) pos = block_len;
					if(pos > lpos) d->exponent_bands[k][j++] = pos - lpos;
					if(pos >= block_len) break;
					lpos = pos;
				}
				d->exponent_sizes[k] = j;
			}
		}
		d->coefs_end[k] = (d->frame_len - (d->frame_len * 9) / 100) >> k;
		d->high_band_start[k] = (wm_s16)(((wm_u32)block_len * f + 50) / 100);
		n = d->exponent_sizes[k];
		j = 0;
		pos = 0;
		for(i = 0; i < n; i++)
		{
			wm_s16 start = pos, end;
			pos += d->exponent_bands[k][i];
			end = pos;
			if(start < d->high_band_start[k]) start = d->high_band_start[k];
			if(end > d->coefs_end[k]) end = d->coefs_end[k];
			if(end > start) d->exponent_high_bands[k][j++] = end - start;
		}
		d->exponent_high_sizes[k] = j;
	}

	d->noise_k = d->use_exp_vlc ? 2270 : 4541;
	d->noise_lg = d->use_exp_vlc ? 369875L : 304339L;

	tab = 2;
	if(rate >= 32000)
	{
		if(!BPS1_GE(72)) tab = 0;
		else if(!BPS1_GE(116)) tab = 1;
	}
	d->coef_tree[0] = coef_trees[tab * 2];
	d->coef_tree[1] = coef_trees[tab * 2 + 1];

	d->prev_bits = d->block_bits = d->next_bits = d->frame_len_bits;
	d->reset_block_lengths = 1;
	d->noise_seed = 1;
	d->noise_index = 0;
	MEMSET(d->fout, 0, 2 * 2 * WMA_FRAME_MAX);
	return 1;
}

/*== one block ==============================================================*/

/* the next noise value, Q16 */
static wm_s16 noise(WMAdec *d)
{
	wm_s16 v;
	d->noise_seed = d->noise_seed * 314159UL + 1;
	v = (wm_s16)(((wm_s32)(wm_s16)(d->noise_seed >> 16) * d->noise_k) >> 15);
	if(++d->noise_index == 8192) { d->noise_index = 0; d->noise_seed = 1; }
#ifdef WMA_TRACE
	if(getenv("WMANONOISE")) return 0;	/* PC test: seeks compare exactly */
#endif
	return v;
}

static wm_s16 decode_exp_vlc(WMAdec *d, wm_s16 ch)
{
	const wm_u16 *	ptr = d->exponent_bands[d->frame_len_bits - d->block_bits];
	wm_u16 *		q = d->exps[ch];
	wm_u16 *		qend = q + (1 << d->block_bits);
	wm_s16			last, max, n;
	wm_u16			code;

	if(d->version == 1)
	{
		last = gb(d, 5) + 10;
		max = last;
		for(n = *ptr++; n > 0; n--) *q++ = last + 60;
	}
	else
	{
		last = 36;
		max = -100;
	}
	while(q < qend)
	{
		code = huff(d, WMA_FT_EXP);
		last += (wm_s16)code - 60;
		if(last < -60 || last > 95 || d->err) return 0;
		if(last > max) max = last;
		n = *ptr++;
		if(q + n > qend) return 0;
		for(; n > 0; n--) *q++ = last + 60;
	}
	d->exp_max[ch] = max + 60;
	return 1;
}

static void decode_exp_lsp(WMAdec *d, wm_s16 ch)
{
	wm_s16	lsp[10], i, j, n = 1 << d->block_bits, step = WMA_FRAME_MAX >> d->frame_len_bits;
	wm_s32	lmax = -0x7fffffffL;
	wm_u16 *e = d->exps[ch];
	wm_s16 *	lg = (wm_s16 *)e;

	for(i = 0; i < 10; i++)
		lsp[i] = (wm_s16)FAR(WMA_FT_LSP + 16 * i + gb(d, (i == 0 || i >= 8) ? 3 : 4));

	/* pass 1: log2 of the curve, Q10 */
	for(i = 0; i < n; i++)
	{
		wm_s32	w = (wm_s16)FAR(WMA_FT_COS + (wm_u16)(i * step));	/* cos Q15 */
		wm_pf	p, q, t;
		wm_s32	l;
		w = i ? (wm_s16)w : 32768L;		/* 2 cos, Q14 (cos 0 = 1 does not fit the table) */
		p.m = q.m = 16384; p.e = q.e = 0;		/* 0.5 */
		for(j = 1; j < 10; j += 2)
		{
			wm_s32 a = w - lsp[j - 1], b = w - lsp[j];	/* Q14 */
			q = pf_mul(q, pf_int((wm_u32)(a < 0 ? -a : a)));
			p = pf_mul(p, pf_int((wm_u32)(b < 0 ? -b : b)));
			q.e -= 14; p.e -= 14;
		}
		t = pf_int((wm_u32)(32768 - w)); t.e -= 14;		/* 2 - w */
		p = pf_mul(pf_mul(p, p), t);
		t = pf_int((wm_u32)(32768 + w)); t.e -= 14;		/* 2 + w */
		q = pf_mul(pf_mul(q, q), t);
		t = pf_add(p, q);
		if(t.m == 0) l = 0x3fffffffL;		/* the curve has a pole: the largest */
		else l = -(pf_log2(t) >> 2);		/* v = t^-1/4 */
		if(l > lmax) lmax = l;
		l >>= 6;
		if(l > 32767) l = 32767;
		if(l < -32768) l = -32768;
		lg[i] = (wm_s16)l;
	}
#ifdef WMA_TRACE
	if(getenv("WMAEXP")) { fprintf(stderr, "lsp %d %d %d %d %d %d %d %d %d %d n=%d:", lsp[0],lsp[1],lsp[2],lsp[3],lsp[4],lsp[5],lsp[6],lsp[7],lsp[8],lsp[9], n); for(i = 0; i < n; i += n / 16) fprintf(stderr, " %d", lg[i]); fprintf(stderr, "\n"); }
#endif
	/* pass 2: relative to the largest, Q15 */
	lmax >>= 6;
	if(lmax > 32767) lmax = 32767;
	for(i = 0; i < n; i++)
	{
		wm_pf v = pf_exp2(((wm_s32)lg[i] - lmax) << 6);
		wm_s16 s = -v.e;		/* v.m * 2^(v.e - 15) in Q15: m >> -v.e (v <= 1) */
		if(s < 0) e[i] = (wm_u16)((wm_u32)v.m << 1 > 32768UL ? 32768U : v.m << 1);
		else e[i] = (s >= 16) ? 0 : (wm_u16)(v.m >> s);
	}
#ifdef WMA_TRACE
	if(getenv("WMAEXP")) { fprintf(stderr, "E"); for(i = 0; i < n; i++) fprintf(stderr, " %u", e[i]); fprintf(stderr, "\n"); }
#endif
}

/* the relative size (to the channel's largest) of exponent idx: VLC */
#define VLC_LG(d, ch, idx)	(-LG_TEN16((d)->exp_max[ch] - (d)->exps[ch][idx]))

/* mean of the squares of the exponents [idx, idx + n) (relative) */
static wm_pf exp_power(WMAdec *d, wm_s16 ch, wm_s16 bsize, wm_s16 esize, wm_s16 base, wm_s16 n)
{
	wm_pf	s;
	wm_s16	i;
	s.m = 0; s.e = 0;
	for(i = 0; i < n; i++)
	{
		wm_s16	idx = base + (wm_s16)(((wm_s32)i << bsize) >> esize);
		wm_pf	v;
		if(d->use_exp_vlc) v = pf_exp2(2 * VLC_LG(d, ch, idx));
		else
		{
			v = pf_int(d->exps[ch][idx]);
			v.e -= 15;
			v = pf_mul(v, v);
		}
		s = pf_add(s, v);
	}
	return pf_div(s, pf_int(n));
}

/* coefficients x[0 .. n) at exponents base + (i << bsize >> esize), with the
   gain lg (log2, Q16), to Q9: how 0 the coefficient, 1 noise, 2 both. The
   factor is worked out again only where the exponent changes */
#define R_COEF	0
#define R_NOISE	1
#define R_BOTH	2
static void recon(WMAdec *d, wm_s16 ch, wm_s32 *x, wm_s16 n, wm_s16 bsize, wm_s16 esize,
				  wm_s16 base, wm_s32 lg, wm_s16 how)
{
	const wm_u16 *	e = d->exps[ch];
	wm_pf			f;
	wm_s16			i;
	wm_u16			last = 0xffff;
	if(!d->use_exp_vlc) f = pf_exp2(lg);
	for(i = 0; i < n; i++)
	{
		wm_u16	v = e[base + (wm_s16)(((wm_s32)i << bsize) >> esize)];
		wm_s32	c = how == R_COEF ? x[i] : how == R_NOISE ? noise(d) : x[i] + noise(d);
		if(d->use_exp_vlc)
		{
			if(v != last)
			{
				last = v;
				f = pf_exp2(lg - LG_TEN16(d->exp_max[ch] - (wm_s16)v));
			}
			x[i] = apply(c, f);
		}
		else x[i] = apply(MUL15(c, v), f);
	}
}

/*== window and overlap ======================================================*/

/* n samples to o (every nch-th): from y (step ystep words: +-4, a long at a
   time two longs on), negated (W_NEG), times the window w (backwards with
   W_BACK): added to the pending half there (W_ADD, to full scale), kept as
   the pending half (W_PEND, at half scale), or taken as it is (W_CPY) */
#define W_NEG		1
#define W_BACK		2
#define W_STEREO	4
#define W_ADD		0
#define W_PEND		8
#define W_CPY		16
#define WQ9(v, wv)	MUL16((v), (wv))
#define ADD(p, v, wv)	sat16(((((wm_s32)(p)) << 10) + WQ9(v, wv) + 256) >> 9)
#define PEND(v, wv)	sat16((WQ9(v, wv) + 512) >> 10)
#define CPY(v)		sat16(((v) + 256) >> 9)
#if !defined(WMA_HOST) || defined(WMA_ASMMODEL)
/* WMA_dsp.asm */
extern void WMA_win(wm_s16 *o, const wm_s32 *y, wm_s16 ystep, wm_s16 n, const wm_u16 *w, wm_s16 mode);
#else
static void WMA_win(wm_s16 *o, const wm_s32 *y, wm_s16 ystep, wm_s16 n, const wm_u16 *w, wm_s16 mode)
{
	wm_s16	nch = (mode & W_STEREO) ? 2 : 1, dw = (mode & W_BACK) ? -1 : 1;
	for(; n > 0; n--, o += nch, y += ystep >> 1)
	{
		wm_s32 v = (mode & W_NEG) ? -*y : *y;
		if(mode & W_CPY) *o = CPY(v);
		else
		{
			*o = (mode & W_PEND) ? PEND(v, *w) : ADD(*o, v, *w);
			w += dw;
		}
	}
}
#endif

/* samples j0 .. j0 + n of the block's output (2 * B long, sign as FFmpeg's)
   from the half the transform leaves in y: [B/2 - 1 - m] = -a[m],
   [B/2 + m] = a[m], [3B/2 - 1 - m] = -b[m], [3B/2 + m] = -b[m];
   a = y[2m], b = y[2m + 1] */
static void win_part(wm_s16 *o, wm_s16 nch, const wm_s32 *y, wm_s16 bl, wm_s16 j0, wm_s16 n,
					 const wm_u16 *w, wm_s16 mode)
{
	wm_s16	n4 = bl >> 1;
	if(nch == 2) mode |= W_STEREO;
	while(n > 0)
	{
		wm_s16	at, step, end, k, neg;
		if(j0 < n4)				{ at = 2 * (n4 - 1 - j0); step = -4; end = n4; neg = W_NEG; }
		else if(j0 < bl)		{ at = 2 * (j0 - n4); step = 4; end = bl; neg = 0; }
		else if(j0 < bl + n4)	{ at = 2 * (bl + n4 - 1 - j0) + 1; step = -4; end = bl + n4; neg = W_NEG; }
		else					{ at = 2 * (j0 - bl - n4) + 1; step = 4; end = 2 * bl; neg = W_NEG; }
		k = end - j0;
		if(k > n) k = n;
		WMA_win(o, y + at, step, k, w, mode | neg);
		o += k * nch;
		if(!(mode & W_CPY)) w += (mode & W_BACK) ? -k : k;
		j0 += k;
		n -= k;
	}
}

static wm_s16 decode_block(WMAdec *d)
{
	wm_s16	n, v, a, bsize, ch, i, j;
	wm_s16	coef_nb_bits, total_gain, block_len;
	wm_s16	nb_coefs[2];
	wm_s16	nch = d->nch;

	if(d->use_var_block)
	{
		n = 0;		/* bits of nb_block_sizes - 1 */
		for(v = d->nb_block_sizes - 1; v > 0; v >>= 1) n++;
		if(d->reset_block_lengths)
		{
			d->reset_block_lengths = 0;
			v = gb(d, n);
			if(v >= d->nb_block_sizes) return -1;
			d->prev_bits = d->frame_len_bits - v;
			v = gb(d, n);
			if(v >= d->nb_block_sizes) return -1;
			d->block_bits = d->frame_len_bits - v;
		}
		else
		{
			d->prev_bits = d->block_bits;
			d->block_bits = d->next_bits;
		}
		v = gb(d, n);
		if(v >= d->nb_block_sizes) return -1;
		d->next_bits = d->frame_len_bits - v;
	}
	else
	{
		d->next_bits = d->prev_bits = d->block_bits = d->frame_len_bits;
	}
	if(d->frame_len_bits - d->block_bits >= d->nb_block_sizes) return -1;
	block_len = 1 << d->block_bits;
	if(d->block_pos + block_len > d->frame_len) return -1;

#ifdef WMA_TRACE
	if(getenv("WMATRACE")) fprintf(stderr, "blk pos=%d bits=%d prev=%d next=%d left=%ld\n", d->block_pos, d->block_bits, d->prev_bits, d->next_bits, (long)(d->bend - d->bp));
#endif
	if(nch == 2) d->ms_stereo = gb1(d);
	v = 0;
	for(ch = 0; ch < nch; ch++)
	{
		a = gb1(d);
		d->channel_coded[ch] = a;
		v |= a;
	}
	bsize = d->frame_len_bits - d->block_bits;

	if(v)
	{
		wm_s32	lg;
		/* total gain */
		total_gain = 1;
		for(;;)
		{
			a = gb(d, 7);
			if(d->err) return -1;
			total_gain += a;
			if(a != 127) break;
		}
#ifdef WMA_TRACE
		if(getenv("WMATRACE")) fprintf(stderr, " tg=%d ms=%d coded=%d%d\n", total_gain, d->ms_stereo, d->channel_coded[0], nch > 1 ? d->channel_coded[1] : 0);
#endif
		coef_nb_bits = total_gain < 15 ? 13 : total_gain < 32 ? 12 : total_gain < 40 ? 11 : total_gain < 45 ? 10 : 9;
		n = d->coefs_end[bsize] - d->coefs_start;
		for(ch = 0; ch < nch; ch++) nb_coefs[ch] = n;

		if(d->use_noise)
		{
			for(ch = 0; ch < nch; ch++)
			{
				if(!d->channel_coded[ch]) continue;
				for(i = 0; i < d->exponent_high_sizes[bsize]; i++)
				{
					a = gb1(d);
					d->high_band_coded[ch][i] = a;
					if(a) nb_coefs[ch] -= d->exponent_high_bands[bsize][i];
				}
			}
			for(ch = 0; ch < nch; ch++)
			{
				wm_s16 val = 0, first = 1;
				if(!d->channel_coded[ch]) continue;
				for(i = 0; i < d->exponent_high_sizes[bsize]; i++)
				{
					if(!d->high_band_coded[ch][i]) continue;
					if(first) { val = gb(d, 7) - 19; first = 0; }
					else
					{
						val += (wm_s16)huff(d, WMA_FT_HGAIN) - 18;
					}
					d->high_band_values[ch][i] = val;
				}
			}
		}

		/* exponents (may be kept from the last block in short blocks) */
		if(d->block_bits == d->frame_len_bits || gb1(d))
		{
			for(ch = 0; ch < nch; ch++)
			{
				if(!d->channel_coded[ch]) continue;
				if(d->use_exp_vlc) { if(!decode_exp_vlc(d, ch)) return -1; }
				else decode_exp_lsp(d, ch);
				d->exponents_bsize[ch] = bsize;
				d->exponents_init[ch] = 1;
			}
		}
		for(ch = 0; ch < nch; ch++)
			if(d->channel_coded[ch] && !d->exponents_init[ch]) return -1;
		if(d->err) return -1;

		/* the coefficients: run and level, put where they end up */
		for(ch = 0; ch < nch; ch++)
		{
			if(d->channel_coded[ch])
			{
				wm_s32 *	x = d->coefs[ch];
				wm_u16		tree = d->coef_tree[(ch == 1 && d->ms_stereo) ? 1 : 0];
				wm_s16 *	segend = d->segend, *segshift = d->segshift;
				wm_s16		nseg = 0, seg = 0, off, nb = nb_coefs[ch];
				/* coded stretches: the coefficients go to coefs_start + off,
				   moved on past the noise bands before them */
				if(d->use_noise)
				{
					wm_s16 in = d->high_band_start[bsize] - d->coefs_start, shift = d->coefs_start;
					segend[nseg] = in; segshift[nseg++] = shift;
					for(j = 0; j < d->exponent_high_sizes[bsize]; j++)
					{
						wm_s16 w = d->exponent_high_bands[bsize][j];
						if(d->high_band_coded[ch][j]) shift += w;
						else { in += w; segend[nseg] = in; segshift[nseg++] = shift; }
					}
				}
				else { segend[0] = nb; segshift[0] = d->coefs_start; nseg = 1; }
				segend[nseg] = 0x7fff; segshift[nseg] = 0;

				MEMSET(x, 0, block_len);
				for(off = 0; off < nb; off++)
				{
					wm_u16	e = 0, t, run, level;
					wm_s16	k;
					for(k = 0; k < 24; k++)
					{
						t = FAR(tree + 2 * e + gb1(d));
						if(t & 0x8000) break;
						e = t;
					}
					if(k == 24) return -1;
					t &= 0x7fff;
					run = FAR(tree + 2 * t);
					level = FAR(tree + 2 * t + 1);
					if(level)
						off += run;
					else if(run == 1)
						break;			/* end of block */
					else
					{					/* escape */
						level = gb(d, coef_nb_bits);
						off += gb(d, d->frame_len_bits);
					}
					if(d->err) return -1;
					if(off >= nb || off < 0) continue;	/* past the end: dropped */
					while(off >= segend[seg]) seg++;
					x[off + segshift[seg]] = gb1(d) ? ((wm_s32)level << 16) : -((wm_s32)level << 16);
				}
				if(d->err) return -1;
			}
			if(d->version == 1 && nch >= 2)
				d->bp += (8 - ((d->bp - d->org) & 7)) & 7;
		}

		/* the spectrum, Q9 */
		lg = LG_TEN20(total_gain) - ((wm_s32)(d->block_bits - 1) << 16) + (9L << 16) + LG_MDCT;
		if(d->version == 1) lg += (wm_s32)(d->block_bits - 1) << 15;
		for(ch = 0; ch < nch; ch++)
		{
			wm_s32 *	x = d->coefs[ch];
			wm_s16		esize = d->exponents_bsize[ch];
			if(!d->channel_coded[ch]) continue;
			if(d->use_noise)
			{
				wm_s16	n1 = d->exponent_high_sizes[bsize], last = 0, eb, k = 0;
				wm_pf *	pw = d->pw;
				/* very low: noise */
				recon(d, ch, x, d->coefs_start, bsize, esize, 0, lg, R_NOISE);
				k = d->coefs_start;
				/* the power of the noise bands */
				eb = (wm_s16)(((wm_s32)d->high_band_start[bsize] << bsize) >> esize);
				for(j = 0; j < n1; j++)
				{
					n = d->exponent_high_bands[bsize][j];
					if(d->high_band_coded[ch][j])
					{
						pw[j] = exp_power(d, ch, bsize, esize, eb, n);
						last = j;
					}
					eb += (wm_s16)(((wm_s32)n << bsize) >> esize);
				}
				/* main and high */
				eb = (wm_s16)(((wm_s32)d->coefs_start << bsize) >> esize);
				for(j = -1; j < n1; j++)
				{
					n = (j < 0) ? d->high_band_start[bsize] - d->coefs_start : d->exponent_high_bands[bsize][j];
					if(j >= 0 && d->high_band_coded[ch][j])
					{
						/* noise of the band's power */
						wm_pf	m1 = pf_sqrt(pf_div(pw[j], pw[last]));
						wm_s32	l1 = pf_log2(m1) + LG_TEN20(d->high_band_values[ch][j]) + d->noise_lg
									 - ((wm_s32)(d->block_bits - 1) << 16) + (9L << 16) + LG_MDCT;
						if(d->version == 1) l1 += (wm_s32)(d->block_bits - 1) << 15;
						if(m1.m == 0) l1 = -0x7fffffL;
						recon(d, ch, x + k, n, bsize, esize, eb, l1, R_NOISE);
						k += n;
					}
					else
					{
						recon(d, ch, x + k, n, bsize, esize, eb, lg, R_BOTH);
						k += n;
					}
					eb += (wm_s16)(((wm_s32)n << bsize) >> esize);
				}
				/* very high: noise at the last exponent */
				{
					wm_s16 o = (bsize >= esize) ? (1 << (bsize - esize)) : 1;
					if(k < block_len) recon(d, ch, x + k, block_len - k, 0, 15, eb - o, lg, R_NOISE);
				}
			}
			else
			{
				wm_s16 e0 = d->coefs_start;
				n = nb_coefs[ch];
				/* the decoded values sit at coefs_start + i; exponent i */
				recon(d, ch, x + e0, n, bsize, esize, 0, lg, R_COEF);
			}
		}

		if(d->ms_stereo && d->channel_coded[1])
		{
			wm_s32 *x0 = d->coefs[0], *x1 = d->coefs[1];
			if(!d->channel_coded[0])
			{
				MEMSET(x0, 0, block_len);
				d->channel_coded[0] = 1;
			}
			for(i = 0; i < block_len; i++)
			{
				wm_s32 p = x0[i], q = x1[i];
				x0[i] = p + q;
				x1[i] = p - q;
			}
		}
	}

	/* transform, window, add into the frame */
	{
		wm_s16	n4 = block_len >> 1, index = (d->frame_len >> 1) + d->block_pos - n4;
		for(ch = 0; ch < nch; ch++)
		{
			wm_s32 *	y;
			wm_s16 *	o;
			wm_s16		bl, nn, m;

			if(d->channel_coded[ch])
			{
				mdct_backward((ogg_int16_t)(2 * block_len), (ogg_int32_t *)d->coefs[ch]);
				y = d->coefs[ch];
			}
			else if(d->ms_stereo && ch == 1)
				y = d->coefs[0];		/* the left's output again (as FFmpeg) */
			else
			{
				MEMSET(d->coefs[ch], 0, block_len);
				y = d->coefs[ch];
			}

			o = d->fout + (wm_s32)index * nch + ch;

			/* left part */
			if(d->block_bits <= d->prev_bits)
				win_part(o, nch, y, block_len, 0, block_len, WMA_windows + WMA_windowAt[d->block_bits - 7], W_ADD);
			else
			{
				bl = 1 << d->prev_bits;
				nn = (block_len - bl) >> 1;
				win_part(o + nn * nch, nch, y, block_len, nn, bl, WMA_windows + WMA_windowAt[d->prev_bits - 7], W_ADD);
				win_part(o + (nn + bl) * nch, nch, y, block_len, nn + bl, nn, 0, W_CPY);
			}
			/* right part */
			o += (wm_s32)block_len * nch;
			if(d->block_bits <= d->next_bits)
				win_part(o, nch, y, block_len, block_len, block_len,
						 WMA_windows + WMA_windowAt[d->block_bits - 7] + block_len - 1, W_PEND | W_BACK);
			else
			{
				bl = 1 << d->next_bits;
				nn = (block_len - bl) >> 1;
				win_part(o, nch, y, block_len, block_len, nn, 0, W_CPY);
				win_part(o + nn * nch, nch, y, block_len, block_len + nn, bl,
						 WMA_windows + WMA_windowAt[d->next_bits - 7] + bl - 1, W_PEND | W_BACK);
				for(m = 0; m < nn; m++)
					o[(nn + bl + m) * nch] = 0;
			}
		}
	}

	d->block_pos += block_len;
	return d->block_pos >= d->frame_len ? 1 : 0;
}

/* one frame into out (interleaved stereo) */
static wm_s16 decode_frame(WMAdec *d, wm_s16 *out)
{
	wm_s16 r, i, fl = d->frame_len, nch = d->nch;
	d->block_pos = 0;
#ifdef WMA_TRACE
	if(getenv("WMATRACE")) fprintf(stderr, "FRAME\n");
#endif
	do {
		r = decode_block(d);
		if(r < 0 || d->err) break;
	} while(r == 0);
	if(nch == 2) MEMMOVE(out, d->fout, 2 * fl);
	else for(i = 0; i < fl; i++) out[2 * i] = out[2 * i + 1] = d->fout[i];
	MEMMOVE(d->fout, d->fout + (wm_s32)fl * nch, (wm_s32)fl * nch);
	if(d->quiet)
	{	/* the first frame after a seek: half of it has no block before it
		   to cancel the transform's aliasing (it can overshoot) */
		d->quiet = 0;
		MEMSET(out, 0, 2 * fl);
	}
	if(r < 0 || d->err) return 0;
	return 1;
}

/*== audio objects ==========================================================*/

#define HBITS(d)	(4 + 4 + (d)->byte_offset_bits + 3)	/* superframe header */

/* put the carry's bits that were under the object's header back */
static void carry_restore(WMAdec *d)
{
	wm_u16 i, h = HBITS(d);
	for(i = 0; i < h; i++) bit_put(d->buf, OBJBIT + i, bit_get(d->saved, i));
}

/* move the carry [carry_s, carry_e) to end at OBJBIT + header bits */
static void carry_park(WMAdec *d)
{
	wm_u32 c = d->carry_e - d->carry_s, end = OBJBIT + HBITS(d);
	if(c == 0 || c > end) { d->carry_s = d->carry_e = 0; return; }
	bit_move(d->buf, end - c, d->carry_s, c);
	d->carry_s = end - c;
	d->carry_e = end;
}

/* a unit (block_align bytes: one frame, or a superframe) of unit_len
   bytes is in buf at OBJBIT: plan its frames */
static void object_start(WMAdec *d)
{
	wm_u32	len = (wm_u32)d->unit_len * 8, clen = d->carry_e - d->carry_s;
	wm_u16	h = HBITS(d), bit_offset;
	wm_s16	nb;

	d->err = 0;
	d->bp = OBJBIT;
	d->bend = OBJBIT + len;
	d->org = OBJBIT;
	d->carried = 0;
	if(!d->use_bit_reservoir)
	{
		d->frames_left = 1;
		d->have_obj = 1;
		return;
	}
	gb(d, 4);
	nb = (wm_s16)gb(d, 4) - (clen == 0 ? 1 : 0);
#ifdef WMA_TRACE
	if(getenv("WMATRACE")) fprintf(stderr, "SF nb=%d last_len=%ld last_bo=%ld\n", nb, (long)((clen + 7) / 8), (long)((8 - (clen & 7)) & 7));
#endif
	if(nb <= 0)
	{
		if(nb == 0 && clen == 0 && d->resync && len > 16 && !d->err)
		{	/* after a seek: the frame that ends here began before it; the
			   carry is the next, from bit_offset (FFmpeg would take all of
			   the object and decode a frame without its start) */
			bit_offset = gb(d, d->byte_offset_bits + 3);
			if(d->err || OBJBIT + h + bit_offset > d->bend) { d->carry_s = d->carry_e = 0; return; }
			d->carry_s = OBJBIT + h + bit_offset;
			d->carry_e = d->bend;
			carry_park(d);
			d->resync = 0;
			return;
		}
		if(nb < 0 || len <= 16 || d->err) { d->carry_s = d->carry_e = 0; return; }
		/* no frame ends in this object: all of it (after the first byte)
		   goes on the carry */
		bit_move(d->buf, OBJBIT + h, OBJBIT + 8, len - 8);
		if(clen) carry_restore(d);
		else d->carry_s = OBJBIT + h;
		d->carry_e = OBJBIT + h + len - 8;
		carry_park(d);
		return;
	}
	bit_offset = gb(d, d->byte_offset_bits + 3);
	if(d->err || OBJBIT + h + bit_offset > d->bend) { d->carry_s = d->carry_e = 0; return; }
	d->next_bp = OBJBIT + h + bit_offset;
	d->frames_left = nb;
	d->have_obj = 1;
	if(clen)
	{	/* the first frame began in the last object: it reads on into this */
		carry_restore(d);
		d->bp = d->carry_s;
		d->org = d->carry_e;		/* whole bytes end there */
		d->carried = 1;
	}
	else
	{
		d->bp = d->next_bp;
		d->reset_block_lengths = 1;
	}
	d->resync = 0;
}

/* an object can hold several units: bring the next to OBJBIT */
static void unit_start(WMAdec *d)
{
	wm_u32 n = d->unit_end - d->unit_at;
	wm_s16 i;
	if(n > d->block_align) n = d->block_align;
	if(d->unit_at)
	{	/* (the units are byte aligned, OBJBIT is a word) */
		d->saved[0] = d->buf[d->objw];
		d->saved[1] = d->buf[d->objw + 1];
		bit_move(d->buf, OBJBIT, OBJBIT + d->unit_at * 8, n * 8);
		if(d->unit_at + n == d->unit_end)
			for(i = 0; i < 32; i++) bit_put(d->buf, OBJBIT + n * 8 + i, 0);
	}
	d->unit_len = (wm_u16)n;
	d->unit_at += n;
	object_start(d);
}

/* after the unit's frames: keep its tail for the next */
static void object_end(WMAdec *d)
{
	d->have_obj = 0;
	d->carry_s = d->carry_e = 0;
	if(!d->use_bit_reservoir || d->err || d->bp > d->bend) return;
	d->carry_s = d->bp;
	d->carry_e = d->bend;
	carry_park(d);
}

/*== ASF ====================================================================*/

enum { ST_HEAD, ST_HOBJ, ST_SKIP, ST_DATA, ST_PKT, ST_PAYLOAD, ST_COPY, ST_SUB, ST_END, ST_BAD };

static const wm_u16 g_header[8] = { 0x3026, 0xb275, 0x8e66, 0xcf11, 0xa6d9, 0x00aa, 0x0062, 0xce6c };
static const wm_u16 g_data[8]   = { 0x3626, 0xb275, 0x8e66, 0xcf11, 0xa6d9, 0x00aa, 0x0062, 0xce6c };
static const wm_u16 g_file[8]   = { 0xa1dc, 0xab8c, 0x47a9, 0xcf11, 0x8ee4, 0x00c0, 0x0c20, 0x5365 };
static const wm_u16 g_stream[8] = { 0x9107, 0xdcb7, 0xb7a9, 0xcf11, 0x8ee6, 0x00c0, 0x0c20, 0x5365 };
static const wm_u16 g_audio[8]  = { 0x409e, 0x69f8, 0x4d5b, 0xcf11, 0xa8fd, 0x0080, 0x5f5c, 0x442b };

typedef struct { const wm_u16 *w; wm_u32 at; } src_t;

static wm_u16 sb(const src_t *s, wm_u32 i)
{
	wm_u32 p = s->at + i;
	wm_u16 v = s->w[(wm_u16)(p >> 1)];
	return (p & 1) ? (v & 0xff) : (v >> 8);
}
static wm_u16 sw(const src_t *s, wm_u32 i) { return sb(s, i) | (sb(s, i + 1) << 8); }
static wm_u32 sl(const src_t *s, wm_u32 i) { return sw(s, i) | ((wm_u32)sw(s, i + 2) << 16); }
static wm_s16 sguid(const src_t *s, wm_u32 i, const wm_u16 *g)
{
	wm_s16 k;
	for(k = 0; k < 8; k++)
		if(((sb(s, i + 2 * k) << 8) | sb(s, i + 2 * k + 1)) != g[k]) return 0;
	return 1;
}
/* a value of length type t (0..3: 0, 1, 2, 4 bytes) at *p */
static wm_u32 slt(const src_t *s, wm_u32 *p, wm_s16 t)
{
	wm_u32 v = 0;
	if(t == 1) v = sb(s, *p), *p += 1;
	else if(t == 2) v = sw(s, *p), *p += 2;
	else if(t == 3) v = sl(s, *p), *p += 4;
	return v;
}

/* the object's byte at offset 'at' in buf */
static void obj_put(WMAdec *d, wm_u32 at, wm_u16 v)
{
	wm_u16 *p = &d->buf[d->objw + (wm_u16)(at >> 1)];
	if(at & 1) *p = (*p & 0xff00) | v;
	else *p = (*p & 0x00ff) | (v << 8);
}

void wma_reset(WMAdec *d)
{
	memset(d, 0, sizeof(WMAdec));
	d->st = ST_HEAD;
}

void wma_seek(WMAdec *d, wm_u32 pos)
{
	if(d->st < ST_PKT || d->st >= ST_END) return;
	d->pos = pos;
	d->st = ST_PKT;
	d->pkt_no = (pos - d->data_start) / d->packet_size;
	d->obj_size = d->obj_have = 0;
	d->unit_at = d->unit_end = 0;
	d->frames_left = 0;
	d->have_obj = 0;
	d->carry_s = d->carry_e = 0;
	d->reset_block_lengths = 1;
	d->carried = 0;
	d->resync = 1;
	d->quiet = 1;
	MEMSET(d->fout, 0, 2 * 2 * WMA_FRAME_MAX);
}

wm_s16 wma_decode(WMAdec *d, const wm_u16 *w, wm_u32 bytepos, wm_u32 avail,
				  wm_s16 *out, wm_u32 *used)
{
	src_t	s;
	wm_u32	got = 0;		/* bytes taken */
#define LEFT	(avail - got)
#define TAKE(n)	(got += (n), d->pos += (n), s.at += (n))

	s.w = w;
	s.at = bytepos;
	*used = 0;
	for(;;)
	{
		if(d->have_obj)
		{
			if(d->frames_left > 0)
			{
				wm_s16 ok;
				d->frames_left--;
				ok = decode_frame(d, out);
				if(d->carried)
				{	/* the carried frame is done: on in the object */
					d->carried = 0;
					d->bp = d->next_bp;
					d->org = OBJBIT;
					d->reset_block_lengths = 1;
				}
				if(!ok)
				{	/* broken: drop the object; the frame plays as it came out */
					d->frames_left = 0;
					d->err = 1;
				}
				if(d->frames_left == 0) object_end(d);
				*used = got;
				return WMA_OK;
			}
			object_end(d);
		}
		if(d->unit_at < d->unit_end)
		{
			unit_start(d);
			continue;
		}
		switch(d->st)
		{
		case ST_HEAD:
			if(LEFT < 30) goto nodata;
			if(!sguid(&s, 0, g_header)) { d->st = ST_BAD; break; }
			d->objend = d->pos + sl(&s, 16);
			TAKE(30);
			d->st = ST_HOBJ;
			break;

		case ST_HOBJ:
		{
			wm_u32 size;
			if(d->pos >= d->objend) { d->st = ST_DATA; break; }
			if(LEFT < 24) goto nodata;
			size = sl(&s, 16);
			if(size < 24 || sl(&s, 20)) { d->st = ST_BAD; break; }
			if((sguid(&s, 0, g_file) || sguid(&s, 0, g_stream)) && size <= 1024)
			{
				if(LEFT < size) goto nodata;
				if(sguid(&s, 0, g_file))
				{
					d->packets = sl(&s, 56);
					{
						/* play duration (100 ns, 64-bit) / 10^4 - preroll (ms) */
						wm_u32 lo = sl(&s, 64), hi = sl(&s, 68), q = 0, r = 0;
						wm_s16 b;
						for(b = 63; b >= 0; b--)
						{
							r = (r << 1) | ((b >= 32 ? hi >> (b - 32) : lo >> b) & 1);
							q <<= 1;
							if(r >= 10000) { r -= 10000; q |= 1; }
						}
						{	/* less the preroll (a broken file may have more) */
							wm_u32 pre = sl(&s, 80);
							d->duration_ms = q > pre ? q - pre : 0;
						}
					}
					d->packet_size = sl(&s, 92);
				}
				else if(sguid(&s, 24, g_audio) && d->stream == 0)
				{
					wm_u16 tag = sw(&s, 78), cb;
					if(tag == 0x160 || tag == 0x161)
					{
						d->stream = sw(&s, 72) & 0x7f;
						d->version = tag - 0x15f;
						d->nch = sw(&s, 80);
						d->rate = sl(&s, 82);
						d->bitrate = sl(&s, 86) * 8;
						d->block_align = sw(&s, 90);
						cb = sw(&s, 94);
						d->flags2 = 0;
						if(d->version == 1 && cb >= 4) d->flags2 = sw(&s, 96 + 2);
						if(d->version == 2 && cb >= 6) d->flags2 = sw(&s, 96 + 4);
					}
				}
				TAKE(size);
			}
			else
			{
				d->skip = size;
				d->st = ST_SKIP;
				d->ret = ST_HOBJ;
			}
			break;
		}

		case ST_SKIP:
		{
			wm_u32 n = d->skip;
			if(n > LEFT) n = LEFT;
			TAKE(n);
			d->skip -= n;
			if(d->skip) goto nodata;
			d->st = d->ret;
			break;
		}

		case ST_DATA:
			if(LEFT < 50) goto nodata;
			if(!sguid(&s, 0, g_data))
			{	/* some other object: skip it */
				d->skip = sl(&s, 16);
				if(d->skip < 24 || sl(&s, 20)) { d->st = ST_BAD; break; }
				d->objend = d->pos + d->skip;
				d->st = ST_SKIP;
				d->ret = ST_DATA;
				break;
			}
			if(d->stream == 0 || d->packet_size < 32 || d->block_align == 0 ||
			   d->block_align > 2U * WMA_OBJ_W || !codec_init(d))
			{
				d->st = ST_BAD;
				break;
			}
			/* objects get a unit (at least 4 KB, they may hold several),
			   the carry the rest: a frame can span several units */
			d->objw = WMA_BUF_W - 4 - (d->block_align > 4096 ? (wm_u16)((d->block_align + 1) >> 1) : 2048);
			if(d->packets == 0) d->packets = sl(&s, 40);
			TAKE(50);
			d->data_start = d->pos;
			d->pkt_no = 0;
			d->st = ST_PKT;
			break;

		case ST_PKT:
		{
			wm_u32	p = 0, plen, pad;
			wm_u16	b, lt;
			if(d->packets && d->pkt_no >= d->packets) { d->st = ST_END; break; }
			if(LEFT < 40) goto nodata;
			d->pkt_start = d->pos;
			b = sb(&s, p++);
			if(b & 0x80) { p += b & 0x0f; b = sb(&s, p++); }
			lt = b;
			d->prop = sb(&s, p++);
			plen = slt(&s, &p, (lt >> 5) & 3);
			slt(&s, &p, (lt >> 1) & 3);			/* sequence */
			pad = slt(&s, &p, (lt >> 3) & 3);
			p += 6;									/* send time, duration */
			if(plen && plen < d->packet_size) pad += d->packet_size - plen;
			d->pad = pad;
			if(lt & 1)
			{
				b = sb(&s, p++);
				d->pl_left = b & 0x3f;
				d->pl_lentype = b >> 6;
			}
			else { d->pl_left = 1; d->pl_lentype = -1; }
			if(p + d->pad > d->packet_size) { d->pl_left = 0; }
			TAKE(p);
			d->st = ST_PAYLOAD;
			break;
		}

		case ST_PAYLOAD:
		{
			wm_u32	p = 0, mo, off, rl, len, osize = 0, end;
			wm_u16	sn;
			if(d->pl_left <= 0)
			{	/* to the next packet */
				d->pkt_no++;
				end = d->pkt_start + d->packet_size;
				d->skip = end > d->pos ? end - d->pos : 0;
				d->ret = ST_PKT;
				d->st = ST_SKIP;
				break;
			}
			if(LEFT < 24) goto nodata;
			sn = sb(&s, p++);
			mo = slt(&s, &p, (d->prop >> 4) & 3);
			off = slt(&s, &p, (d->prop >> 2) & 3);
			rl = slt(&s, &p, d->prop & 3);
			if(p + rl + 4 > LEFT)
			{
				if(LEFT >= 512) { d->pl_left = 0; break; }	/* broken */
				goto nodata;
			}
			if(rl >= 8) osize = sl(&s, p);
			p += rl;
			if(d->pl_lentype >= 0) len = slt(&s, &p, d->pl_lentype);
			else
			{
				end = d->pkt_start + d->packet_size - d->pad;
				len = (end > d->pos + p) ? end - (d->pos + p) : 0;
			}
			if(d->pos + p + len > d->pkt_start + d->packet_size)
			{	/* broken: to the next packet */
				TAKE(p);
				d->pl_left = 0;
				break;
			}
			TAKE(p);
			d->pl_left--;
			d->copy_mine = (sn & 0x7f) == d->stream;
			if(rl == 1)
			{	/* compressed: sub-payloads, each a whole object */
				d->subpl = 1;
				d->skip = len;		/* bytes of the payload left */
				d->st = ST_SUB;
				break;
			}
			d->subpl = 0;
			if(d->copy_mine)
			{
				if(off == 0)
				{	/* a new object */
					d->obj_size = osize ? osize : len;
					d->obj_have = 0;
					d->obj_no = (wm_s16)mo;
					if(d->obj_size > 2UL * (WMA_BUF_W - 4 - d->objw)) d->obj_size = 0;
				}
				if(d->obj_size == 0 || off != d->obj_have || (wm_s16)mo != d->obj_no || off + len > d->obj_size)
				{
					d->obj_size = 0;
					d->copy_mine = 0;
				}
			}
			d->copy_left = len;
			d->copy_at = off;
			d->st = ST_COPY;
			break;
		}

		case ST_SUB:
		{
			wm_u16 n;
			if(d->skip == 0) { d->st = ST_PAYLOAD; break; }
			if(LEFT < 1) goto nodata;
			n = sb(&s, 0);
			TAKE(1);
			d->skip--;
			if(n > d->skip) n = (wm_u16)d->skip;
			d->skip -= n;
			if(d->copy_mine)
			{
				d->obj_size = n;
				d->obj_have = 0;
			}
			d->copy_left = n;
			d->copy_at = 0;
			d->st = ST_COPY;
			break;
		}

		case ST_COPY:
		{
			wm_u32 n = d->copy_left, i;
			if(n > LEFT) n = LEFT;
			if(d->copy_mine && n)
			{
				if(d->copy_at == 0)
				{	/* the object's first bytes go over the carry's last bits */
					d->saved[0] = d->buf[d->objw];
					d->saved[1] = d->buf[d->objw + 1];
				}
				for(i = 0; i < n; i++) obj_put(d, d->copy_at + i, sb(&s, i));
				d->copy_at += n;
			}
			TAKE(n);
			d->copy_left -= n;
			if(d->copy_left) goto nodata;
			d->st = d->subpl ? ST_SUB : ST_PAYLOAD;
			if(d->copy_mine)
			{
				d->obj_have = d->copy_at;
				if(d->obj_have == d->obj_size && d->obj_size)
				{
					/* zeros after the object for the bit reader */
					wm_u16 k = d->objw + (wm_u16)((d->obj_size + 1) >> 1);
					if(d->obj_size & 1) d->buf[k - 1] &= 0xff00;
					d->buf[k] = d->buf[k + 1] = 0;
					d->unit_at = 0;
					d->unit_end = d->obj_size;
					d->obj_size = d->obj_have = 0;
				}
			}
			break;
		}

		case ST_END:
			*used = got;
			return WMA_END;

		default:
			*used = got;
			return WMA_BADFILE;
		}
	}
nodata:
	*used = got;
	return WMA_NODATA;
}
