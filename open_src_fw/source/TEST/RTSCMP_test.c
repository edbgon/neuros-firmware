/*****************************************************************************
    RTSCMP_test.c - bobris: side-by-side test of our run-time helpers
    (RTS/RTS_helpers.asm) against TI's (rts500EXT.lib) on the player.
    Test builds only (TEST=rtscmp): TI's helpers are linked as usual and
    ours are assembled a second time with the names prefixed Q (build.py).

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.

    USB string descriptor 230 + helper (order of HELPERS in gen_rtscmp.py),
    language ID = slice: run CASES cases with inputs from a generator seeded
    by helper and slice, and return as 4-digit hex words:
        cases, mismatches,
        then for the first mismatch: in[0..5], TI's AG AH AL ST1, ours
        AG AH AL ST1, and a mask of the record fields that differ (bit n =
        field n of the record, see gen_rtscmp.py; ST1 only for OVM, SXM,
        C16, FRCT and ASM; the argument words are not compared: TI's
        helpers may leave work values there, ours leave them alone).
    Read with TEST/rtscmp_read.py.
 *****************************************************************************/
#ifdef RTSCMP_SELFTEST

#define HELPERS		12
#define CASES		300
#define RECORD		18
#define ST1_MASK	0x03DF		/* OVM, SXM, C16, FRCT, ASM */

extern void RTSCMP_call(int sel, const unsigned *in, unsigned *out);

static unsigned long	seed;
static unsigned			in[6], outTI[RECORD], outOwn[RECORD];

#pragma CODE_SECTION(rnd, ".sram3_resident")
static unsigned rnd(void)
{
	seed = seed * 1103515245UL + 12345UL;
	return (unsigned)(seed >> 16);
}

/* a 32-bit operand: often an edge value */
#pragma CODE_SECTION(operand, ".sram3_resident")
static void operand(unsigned *hi, unsigned *lo)
{
	static const unsigned edge[][2] = {
		{ 0, 0 }, { 0, 1 }, { 0xFFFF, 0xFFFF }, { 0x8000, 0 }, { 0x7FFF, 0xFFFF },
		{ 0, 0x8000 }, { 0, 0xFFFF }, { 1, 0 }, { 0xFFFF, 0x8000 }, { 0, 2 }
	};
	unsigned r = rnd() & 15;
	if(r < 5)
	{
		unsigned e = rnd() % 10;
		*hi = edge[e][0];
		*lo = edge[e][1];
	}
	else if(r < 9)
	{	/* small magnitude, either sign */
		unsigned v = rnd() >> (rnd() & 15);
		*hi = 0;
		*lo = v;
		if(rnd() & 1) { *lo = (unsigned)-(int)v; *hi = v ? 0xFFFF : 0; }
	}
	else
	{
		*hi = rnd();
		*lo = rnd();
	}
}

#pragma CODE_SECTION(makeCase, ".sram3_resident")
static void makeCase(unsigned h)
{
	unsigned r;

	operand(&in[0], &in[1]);
	r = rnd() & 7;			/* guard bits: mostly the sign of bit 31 */
	in[2] = r < 5 ? ((in[0] & 0x8000) ? 0xFF : 0) : r < 7 ? (rnd() & 0xFF) : 0;
	in[3] = rnd();
	in[4] = rnd();
	in[5] = rnd() & 1;

	if(h < 4)
	{	/* 16-bit divides: b at SP(0) */
		operand(&r, &in[3]);
		if((rnd() & 7) == 0) in[3] = in[1];		/* b == a */
	}
	else if(h == 4)
		operand(&in[3], &in[4]);				/* L$$MPY: b at SP(0..1) */
	else if(h == 5)								/* L$$SL: count */
		in[3] = (rnd() & 7) ? rnd() % 33 : rnd() & 0x3F;
	else if(h < 8)								/* right shifts: negated count */
		in[3] = (rnd() & 7) ? (unsigned)-(int)(rnd() % 33) : rnd();
	else
	{	/* long divides */
		operand(&in[3], &in[4]);
		r = rnd() & 15;
		if(r == 0) { in[3] = in[0]; in[4] = in[1]; }			/* d == n */
		else if(r == 1)												/* d == -n */
		{
			in[4] = (unsigned)-(int)in[1];
			in[3] = (unsigned)~in[0] + (in[1] == 0);
		}
	}
}

#pragma CODE_SECTION(hex4, ".sram3_resident")
static unsigned hex4(unsigned v, unsigned short *dst)
{
	unsigned d;
	for(d = 0; d < 4; d++)
	{
		unsigned x = (v >> (12 - 4 * d)) & 0xF;
		dst[d] = x < 10 ? '0' + x : 'A' + x - 10;
	}
	return 4;
}

#pragma CODE_SECTION(RTSCMP_slice, ".sram3_resident")
unsigned short RTSCMP_slice(unsigned short h, unsigned short slice, unsigned short *dst)
{
	unsigned	c, i, bad = 0, n = 0, diff = 0;
	unsigned	firstIn[6], firstTI[4], firstOwn[4];

	if(h >= HELPERS) return 0;
	seed = 0x5EED0000UL + ((unsigned long)h << 12) + slice;
	for(c = 0; c < CASES; c++)
	{
		unsigned d = 0;
		makeCase(h);
		RTSCMP_call(2 * h, in, outTI);
		RTSCMP_call(2 * h + 1, in, outOwn);
		for(i = 0; i < 16; i++)		/* not the argument words: TI's helpers
									   may leave work values there, ours don't */
		{
			unsigned m = (i == 3) ? ST1_MASK : (i == 0 || i == 4) ? 0xFF : 0xFFFF;
			if((outTI[i] ^ outOwn[i]) & m) d |= 1u << i;
		}
		if(d)
		{
			if(bad++ == 0)
			{
				for(i = 0; i < 6; i++) firstIn[i] = in[i];
				for(i = 0; i < 4; i++) { firstTI[i] = outTI[i]; firstOwn[i] = outOwn[i]; }
				diff = d;
			}
		}
	}
	n += hex4(CASES, dst + n);
	n += hex4(bad, dst + n);
	if(bad)
	{
		for(i = 0; i < 6; i++) n += hex4(firstIn[i], dst + n);
		for(i = 0; i < 4; i++) n += hex4(firstTI[i], dst + n);
		for(i = 0; i < 4; i++) n += hex4(firstOwn[i], dst + n);
		n += hex4(diff, dst + n);
	}
	return n;
}
#endif
