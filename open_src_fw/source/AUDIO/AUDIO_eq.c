/*****************************************************************************
    AUDIO_eq.c - bobris: five-band equaliser, replacing TI's EQ from
    utils_far.lib.

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.

    The bands, their widths and how the width follows the gain were
    measured from TI's EQ on the player, so the presets sound as before
    (gen_eqcoef.py has the numbers). Each band at a gain other than 0 dB
    is one biquad per channel (AUDIO_eqband.asm); a band at 0 dB costs
    nothing. Coefficients for every gain are in program memory
    (AUDIO_eqcoef.asm) and copied when the setting changes.
 *****************************************************************************/
#include "../system/sys_hardware.h"
#include "../generic/generic.h"
#include "audio_eq.h"

#define BANDS		5
#define COEFS		10			/* words per band and gain */
#define GAIN_MAX	15

typedef struct
{
	int x1, x2, y1, y2, e1, e2;
} AEQ_STATE;

extern void AEQ_band(int * buf, int n, AEQ_STATE * st, const int * co);
extern void AEQ_coefTable(void);		/* program memory, AUDIO_eqcoef.asm */

static AEQ_STATE		eqState[2][BANDS];
static int				eqCoef[BANDS][COEFS];
// Gains in dB. setGains only sets the target; the PCM interrupt moves each
// band towards it by 1 dB per block and loads that step's coefficients, so
// a change is a ramp (at most 30 blocks, 44 ms), like TI's EQ, instead of a
// jump. The low band rings for tens of ms after a jump: that scratched.
// (TI C doesn't zero globals: initialised here.)
static int				eqGain[BANDS] = { 0, 0, 0, 0, 0 };
static int				eqTarget[BANDS] = { 0, 0, 0, 0, 0 };

#pragma CODE_SECTION(AEQ_reset, ".audio_code")
void AEQ_reset(void)
{
	GEN_zeroOut((UINT16 *)eqState, sizeof(eqState));
}

#pragma CODE_SECTION(AEQ_setGains, ".audio_code")
// gains: dB per band, -15..15 (others count as 0).
void AEQ_setGains(const int * gains)
{
	unsigned short b;

	for(b = 0; b < BANDS; b++)
	{
		int g = gains[b];
		eqTarget[b] = (g < -GAIN_MAX || g > GAIN_MAX) ? 0 : g;	// one store each
	}
}

#pragma CODE_SECTION(loadCoef, ".saram0_3_resident")
static void loadCoef(unsigned short b, int g)
{
	// table index: gains -15..-1 then 1..15
	unsigned short idx = (unsigned short)(g < 0 ? g + GAIN_MAX : g + GAIN_MAX - 1);
	unsigned long addr = (unsigned long)AEQ_coefTable +
						 ((unsigned long)b * (2 * GAIN_MAX) + idx) * COEFS;
	GEN_readXdata(addr, (USHORT *)eqCoef[b], COEFS);
}

#pragma CODE_SECTION(AEQ_apply, ".saram0_3_resident")
// One channel (0 left, 1 right), in place. Call the left channel first:
// it moves the gains for the block.
void AEQ_apply(int ch, int * buf, int n)
{
	unsigned short b;

	for(b = 0; b < BANDS; b++)
	{
		int g = eqGain[b];

		if(ch == 0 && g != eqTarget[b])
		{
			g += (eqTarget[b] > g) ? 1 : -1;
			if(g) loadCoef(b, g);
			eqGain[b] = g;
		}
		if(g)
			AEQ_band(buf, n, &eqState[ch][b], eqCoef[b]);
		else
		{
			// Flat: keep the state as "output = input", so the band starts
			// from where the signal is when it comes back.
			AEQ_STATE * st = &eqState[ch][b];
			st->x2 = buf[n - 2];
			st->x1 = buf[n - 1];
			st->y2 = buf[n - 2] >> 3;	// the state holds y/8 (AUDIO_eqband.asm)
			st->y1 = buf[n - 1] >> 3;
			st->e1 = st->e2 = 0;
		}
	}
}
