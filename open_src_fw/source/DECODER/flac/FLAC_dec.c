/*****************************************************************************
 * FLAC_dec.c -- bobris: small FLAC decoder for the Neuros (TMS320C54x).
 * See FLAC_dec.h. Format reference: https://xiph.org/flac/format.html
 *****************************************************************************/
#include "FLAC_dec.h"

/*-- bit reader -------------------------------------------------------------*/
/* Bits are numbered from the start of the word array, MSB first. */
typedef struct
{
	const fl_u16 *	w;
	fl_u32			pos;		/* bit position */
	fl_u32			end;		/* first bit past the available data */
} BR;

/* Up to 16 bits from pos, without moving. */
static fl_u32 br_peek16(const BR *b)
{
	fl_u32	i = b->pos >> 4;
	fl_u16	s = (fl_u16)(b->pos & 15);
	fl_u32	v = ((fl_u32)b->w[i] << 16) | (fl_u32)b->w[i + 1];
	return (v >> (16 - s)) & 0xFFFFUL;
}

/* n = 0..16 bits */
static fl_u32 br_get(BR *b, fl_u16 n)
{
	fl_u32 v;
	if(n == 0) return 0;
	v = br_peek16(b) >> (16 - n);
	b->pos += n;
	return v;
}

/* n = 0..32 bits */
static fl_u32 br_getLong(BR *b, fl_u16 n)
{
	fl_u32 v;
	if(n <= 16) return br_get(b, n);
	v = br_get(b, (fl_u16)(n - 16)) << 16;
	return v | br_get(b, 16);
}

/* n = 1..32 bits, two's complement */
static fl_s32 br_getSigned(BR *b, fl_u16 n)
{
	fl_u32 v = br_getLong(b, n);
	if(n < 32 && (v & (1UL << (n - 1)))) v |= ~((1UL << n) - 1);
	return (fl_s32)v;
}

/* leading zeros of an 8-bit value (8 for 0); built by FLAC_init (no .const) */
static fl_u16 clz8[256];

/* Count zero bits up to and including the terminating 1. Returns the count
 * of zeros, or 0xFFFFFFFF if the data runs out. */
static fl_u32 br_unary(BR *b)
{
	fl_u32 q = 0;
	for(;;)
	{
		fl_u32 v = br_peek16(b);
		if(v)
		{
			fl_u16 z = (v & 0xFF00UL) ? clz8[(fl_u16)(v >> 8)] : (fl_u16)(8 + clz8[(fl_u16)v]);
			b->pos += (fl_u32)z + 1;
			return q + z;
		}
		q += 16;
		b->pos += 16;
		if(b->pos > b->end) return 0xFFFFFFFFUL;
	}
}

static void br_alignByte(BR *b)
{
	b->pos = (b->pos + 7) & ~7UL;
}

static fl_u16 br_byteAt(const fl_u16 *w, fl_u32 byte)
{
	fl_u16 x = w[byte >> 1];
	return (byte & 1) ? (fl_u16)(x & 0xFF) : (fl_u16)(x >> 8);
}

/*-- CRCs -------------------------------------------------------------------*/
static fl_u16 crc8(const fl_u16 *w, fl_u32 from, fl_u32 len)
{
	fl_u16 c = 0;
	fl_u16 k;
	while(len--)
	{
		c ^= br_byteAt(w, from++);
		for(k = 0; k < 8; k++)
			c = (c & 0x80) ? (fl_u16)(((c << 1) ^ 0x07) & 0xFF) : (fl_u16)((c << 1) & 0xFF);
	}
	return c;
}

static fl_u16 crc16tab[256];

void FLAC_init(FLAC_Dec *d)
{
	fl_u16 i, k, r;
	for(i = 0; i < 256; i++)
	{
		r = (fl_u16)(i << 8);
		for(k = 0; k < 8; k++) r = (r & 0x8000) ? (fl_u16)((r << 1) ^ 0x8005) : (fl_u16)(r << 1);
		crc16tab[i] = (fl_u16)(r & 0xFFFF);
		for(k = 0; k < 8 && !((i << k) & 0x80); k++) ;
		clz8[i] = k;
	}
	d->info.sampleRate = 0;
	d->info.channels = 0;
	d->info.bps = 0;
	d->info.maxBlock = 0;
}

static fl_u16 crc16(const fl_u16 *w, fl_u32 from, fl_u32 len)
{
	fl_u16 c = 0;
	/* whole words where possible */
	if((from & 1) && len)
	{
		c = (fl_u16)((c << 8) ^ crc16tab[((c >> 8) ^ br_byteAt(w, from)) & 0xFF]);
		from++; len--;
	}
	while(len >= 2)
	{
		fl_u16 x = w[from >> 1];
		c = (fl_u16)((c << 8) ^ crc16tab[((c >> 8) ^ (x >> 8)) & 0xFF]);
		c = (fl_u16)((c << 8) ^ crc16tab[((c >> 8) ^ (x & 0xFF)) & 0xFF]);
		from += 2; len -= 2;
	}
	if(len) c = (fl_u16)((c << 8) ^ crc16tab[((c >> 8) ^ br_byteAt(w, from)) & 0xFF]);
	return c;
}

/*-- metadata ---------------------------------------------------------------*/
int FLAC_isMarker(const fl_u16 *w, fl_u32 byteOfs, fl_u32 availBytes)
{
	if(availBytes < byteOfs + 4) return 0;
	return br_byteAt(w, byteOfs) == 'f' && br_byteAt(w, byteOfs + 1) == 'L' &&
		   br_byteAt(w, byteOfs + 2) == 'a' && br_byteAt(w, byteOfs + 3) == 'C';
}

int FLAC_readMeta(FLAC_Dec *d, const fl_u16 *w, fl_u32 byteOfs, fl_u32 availBytes, fl_u32 *consume)
{
	BR		b;
	fl_u16	last, type, i;
	fl_u32	len;

	if(availBytes < byteOfs + 4) return FLAC_NEED_MORE;
	b.w = w; b.pos = byteOfs * 8; b.end = availBytes * 8;
	last = (fl_u16)br_get(&b, 1);
	type = (fl_u16)br_get(&b, 7);
	len  = br_getLong(&b, 24);
	*consume = 4 + len;
	if(type == 127) return FLAC_ERROR;
	if(type == 0)
	{
		FLAC_Info *f = &d->info;
		if(len < 34) return FLAC_ERROR;
		if(availBytes < byteOfs + 4 + 34) return FLAC_NEED_MORE;
		f->minBlock   = (fl_u16)br_get(&b, 16);
		f->maxBlock   = (fl_u16)br_get(&b, 16);
		f->minFrame   = br_getLong(&b, 24);
		f->maxFrame   = br_getLong(&b, 24);
		f->sampleRate = br_getLong(&b, 20);
		f->channels   = (fl_u16)(br_get(&b, 3) + 1);
		f->bps        = (fl_u16)(br_get(&b, 5) + 1);
		br_get(&b, 4);							/* high 4 bits of the sample count */
		f->totalSamples = br_getLong(&b, 32);
		for(i = 0; i < 8; i++) f->md5[i] = (fl_u16)br_get(&b, 16);
		if(f->channels > FLAC_MAXCH || f->maxBlock > FLAC_MAXBLOCK ||
		   f->bps < 4 || f->bps > 24 || f->sampleRate == 0)
			return FLAC_UNSUPPORTED;
	}
	return last ? FLAC_LAST : FLAC_OK;
}

/*-- frame header -----------------------------------------------------------*/
/* sample rate and size codes (switches instead of tables: no .const) */
static fl_u32 rateOf(fl_u16 c)
{
	switch(c)
	{
		case 1:  return 88200UL;
		case 2:  return 176400UL;
		case 3:  return 192000UL;
		case 4:  return 8000UL;
		case 5:  return 16000UL;
		case 6:  return 22050UL;
		case 7:  return 24000UL;
		case 8:  return 32000UL;
		case 9:  return 44100UL;
		case 10: return 48000UL;
		case 11: return 96000UL;
	}
	return 0;
}

static fl_u16 bpsOf(fl_u16 c)
{
	switch(c)
	{
		case 1: return 8;
		case 2: return 12;
		case 4: return 16;
		case 5: return 20;
		case 6: return 24;
	}
	return 0;
}

/* Parse the frame header at b (byte aligned). Returns FLAC_OK and fills d,
 * or FLAC_ERROR / FLAC_NEED_MORE. Checks the CRC-8. */
static int readFrameHeader(FLAC_Dec *d, BR *b)
{
	fl_u32	start = b->pos >> 3;
	fl_u16	bsCode, srCode, chCode, ssCode, x, n;
	fl_u32	num;

	if(b->pos + 32 > b->end) return FLAC_NEED_MORE;
	if(br_get(b, 15) != 0x7FFC) return FLAC_ERROR;		/* sync + reserved 0 */
	d->blockingVariable = (fl_u16)br_get(b, 1);
	bsCode = (fl_u16)br_get(b, 4);
	srCode = (fl_u16)br_get(b, 4);
	chCode = (fl_u16)br_get(b, 4);
	ssCode = (fl_u16)br_get(b, 3);
	if(br_get(b, 1)) return FLAC_ERROR;
	if(bsCode == 0 || srCode == 15 || chCode > 10 || ssCode == 3 || ssCode == 7) return FLAC_ERROR;

	/* UTF-8 style coded number */
	x = (fl_u16)br_get(b, 8);
	if(!(x & 0x80)) { num = x; n = 0; }
	else if((x & 0xE0) == 0xC0) { num = x & 0x1F; n = 1; }
	else if((x & 0xF0) == 0xE0) { num = x & 0x0F; n = 2; }
	else if((x & 0xF8) == 0xF0) { num = x & 0x07; n = 3; }
	else if((x & 0xFC) == 0xF8) { num = x & 0x03; n = 4; }
	else if((x & 0xFE) == 0xFC) { num = x & 0x01; n = 5; }
	else if(x == 0xFE)          { num = 0;        n = 6; }
	else return FLAC_ERROR;
	while(n--)
	{
		x = (fl_u16)br_get(b, 8);
		if((x & 0xC0) != 0x80) return FLAC_ERROR;
		num = (num << 6) | (x & 0x3F);
	}
	d->frameNumber = num;

	if(bsCode == 1) d->blockSize = 192;
	else if(bsCode <= 5) d->blockSize = (fl_u16)(576U << (bsCode - 2));
	else if(bsCode == 6) d->blockSize = (fl_u16)(br_get(b, 8) + 1);
	else if(bsCode == 7) d->blockSize = (fl_u16)(br_get(b, 16) + 1);
	else d->blockSize = (fl_u16)(256U << (bsCode - 8));

	if(srCode == 0) d->sampleRate = d->info.sampleRate;
	else if(srCode < 12) d->sampleRate = rateOf(srCode);
	else if(srCode == 12) d->sampleRate = br_get(b, 8) * 1000UL;
	else if(srCode == 13) d->sampleRate = br_get(b, 16);
	else d->sampleRate = br_get(b, 16) * 10UL;

	d->channels = (chCode < 8) ? (fl_u16)(chCode + 1) : 2;
	d->bps = ssCode ? bpsOf(ssCode) : d->info.bps;

	if(b->pos + 8 > b->end) return FLAC_NEED_MORE;
	x = (fl_u16)br_get(b, 8);
	if(x != crc8(b->w, start, (b->pos >> 3) - 1 - start)) return FLAC_ERROR;
	return FLAC_OK;
}

fl_u32 FLAC_findSync(FLAC_Dec *d, const fl_u16 *w, fl_u32 byteOfs, fl_u32 availBytes)
{
	BR b;
	b.w = w; b.end = availBytes * 8;
	while(byteOfs + 16 <= availBytes)
	{
		if(br_byteAt(w, byteOfs) == 0xFF && (br_byteAt(w, byteOfs + 1) & 0xFE) == 0xF8)
		{
			fl_u16 saveBs = d->blockSize;
			b.pos = byteOfs * 8;
			if(readFrameHeader(d, &b) == FLAC_OK) return byteOfs;
			d->blockSize = saveBs;
		}
		byteOfs++;
	}
	return availBytes;
}

/*-- subframes --------------------------------------------------------------*/
/* 16 bits starting at bit pos, using 16-bit operations only (the C54x
 * compiler inlines those; 32-bit variable shifts are library calls). */
#define PEEK16(w, pos, out) \
	{ fl_u32 wi_ = (pos) >> 4; fl_u16 s_ = (fl_u16)((fl_u16)(pos) & 15); \
	  (out) = s_ ? (fl_u16)(((fl_u16)((w)[wi_] << s_)) | (fl_u16)((w)[wi_ + 1] >> (16 - s_))) : (fl_u16)(w)[wi_]; }

static int readResidual(BR *b, fl_s32 *out, fl_u16 blockSize, fl_u16 order)
{
	fl_u16	method = (fl_u16)br_get(b, 2);
	fl_u16	porder, pbits, esc, k, p, parts, n, i;

	if(method > 1) return FLAC_ERROR;
	pbits = method ? 5 : 4;
	esc   = method ? 31 : 15;
	porder = (fl_u16)br_get(b, 4);
	if(porder > 15) return FLAC_ERROR;
	parts = (fl_u16)(1U << porder);
	if((blockSize >> porder) < order || (blockSize & (parts - 1))) return FLAC_ERROR;

	out += order;
	for(p = 0; p < parts; p++)
	{
		n = (fl_u16)(blockSize >> porder);
		if(p == 0) n -= order;
		k = (fl_u16)br_get(b, pbits);
		if(k == esc)
		{
			fl_u16 raw = (fl_u16)br_get(b, 5);
			for(i = 0; i < n; i++)
			{
				*out++ = raw ? br_getSigned(b, raw) : 0;
				if(b->pos > b->end) return FLAC_NEED_MORE;
			}
		}
		else
		{
			const fl_u16 *	w = b->w;
			fl_u32			pos = b->pos, end = b->end;
			fl_u16			lim = (k < 16) ? (fl_u16)(0xFFFFU >> k) : 0;	/* largest q for a 16-bit value */

			for(i = 0; i < n; i++)
			{
				fl_u16	q = 0, win, z, r = 0;

				for(;;)				/* unary part */
				{
					PEEK16(w, pos, win);
					if(win) break;
					q += 16;
					pos += 16;
					if(pos > end) return FLAC_NEED_MORE;
				}
				z = (win & 0xFF00U) ? clz8[win >> 8] : (fl_u16)(8 + clz8[win & 0xFF]);
				q += z;
				pos += (fl_u32)z + 1;
				if(k)
				{
					if(k <= 16)
					{
						PEEK16(w, pos, win);
						r = (fl_u16)(win >> (16 - k));
						pos += k;
					}
					else
					{
						b->pos = pos;
						{
							fl_u32 v = ((fl_u32)q << k) | br_getLong(b, k);
							pos = b->pos;
							*out++ = (fl_s32)(v >> 1) ^ -(fl_s32)(v & 1);
						}
						if(pos > end) return FLAC_NEED_MORE;
						continue;
					}
				}
				if(q <= lim)		/* the usual case: value fits 16 bits */
				{
					fl_u16 v = (fl_u16)((fl_u16)(q << k) | r);
					*out++ = (fl_s32)(v >> 1) ^ -(fl_s32)(v & 1);
				}
				else
				{
					fl_u32 v = ((fl_u32)q << k) | r;
					*out++ = (fl_s32)(v >> 1) ^ -(fl_s32)(v & 1);
				}
				/* stop at the end of the data, not thousands of words later */
				if(pos > end) return FLAC_NEED_MORE;
			}
			b->pos = pos;
		}
		if(b->pos > b->end) return FLAC_NEED_MORE;
	}
	return FLAC_OK;
}

/* LPC history as two 15-bit halves (x = hi * 32768 + lo, 0 <= lo < 32768) so
 * the prediction is two 16 x 16 multiply-accumulate loops, which the C54x
 * compiler turns into single-cycle MACs. The sum is taken modulo 2^32, which
 * is exact whenever the real sum fits 32 bits (checked by the caller). */
#define FLW		256
static fl_s16 hlo[FLW + 32], hhi[FLW + 32];

/* (sum c[i] * x[-i]) >> shift with x = hi * 32768 + lo, exact. On the
 * player in assembly (FLAC_lpc.asm: 40-bit accumulator, single-cycle MACs);
 * the PC test build (-DFLAC_HOST, tools/flactest) uses this C version. */
#ifdef FLAC_HOST
static fl_s32 FLAC_lpc40(const fl_s16 *c, const fl_s16 *lo, const fl_s16 *hi, fl_u16 order, fl_u16 shift)
{
	long long	s = 0;
	fl_u16		i;
	for(i = 0; i < order; i++)
		s += (long long)c[i] * hi[-(int)i] * 32768 + (long long)c[i] * lo[-(int)i];
	return (fl_s32)(s >> shift);
}
#else
extern fl_s32 FLAC_lpc40(const fl_s16 *c, const fl_s16 *lo, const fl_s16 *hi, fl_u16 order, fl_u16 shift);
#endif

static fl_u32 mac16(const fl_s16 *c, const fl_s16 *x, fl_u16 n)
{
	fl_u32	acc = 0;
	fl_s16	i;
	for(i = 0; i < (fl_s16)n; i++) acc += (fl_u32)((fl_s32)c[i] * x[-i]);
	return acc;
}

static fl_u16 ilog2(fl_u16 x)
{
	fl_u16 n = 0;
	while(x >>= 1) n++;
	return n;
}

static int readSubframe(BR *b, fl_s32 *x, fl_u16 blockSize, fl_u16 bps)
{
	fl_u16	type, wasted = 0, order, i, jj;
	fl_u32	j;
	int		r;

	if(br_get(b, 1)) return FLAC_ERROR;
	type = (fl_u16)br_get(b, 6);
	if(br_get(b, 1))
	{
		fl_u32 k = br_unary(b);
		if(k == 0xFFFFFFFFUL || k + 1 >= bps) return FLAC_ERROR;
		wasted = (fl_u16)(k + 1);
		bps -= wasted;
	}

	if(type == 0)					/* CONSTANT */
	{
		fl_s32 v = br_getSigned(b, bps);
		for(j = 0; j < blockSize; j++) x[j] = v;
	}
	else if(type == 1)				/* VERBATIM */
	{
		for(j = 0; j < blockSize; j++)
		{
			x[j] = br_getSigned(b, bps);
			if(b->pos > b->end) return FLAC_NEED_MORE;
		}
	}
	else if(type >= 8 && type <= 12)	/* FIXED */
	{
		order = (fl_u16)(type - 8);
		if(order > blockSize) return FLAC_ERROR;
		for(i = 0; i < order; i++) x[i] = br_getSigned(b, bps);
		r = readResidual(b, x, blockSize, order);
		if(r != FLAC_OK) return r;
		switch(order)
		{
			case 1: for(jj = 1; jj < blockSize; jj++) x[jj] += x[jj-1]; break;
			case 2: for(jj = 2; jj < blockSize; jj++) x[jj] += (x[jj-1] << 1) - x[jj-2]; break;
			case 3: for(jj = 3; jj < blockSize; jj++)
					{
						fl_s32 d = x[jj-1] - x[jj-2];
						x[jj] += (d << 1) + d + x[jj-3];
					}
					break;
			case 4: for(jj = 4; jj < blockSize; jj++)
					{
						fl_s32 t = x[jj-2];
						x[jj] += ((x[jj-1] + x[jj-3]) << 2) - ((t << 2) + (t << 1)) - x[jj-4];
					}
					break;
		}
	}
	else if(type >= 32)				/* LPC */
	{
		fl_s16	coef[32];
		fl_u16	prec;
		fl_s16	shift;
		fl_u16	ok;

		order = (fl_u16)(type - 31);
		if(order > blockSize) return FLAC_ERROR;
		for(i = 0; i < order; i++) x[i] = br_getSigned(b, bps);
		prec = (fl_u16)(br_get(b, 4) + 1);
		if(prec == 16) return FLAC_ERROR;
		shift = (fl_s16)br_getSigned(b, 5);
		if(shift < 0) return FLAC_ERROR;
		for(i = 0; i < order; i++) coef[i] = (fl_s16)br_getSigned(b, prec);
		r = readResidual(b, x, blockSize, order);
		if(r != FLAC_OK) return r;

		/* 32 bits suffice when |sum| <= sum|coef| * 2^(bps-1) < 2^31. The
		** coefficient sum is usually far below order * 2^(prec-1), so this
		** keeps e.g. a 17-bit side channel with 12-13 bit coefficients off
		** the slow wide path. (Not dependent on the samples, so exact.) */
		ok = (bps <= 30);
		if(ok && (fl_u16)(bps + prec + ilog2(order)) > 32)
		{
			fl_u16 lim = (bps > 16) ? (fl_u16)(1U << (32 - bps)) : 0xFFFFU, cs = 0;
			if(bps > 30) ok = 0;
			for(i = 0; ok && i < order; i++)
			{
				fl_u16 a = (fl_u16)(coef[i] < 0 ? -coef[i] : coef[i]);
				if(a >= lim - cs) ok = 0;
				else cs += a;
			}
		}
		if(ok || bps <= 17)
		{
			fl_u16 wp;
			for(wp = 0; wp < order; wp++)
			{
				hlo[wp] = (fl_s16)(x[wp] & 0x7FFFL);
				hhi[wp] = (fl_s16)(x[wp] >> 15);
			}
			for(jj = order; jj < blockSize; jj++)
			{
				fl_s32 v;
				if(bps <= 17)		/* exact 40-bit sum (FLAC_lpc.asm): all 16-bit audio */
					v = x[jj] + FLAC_lpc40(coef, &hlo[wp - 1], &hhi[wp - 1], order, (fl_u16)shift);
				else
				{
					fl_u32 sum = mac16(coef, &hlo[wp - 1], order) + (mac16(coef, &hhi[wp - 1], order) << 15);
					v = x[jj] + (((fl_s32)sum) >> shift);
				}
				x[jj] = v;
				if(wp == FLW + 32)
				{
					for(i = 0; i < order; i++) { hlo[i] = hlo[wp - order + i]; hhi[i] = hhi[wp - order + i]; }
					wp = order;
				}
				hlo[wp] = (fl_s16)(v & 0x7FFFL);
				hhi[wp] = (fl_s16)(v >> 15);
				wp++;
			}
		}
		else
		{
			/* 48-bit sum as hi * 65536 + lo, 0 <= lo < 65536 */
			for(j = order; j < blockSize; j++)
			{
				fl_s32 hi = 0, lo = 0, pred;
				const fl_s32 *h = &x[j - 1];
				for(i = 0; i < order; i++)
				{
					fl_s32 v = h[-(fl_s32)i];
					hi += (fl_s32)coef[i] * (v >> 16);
					lo += (fl_s32)coef[i] * (fl_s32)(v & 0xFFFFL);
					hi += lo >> 16;
					lo &= 0xFFFFL;
				}
				if(shift <= 16) pred = (hi << (16 - shift)) + (lo >> shift);
				else pred = hi >> (shift - 16);
				x[j] += pred;
			}
		}
	}
	else return FLAC_ERROR;

	if(wasted) for(j = 0; j < blockSize; j++) x[j] <<= wasted;
	return FLAC_OK;
}

/*-- frame ------------------------------------------------------------------*/
int FLAC_decodeFrame(FLAC_Dec *d, const fl_u16 *w, fl_u32 byteOfs, fl_u32 availBytes,
					 fl_s16 *outL, fl_s16 *outR, fl_u32 *consumed)
{
	BR		b;
	int		r;
	fl_u16	ch, chCode, bs, sh;
	fl_u16	j;
	fl_u32	start = byteOfs, endByte;
	fl_s32	*L = d->buf[0], *R = d->buf[1];

	b.w = w; b.pos = byteOfs * 8; b.end = availBytes * 8;
	r = readFrameHeader(d, &b);
	if(r != FLAC_OK) return r;
	if(d->blockSize > FLAC_MAXBLOCK || d->bps == 0 || d->bps > 24) return FLAC_UNSUPPORTED;
	chCode = (fl_u16)((br_byteAt(w, start + 3) >> 4) & 0xF);
	if(chCode >= 2 && chCode < 8) return FLAC_UNSUPPORTED;
	bs = d->blockSize;

	for(ch = 0; ch < d->channels; ch++)
	{
		fl_u16 sbps = d->bps;
		if((chCode == 8 && ch == 1) || (chCode == 9 && ch == 0) || (chCode == 10 && ch == 1)) sbps++;
		r = readSubframe(&b, d->buf[ch], bs, sbps);
		if(r != FLAC_OK) return r;
		if(b.pos > b.end) return FLAC_NEED_MORE;
	}
	br_alignByte(&b);
	if(b.pos + 16 > b.end) return FLAC_NEED_MORE;
	endByte = b.pos >> 3;
	if(br_get(&b, 16) != crc16(w, start, endByte - start)) return FLAC_ERROR;
	*consumed = endByte + 2 - start;

	switch(chCode)
	{
		case 8:  for(j = 0; j < bs; j++) R[j] = L[j] - R[j]; break;			/* left/side */
		case 9:  for(j = 0; j < bs; j++) L[j] += R[j]; break;				/* side/right */
		case 10: for(j = 0; j < bs; j++)									/* mid/side */
				 {
					 fl_s32 m = (L[j] << 1) | (R[j] & 1);
					 fl_s32 s = R[j];
					 L[j] = (m + s) >> 1;
					 R[j] = (m - s) >> 1;
				 }
				 break;
	}

	/* to 16 bits (optional: the firmware copies from d->buf itself) */
	if(!outL) return FLAC_OK;
	if(d->channels == 1) R = L;
	if(d->bps >= 16)
	{
		sh = (fl_u16)(d->bps - 16);
		for(j = 0; j < bs; j++) { outL[j] = (fl_s16)(L[j] >> sh); outR[j] = (fl_s16)(R[j] >> sh); }
	}
	else
	{
		sh = (fl_u16)(16 - d->bps);
		for(j = 0; j < bs; j++) { outL[j] = (fl_s16)(L[j] << sh); outR[j] = (fl_s16)(R[j] << sh); }
	}
	return FLAC_OK;
}
