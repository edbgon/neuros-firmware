/*****************************************************************************
    RTS_test.c - bobris: self-test of the run-time library (RTS/), built
    only with TEST=rts ./build.py. Runs at start-up before any disk access.

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.

    Every operation goes through the compiler's helper call; the answer is
    checked against C's rules using only arithmetic the compiler does
    inline (16-bit multiplies, constant shifts, additions, compares), so a
    broken helper can't vouch for itself:
      - division: q * d + r == n, |r| < |d|, r has the sign of n
      - multiply: built from 8x8-bit partial products
      - shifts: one bit at a time
    RTS_regTest (RTS_regtest.asm) checks that each helper leaves B, T and
    AR0-AR7 alone. A failure stops the player with error 0x7FEn (n below);
    a pass is reported in USB string 4 (lsusb: iConfiguration).
 *****************************************************************************/
#include <setjmp.h>
#include <string.h>
int toupper(int c);
#include "../system/sys_hardware.h"
#include "../system/sys_main.h"
#include "../system/sys_assert.h"

#define FAIL(n)	SYS_die(SYS_ERR | 0x7E0 | (n))

unsigned long	rtsTestCases;			// read by USB_ch9.c
unsigned short	rtsTestPassed;

extern int RTS_regTest(void);			// mask of helpers that changed a register

#pragma CODE_SECTION(RTS_selfTest, ".sram3_resident")
#pragma CODE_SECTION(rnd, ".sram3_resident")
#pragma CODE_SECTION(mul16, ".sram3_resident")
#pragma CODE_SECTION(refMul, ".sram3_resident")
#pragma CODE_SECTION(refShl, ".sram3_resident")
#pragma CODE_SECTION(refShrs, ".sram3_resident")
#pragma CODE_SECTION(refShru, ".sram3_resident")
#pragma CODE_SECTION(test16, ".sram3_resident")
#pragma CODE_SECTION(test32, ".sram3_resident")
#pragma CODE_SECTION(testLib, ".sram3_resident")
#pragma CODE_SECTION(dive, ".sram3_resident")
#pragma CODE_SECTION(opIdiv, ".sram3_resident")
#pragma CODE_SECTION(opImod, ".sram3_resident")
#pragma CODE_SECTION(opUdiv, ".sram3_resident")
#pragma CODE_SECTION(opUmod, ".sram3_resident")
#pragma CODE_SECTION(opMul, ".sram3_resident")
#pragma CODE_SECTION(opShl, ".sram3_resident")
#pragma CODE_SECTION(opShrs, ".sram3_resident")
#pragma CODE_SECTION(opShru, ".sram3_resident")
#pragma CODE_SECTION(opDivs, ".sram3_resident")
#pragma CODE_SECTION(opMods, ".sram3_resident")
#pragma CODE_SECTION(opDivu, ".sram3_resident")
#pragma CODE_SECTION(opModu, ".sram3_resident")

/*-- operations under test (each compiles to one helper call) ---------------*/
int				opIdiv(int a, int b)							{ return a / b; }
int				opImod(int a, int b)							{ return a % b; }
unsigned		opUdiv(unsigned a, unsigned b)					{ return a / b; }
unsigned		opUmod(unsigned a, unsigned b)					{ return a % b; }
unsigned long	opMul(unsigned long a, unsigned long b)			{ return a * b; }
unsigned long	opShl(unsigned long a, int n)					{ return a << n; }
long			opShrs(long a, int n)							{ return a >> n; }
unsigned long	opShru(unsigned long a, int n)					{ return a >> n; }
long			opDivs(long a, long b)							{ return a / b; }
long			opMods(long a, long b)							{ return a % b; }
unsigned long	opDivu(unsigned long a, unsigned long b)			{ return a / b; }
unsigned long	opModu(unsigned long a, unsigned long b)			{ return a % b; }

/*-- references (no helper calls) ------------------------------------------*/
static unsigned long seed = 0x2545F491UL;

static unsigned long rnd(void)			// xorshift32
{
	seed ^= seed << 13;
	seed ^= seed >> 17;
	seed ^= seed << 5;
	return seed;
}

static unsigned long mul16(unsigned x, unsigned y)
{
	unsigned x0 = x & 0xFF, x1 = x >> 8, y0 = y & 0xFF, y1 = y >> 8;
	unsigned long r = (unsigned long)(x1 * y1) << 16;
	r += (unsigned long)(x1 * y0) << 8;
	r += (unsigned long)(x0 * y1) << 8;
	r += x0 * y0;
	return r;
}

static unsigned long refMul(unsigned long a, unsigned long b)
{
	unsigned aL = (unsigned)a, aH = (unsigned)(a >> 16);
	unsigned bL = (unsigned)b, bH = (unsigned)(b >> 16);
	unsigned cross = aL * bH + aH * bL;
	return mul16(aL, bL) + ((unsigned long)cross << 16);
}

static unsigned long refShl(unsigned long a, int n)  { while(n-- > 0) a <<= 1; return a; }
static long          refShrs(long a, int n)          { while(n-- > 0) a >>= 1; return a; }
static unsigned long refShru(unsigned long a, int n) { while(n-- > 0) a >>= 1; return a; }

/*-- tests ------------------------------------------------------------------*/
static const unsigned edge16[] =
{
	0, 1, 2, 3, 7, 10, 0x7F, 0xFF, 0x100, 0x3FFF, 0x4000, 0x7FFE, 0x7FFF,
	0x8000, 0x8001, 0xC000, 0xFFFE, 0xFFFF, 12345, 54321
};
#define N16	(sizeof(edge16) / sizeof(edge16[0]))

static const unsigned long edge32[] =
{
	0, 1, 2, 3, 10, 0xFF, 0xFFFF, 0x10000, 0x10001, 0x1FFFF, 0x7FFF8000,
	0x7FFFFFFF, 0x80000000, 0x80000001, 0xFFFF0000, 0xFFFF7FFF, 0xFFFFFFFE,
	0xFFFFFFFF, 0x12345678, 0x9ABCDEF0, 1000000, 0xFFF0BDC0
};
#define N32	(sizeof(edge32) / sizeof(edge32[0]))

static void test16(unsigned a, unsigned b)
{
	int sa = (int)a, sb = (int)b;
	if(b != 0)
	{
		unsigned q = opUdiv(a, b), r = opUmod(a, b);
		if(q * b + r != a || r >= b) FAIL(3);
		if(!(sa == -32768 && sb == -1))
		{
			int sq = opIdiv(sa, sb), sr = opImod(sa, sb);
			int ar = sr < 0 ? -sr : sr, ab = sb < 0 ? -sb : sb;
			if(sq * sb + sr != sa) FAIL(1);
			if((unsigned)ar >= (unsigned)ab) FAIL(2);
			if(sr != 0 && (sr < 0) != (sa < 0)) FAIL(2);
		}
	}
	rtsTestCases++;
}

static void test32(unsigned long a, unsigned long b, int n)
{
	long sa = (long)a, sb = (long)b;

	if(opMul(a, b) != refMul(a, b)) FAIL(5);
	n &= 31;
	if(opShl(a, n) != refShl(a, n)) FAIL(6);
	if(opShrs(sa, n) != refShrs(sa, n)) FAIL(7);
	if(opShru(a, n) != refShru(a, n)) FAIL(8);
	if(b != 0)
	{
		unsigned long q = opDivu(a, b), r = opModu(a, b);
		if(refMul(q, b) + r != a || r >= b) FAIL(11);
		if(!(sa == (long)0x80000000UL && sb == -1))
		{
			long sq = opDivs(sa, sb), sr = opMods(sa, sb);
			unsigned long ar = sr < 0 ? -(unsigned long)sr : (unsigned long)sr;
			unsigned long ab = sb < 0 ? -(unsigned long)sb : (unsigned long)sb;
			if(refMul((unsigned long)sq, (unsigned long)sb) + (unsigned long)sr != a) FAIL(9);
			if(ar >= ab) FAIL(10);
			if(sr != 0 && (sr < 0) != (sa < 0)) FAIL(10);
		}
	}
	rtsTestCases++;
}

static jmp_buf jb;
static int dive(int n)
{
	if(n == 0) longjmp(jb, n);
	return dive(n - 1) + 1;
}

static void testLib(void)
{
	static char a[16], b[16];
	volatile int v;
	int i;

	for(i = 0; i < 16; i++) a[i] = i + 1;
	memset(b, 0x55, 16);
	if(b[0] != 0x55 || b[15] != 0x55) FAIL(14);
	memcpy(b, a, 16);
	if(memcmp(a, b, 16) != 0) FAIL(14);
	b[9] = 0x200;
	if(memcmp(a, b, 16) >= 0 || memcmp(b, a, 16) <= 0) FAIL(14);
	memmove(a + 2, a, 10);					// overlap, copy upwards
	if(a[2] != 1 || a[11] != 10 || a[12] != 13) FAIL(14);
	memmove(a, a + 2, 10);					// overlap, copy downwards
	if(a[0] != 1 || a[9] != 10 || a[10] != 9) FAIL(14);
	strcpy(a, "abc");
	strcat(a, "Def");
	if(strlen(a) != 6 || strncmp(a, "abcDeX", 5) != 0 || strncmp(a, "abcDeX", 6) <= 0) FAIL(14);
	if(toupper('a') != 'A' || toupper('z') != 'Z' || toupper('A') != 'A' || toupper('{') != '{') FAIL(14);
	if(toupper(0xE5) != 0xC5 || toupper(0xFE) != 0xDE || toupper(0xC5) != 0xC5 || toupper(0xF7) != 0xF7 || toupper(0xDF) != 0xDF || toupper(0xFF) != 0xFF) FAIL(14);

	v = setjmp(jb);
	if(v == 0) { dive(4); FAIL(15); }		// longjmp(jb, 0) returns 1
	if(v != 1) FAIL(15);
	rtsTestCases++;
}

void RTS_selfTest(void)
{
	unsigned i, j, k;
	int mask;

	rtsTestCases = 0;						// globals start with whatever is in RAM
	rtsTestPassed = 0;
	mask = RTS_regTest();
	if(mask) FAIL(13);

	testLib();
	for(i = 0; i < N16; i++)
		for(j = 0; j < N16; j++)
			test16(edge16[i], edge16[j]);
	for(i = 0; i < N32; i++)
		for(j = 0; j < N32; j++)
			test32(edge32[i], edge32[j], i + j);
	for(k = 0; k < 4000; k++)
	{
		unsigned long x = rnd(), y = rnd();
		test16((unsigned)x, (unsigned)(y >> 16));
		test16((unsigned)x, (unsigned)y & 0xFF);
		test32(x, y, (int)(x >> 27));
		test32(x, y >> (k & 31), (int)k);	// divisors of every size
	}
	rtsTestPassed = 1;
}
