/*****************************************************************************
    SRC_test.c - bobris: checks the sample-rate converter (AUDIO_src.c) on
    the player against its PC model (gen_srccoef.py). Test builds only
    (TEST=src).

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.

    USB string descriptor 210 + cfg, language ID = slice: convert a
    reproducible input (LCG noise, half scale) at the rate of cfg into
    44.1 kHz, fed exactly like playback (576-sample blocks in, 64 out per
    call), and return output samples slice*30 .. slice*30+29 as 4-digit
    hex. String 220 returns the timing: high-resolution timer ticks for
    4096 output samples (32 kHz in, the input block made beforehand), and
    ticks per millisecond, as two 8-digit hex numbers. Read with TEST/src_read.py.
 *****************************************************************************/
#ifdef SRC_SELFTEST
#include <std.h>
#include <clk.h>
#include "../audio/audio_src.h"

#define CFGS		5
#define IN_SIZE		576
#define OUT_SIZE	64
#define PER_SLICE	30

static const long rates[CFGS] = { 8000L, 16000L, 22050L, 32000L, 48000L };

static int				inBuf[IN_SIZE];
static int				outBuf[OUT_SIZE];
static unsigned long	lcg;

#pragma CODE_SECTION(fill, ".sram3_resident")
static void fill(void)
{
	int i;
	for(i = 0; i < IN_SIZE; i++)
	{
		lcg = lcg * 1103515245UL + 12345UL;
		inBuf[i] = (int)((lcg >> 16) & 0x7FFF) - 0x4000;		// -16384 .. 16383
	}
}

#pragma CODE_SECTION(hex4, ".sram3_resident")
static unsigned short hex4(unsigned short v, unsigned short * dst)
{
	unsigned short d;
	for(d = 0; d < 4; d++)
	{
		unsigned short x = (v >> (12 - 4 * d)) & 0xF;
		dst[d] = x < 10 ? '0' + x : 'A' + x - 10;
	}
	return 4;
}

// Run cfg until `want` outputs are made; calls back on each full buffer.
#pragma CODE_SECTION(SRC_irSlice, ".sram3_resident")
unsigned short SRC_irSlice(unsigned short cfg, unsigned short slice, unsigned short * dst)
{
	static ASRC		s;
	unsigned long	n = 0, start, end;
	unsigned short	cnt = 0;

	if(cfg == 10)
	{	// timing: 4096 outputs at 32 kHz in
		unsigned long t0, t1;
		int k;
		lcg = 1;
		fill();								// once: time the converter alone
		ASRC_init(&s, IN_SIZE, OUT_SIZE, 32000L, 44100L);
		t0 = CLK_gethtime();
		for(k = 0; k < 4096 / OUT_SIZE; k++)
		{
			ASRC_setOutput(&s, outBuf);
			while(!ASRC_isOutputBufferFull(&s))
			{
				if(ASRC_isInputBufferEmpty(&s)) ASRC_setInput(&s, inBuf);
				ASRC_apply(&s);
			}
		}
		t1 = CLK_gethtime();
		{
			unsigned long v[2];
			int i;
			v[0] = t1 - t0;
			v[1] = (unsigned long)CLK_countspms();
			for(i = 0; i < 2; i++)
			{
				cnt += hex4((unsigned short)(v[i] >> 16), dst + cnt);
				cnt += hex4((unsigned short)v[i], dst + cnt);
			}
		}
		return cnt;
	}
	if(cfg >= CFGS) return 0;

	start = (unsigned long)slice * PER_SLICE;
	end = start + PER_SLICE;
	lcg = 1;
	ASRC_init(&s, IN_SIZE, OUT_SIZE, rates[cfg], 44100L);
	while(n < end)
	{
		int i;
		ASRC_setOutput(&s, outBuf);
		while(!ASRC_isOutputBufferFull(&s))
		{
			if(ASRC_isInputBufferEmpty(&s)) { fill(); ASRC_setInput(&s, inBuf); }
			ASRC_apply(&s);
		}
		for(i = 0; i < OUT_SIZE; i++, n++)
			if(n >= start && n < end) cnt += hex4((unsigned short)outBuf[i], dst + cnt);
	}
	return cnt;
}
#endif
