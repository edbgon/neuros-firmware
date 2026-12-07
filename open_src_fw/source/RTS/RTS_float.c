/*****************************************************************************
    RTS_float.c - bobris: 32-bit IEEE floats in integer arithmetic, in place of
    the float members of TI's rts500EXT.lib (build.py FLT=own). Called through
    RTS_fltcall.asm. Round to nearest even; denormals count as 0; too large is
    infinity; conversions cut towards 0 and stop at the ends of the range.
    From IEEE 754 only. PC test: tools/flttest.

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
 *****************************************************************************/
#ifdef FLT_HOST
#include <stdint.h>
typedef uint32_t u32; typedef int32_t s32; typedef uint16_t u16; typedef int16_t s16;
#else
typedef unsigned long u32; typedef long s32; typedef unsigned u16; typedef int s16;
#endif

#define SIGN	0x80000000UL
#define INF		0x7F800000UL
#define QNAN	0x7FC00000UL
#define EXPO(a)	((s16)((a) >> 23) & 0xFF)
#define MANT(a)	(((a) & 0x7FFFFFUL) | 0x800000UL)
#define ISNAN(a) (((a) & 0x7FFFFFFFUL) > INF)

/* value m * 2^(e - 157), m not 0; bit 0 of m may be "something below" */
#ifndef FLT_HOST
#pragma CODE_SECTION(pack, ".text")
#endif
static u32 pack(u32 sign, s16 e, u32 m)
{
	while(!(m & 0xFF000000UL)) { m <<= 8; e -= 8; }
	while(!(m & SIGN)) { m <<= 1; e--; }
	/* m is 1.31: exponent e + 1 */
	e++;
	{
		u16 low = (u16)m & 0xFF;
		m >>= 8;
		if(low > 0x80 || (low == 0x80 && (m & 1))) m++;
		if(m & 0x1000000UL) { m >>= 1; e++; }
	}
	if(e <= 0) return sign;
	if(e >= 255) return sign | INF;
	return sign | ((u32)e << 23) | (m & 0x7FFFFFUL);
}

#ifndef FLT_HOST
#pragma CODE_SECTION(flt_add, ".text")
#endif
u32 flt_add(u32 a, u32 b)
{
	s16 ea, eb, d;
	u32 ma, mb, t, s;

	if(ISNAN(a) || ISNAN(b)) return QNAN;
	if((a & ~SIGN) < (b & ~SIGN)) { t = a; a = b; b = t; }
	ea = EXPO(a); eb = EXPO(b);
	if(ea == 255) return (eb == 255 && a != b) ? QNAN : a;
	if(ea == 0) return a & b & SIGN;
	if(eb == 0) return a;
	s = a & SIGN;
	ma = MANT(a) << 6;						/* bit 29 at the top */
	mb = MANT(b) << 6;
	d = ea - eb;
	if(d > 30) mb = 1;
	else if(d)
	{
		t = mb >> d;
		if((t << d) != mb) t |= 1;
		mb = t;
	}
	if((a ^ b) & SIGN) ma -= mb; else ma += mb;
	if(!ma) return 0;
	return pack(s, ea + 1, ma);
}

#ifndef FLT_HOST
#pragma CODE_SECTION(flt_mul, ".text")
#endif
u32 flt_mul(u32 a, u32 b)
{
	s16 ea = EXPO(a), eb = EXPO(b);
	u32 s = (a ^ b) & SIGN, hi, mid, lo;
	u16 ah, al, bh, bl;

	if(ISNAN(a) || ISNAN(b)) return QNAN;
	if(ea == 255 || eb == 255) return (ea == 0 || eb == 0) ? QNAN : s | INF;
	if(ea == 0 || eb == 0) return s;
	a = MANT(a) << 8;
	b = MANT(b) << 8;
	ah = (u16)(a >> 16); al = (u16)a; bh = (u16)(b >> 16); bl = (u16)b;
	lo = (u32)al * bl;
	mid = (u32)ah * bl;
	hi = (u32)ah * bh + (mid >> 16);
	mid = (mid & 0xFFFF) + (u32)al * bh % 65536UL + (lo >> 16);
	hi += ((u32)al * bh >> 16) + (mid >> 16);
	if((u16)mid | (u16)lo) hi |= 1;
	return pack(s, ea + eb - 127, hi);
}

#ifndef FLT_HOST
#pragma CODE_SECTION(flt_div, ".text")
#endif
u32 flt_div(u32 a, u32 b)
{
	s16 ea = EXPO(a), eb = EXPO(b), i;
	u32 s = (a ^ b) & SIGN, q = 0, r, d;

	if(ISNAN(a) || ISNAN(b)) return QNAN;
	if(ea == 255) return eb == 255 ? QNAN : s | INF;
	if(eb == 255) return s;
	if(eb == 0) return ea == 0 ? QNAN : s | INF;
	if(ea == 0) return s;
	r = MANT(a);
	d = MANT(b);
	for(i = 0; i < 27; i++)
	{
		q <<= 1;
		if(r >= d) { r -= d; q |= 1; }
		r <<= 1;
	}
	if(r) q |= 1;
	return pack(s, ea - eb + 131, q);
}

/* -1, 0, 1 */
#ifndef FLT_HOST
#pragma CODE_SECTION(flt_cmp, ".text")
#endif
s16 flt_cmp(u32 a, u32 b)
{
	if(EXPO(a) == 0) a = 0;
	if(EXPO(b) == 0) b = 0;
	if(a == b) return 0;
	if((a ^ b) & SIGN) return (a & SIGN) ? -1 : 1;
	return ((a < b) != ((a & SIGN) != 0)) ? -1 : 1;
}

#ifndef FLT_HOST
#pragma CODE_SECTION(flt_ultof, ".text")
#endif
u32 flt_ultof(u32 a) { return a ? pack(0, 157, a) : 0; }
#ifndef FLT_HOST
#pragma CODE_SECTION(flt_ltof, ".text")
#endif
u32 flt_ltof(s32 a)
{
	if(!a) return 0;
	return a < 0 ? pack(SIGN, 157, 0UL - (u32)a) : pack(0, 157, (u32)a);
}

/* |a| cut to an integer, at most lim */
#ifndef FLT_HOST
#pragma CODE_SECTION(mag, ".text")
#endif
static u32 mag(u32 a, u32 lim)
{
	s16 e = EXPO(a);
	u32 m;
	if(e < 127) return 0;
	if(e > 158) return lim;
	m = MANT(a);
	m = e >= 150 ? m << (e - 150) : m >> (150 - e);
	return m > lim ? lim : m;
}
#ifndef FLT_HOST
#pragma CODE_SECTION(flt_ftol, ".text")
#endif
s32 flt_ftol(u32 a)
{
	if(ISNAN(a)) return 0;
	return (a & SIGN) ? (s32)(0UL - mag(a, SIGN)) : (s32)mag(a, 0x7FFFFFFFUL);
}
#ifndef FLT_HOST
#pragma CODE_SECTION(flt_ftoul, ".text")
#endif
u32 flt_ftoul(u32 a) { return ((a & SIGN) || ISNAN(a)) ? 0 : mag(a, 0xFFFFFFFFUL); }
#ifndef FLT_HOST
#pragma CODE_SECTION(flt_ftoi, ".text")
#endif
s16 flt_ftoi(u32 a)
{
	if(ISNAN(a)) return 0;
	return (a & SIGN) ? (s16)(0UL - mag(a, 0x8000UL)) : (s16)mag(a, 0x7FFFUL);
}
#ifndef FLT_HOST
#pragma CODE_SECTION(flt_ftou, ".text")
#endif
u16 flt_ftou(u32 a) { return ((a & SIGN) || ISNAN(a)) ? 0 : (u16)mag(a, 0xFFFFUL); }

#ifndef FLT_HOST
#pragma CODE_SECTION(flt_sqrt, ".sram0_resident")
#endif
u32 flt_sqrt(u32 a)
{
	s16 e = EXPO(a), i;
	u32 m, r = 0, root = 0;

	if(e == 0) return 0;
	if(a & SIGN || ISNAN(a)) return QNAN;
	if(e == 255) return a;
	m = MANT(a) << 7;						/* 1.30 */
	if(!(e & 1)) { m <<= 1; }				/* 2.30: m * 2^(even) */
	e = ((e - 127 - ((e & 1) ? 0 : 1)) >> 1) + 127;
	for(i = 0; i < 26; i++)
	{
		r = (r << 2) | (m >> 30);
		m <<= 2;
		root <<= 1;
		if(r > (root << 1)) { r -= (root << 1) + 1; root |= 1; }
	}
	if(r) root = (root << 1) | 1; else root <<= 1;
	return pack(0, e + 4, root);
}

/* high half of a product */
#ifndef FLT_HOST
#pragma CODE_SECTION(mulh, ".sram0_resident")
#endif
static u32 mulh(u32 a, u32 b)
{
	u16 ah = (u16)(a >> 16), al = (u16)a, bh = (u16)(b >> 16), bl = (u16)b;
	u32 m1 = (u32)ah * bl, m2 = (u32)al * bh;
	u32 c = (m1 & 0xFFFF) + (m2 & 0xFFFF) + ((u32)al * bl >> 16);
	return (u32)ah * bh + (m1 >> 16) + (m2 >> 16) + (c >> 16);
}

/* log2(1 + 2^-i) * 2^31, i = 1 .. 24 */
static const u32 lg[24] = {
	1256197405UL, 691335320UL, 364911162UL, 187825021UL,
	95335645UL, 48034513UL, 24110347UL, 12078627UL,
	6045200UL, 3024074UL, 1512406UL, 756295UL,
	378171UL, 189091UL, 94547UL, 47274UL,
	23637UL, 11819UL, 5909UL, 2955UL,
	1477UL, 739UL, 369UL, 185UL
};

/* a^b = 2^(b * log2 a) */
#ifndef FLT_HOST
#pragma CODE_SECTION(flt_pow, ".sram0_resident")
#endif
u32 flt_pow(u32 a, u32 b)
{
	s16 i, e, n, odd = 0, whole = 0;
	u32 x, y, f, l, s = 0, p;
	s16 neg;

	if((b & ~SIGN) == 0 || EXPO(b) == 0) return 0x3F800000UL;
	if(ISNAN(a) || ISNAN(b)) return QNAN;
	n = EXPO(b);
	if(n >= 151) whole = 1;
	else if(n >= 127)
	{
		x = MANT(b) << (n - 127);			/* the fraction is below bit 23 */
		whole = !(x & 0x7FFFFFUL);
		odd = whole && ((MANT(b) >> (150 - n)) & 1);
	}
	if(EXPO(a) == 0) return (b & SIGN) ? INF : 0;
	if(a & SIGN)
	{
		if(!whole) return QNAN;
		if(odd) s = SIGN;
		a &= ~SIGN;
	}
	if(a == 0x3F800000UL) return s | a;
	if(EXPO(a) == 255 || n == 255)
		return (((b & SIGN) != 0) == (a > 0x3F800000UL)) ? s : s | INF;

	/* log2 a = e + f, f in 1.31: take factors 1 + 2^-i out of the mantissa */
	e = EXPO(a) - 127;
	x = MANT(a) << 7;						/* 2.30 */
	f = 0;
	y = 0x40000000UL;
	for(i = 1; i <= 24; i++)
	{
		p = y + (y >> i) + ((y >> (i - 1)) & 1);
		if(p <= x) { y = p; f += lg[i - 1]; }
	}
	/* the rest: log2(1 + z) = z * 1.4427 */
	if(x > y) f += mulh((x - y) << 2, 3098164009UL) >> 1 ;
	/* magnitude of log2 a as l * 2^(n - 31), 1.31 */
	neg = 0;
	if(e < 0)
	{
		neg = 1;
		e = -e;
		if(f) { f = SIGN - f; e--; }
	}
	if(e == 0 && f == 0) return s | 0x3F800000UL;
	if(e == 0) { l = f; n = 0; while(!(l & SIGN)) { l <<= 1; n--; } }
	else
	{
		l = f; n = 0;
		x = (u32)e;
		while(x >> (n + 1)) n++;
		l = (x << (31 - n)) | (f >> n);
	}
	if(b & SIGN) neg = !neg;
	/* product of 1.31 numbers: 2.30, exponent n + m */
	p = mulh(l, MANT(b) << 8);
	n += EXPO(b) - 127;						/* value = p * 2^(n - 30) */
	if(n > 7) return neg ? s : s | INF;
	/* split: whole part e, fraction x in 0.32 */
	if(n >= -1) { e = (s16)(p >> (30 - n)); x = p << (2 + n); }
	else { e = 0; i = 2 + n; x = i >= 0 ? p << i : (i > -32 ? p >> -i : 0); }
	if(neg)
	{
		e = -e;
		if(x) { x = 0UL - x; e--; }
	}
	/* 2^x: factors again */
	x >>= 1;								/* 0.31 */
	y = 0x40000000UL;
	for(i = 1; i <= 24; i++)
		if(lg[i - 1] <= x) { x -= lg[i - 1]; y += (y >> i) + ((y >> (i - 1)) & 1); }
	y += mulh(mulh(x << 1, 2977044471UL), y);
	if(e > 128) return s | INF;
	if(e < -130) return s;
	return pack(s, e + 127, y);
}
