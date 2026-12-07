/*****************************************************************************
    EQ_test.c - bobris: measures the equaliser as a black box. Used first on
    TI's EQ (utils_far.lib) to design ours, now on ours (AUDIO_eq.c) to check
    it against those measurements. Test builds only (TEST=eq).

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.

    USB string descriptor 200 + cfg, language ID = slice: set the gains of
    configuration cfg, run silence until the gain ramps have settled, feed a
    single impulse of 4096 and return output samples slice*30 .. slice*30+29
    as 4-digit hex (two's complement). Read with TEST/eq_read.py; the host
    turns the impulse responses into frequency responses.
 *****************************************************************************/
#ifdef EQ_SELFTEST
#include "../audio/audio_eq.h"

#define EQ_CFGS		8
#define IMPULSE		4096
#define PER_SLICE	30

static const int cfgs[EQ_CFGS][5] =
{
	{  0,  0,  0,  0,  0 },		// flat
	{ 12,  0,  0,  0,  0 },		// each band at +12 dB
	{  0, 12,  0,  0,  0 },
	{  0,  0, 12,  0,  0 },
	{  0,  0,  0, 12,  0 },
	{  0,  0,  0,  0, 12 },
	{  0,  0,-12,  0,  0 },		// symmetry of a cut
	{  0,  0,  6,  0,  0 },		// how the shape scales with the gain
};

#pragma CODE_SECTION(EQ_irSlice, ".sram3_resident")
unsigned short EQ_irSlice(unsigned short cfg, unsigned short slice, unsigned short * dst)
{
	int				buf[64];
	int				gains[5];
	int				i, b;
	unsigned long	n = 0, start = (unsigned long)slice * PER_SLICE, end = start + PER_SLICE;
	unsigned short	cnt = 0;

	if(cfg >= EQ_CFGS) return 0;
	for(i = 0; i < 5; i++) gains[i] = cfgs[cfg][i];
	AEQ_reset();
	AEQ_setGains(gains);

	for(b = 0; b < 400; b++)			// 0.58 s of silence: gain ramps done
	{
		for(i = 0; i < 64; i++) buf[i] = 0;
		AEQ_apply(0, buf, 64);
	}
	while(n < end)
	{
		for(i = 0; i < 64; i++) buf[i] = (n == 0 && i == 0) ? IMPULSE : 0;
		AEQ_apply(0, buf, 64);
		for(i = 0; i < 64; i++, n++)
		{
			if(n >= start && n < end)
			{
				unsigned short v = (unsigned short)buf[i], d;
				for(d = 0; d < 4; d++)
				{
					unsigned short x = (v >> (12 - 4 * d)) & 0xF;
					dst[cnt++] = x < 10 ? '0' + x : 'A' + x - 10;
				}
			}
		}
	}
	return cnt;
}
#endif
