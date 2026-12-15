/*****************************************************************************
    AUDIO_xfeed.c - bobris: headphone crossfeed (Xtra Gear > Crossfeed).

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.

    On headphones, a sound panned hard to one side reaches only one ear,
    which never happens with speakers. Crossfeed sends a little of each
    channel, low-passed (and so slightly delayed), to the other ear, as
    libbs2b does (gen_xfcoef.py has the design and the levels). It runs on
    music after the equaliser, at the fixed output rate (44.1 kHz), in
    AUDIO_xfrun.asm.

    sysParam.crossfeed: 1 = off, 2 = low, 3 = high. A change is faded over
    one block (64 samples, 1.5 ms): the old and the new setting both run on
    that block and the output goes from one to the other, so switching
    while music plays does not click. A filter that starts is set to its
    steady state for the block's first samples.
 *****************************************************************************/
#include "../system/sys_hardware.h"
#include "../system/sys_main.h"
#include "audio_xfeed.h"
#include "audio_xfcoef.h"

typedef struct
{
	long	loL, hiL, loR, hiR;		/* Q15 of a sample (AUDIO_xfrun.asm) */
	int		xpL, xpR;
} AXF_STATE;

extern void AXF_run(int * L, int * R, int n, AXF_STATE * st, const int * co);

#define AXF_N		64				/* the PCM block (PCM_CHANNEL_BUFLEN) */

static AXF_STATE	axfState[AXF_LEVELS];
static int			axfOldL[AXF_N], axfOldR[AXF_N];
static int			axfLevel = 0;		/* running: 0 off, 1 low, 2 high */

#pragma CODE_SECTION(axfStart, ".saram0_3_resident")
/* the steady state of level lv's filters for the inputs xl, xr */
static void axfStart(int lv, int xl, int xr)
{
	AXF_STATE		*st = &axfState[lv - 1];
	const int		*co = axfCoef[lv - 1];

	st->loL = (long)co[6] * xl;
	st->hiL = (long)co[7] * xl;
	st->loR = (long)co[6] * xr;
	st->hiR = (long)co[7] * xr;
	st->xpL = xl;
	st->xpR = xr;
}

#pragma CODE_SECTION(AXF_reset, ".audio_code")
// New track: the filters start again from the next block.
void AXF_reset(void)
{
	axfLevel = 0;
}

#pragma CODE_SECTION(AXF_apply, ".saram0_3_resident")
// Both channels in place, n samples each (n <= 64).
void AXF_apply(int * L, int * R, int n)
{
	int		want = sysParam.crossfeed - 1;		/* 0 off, 1 low, 2 high */
	int		i;

	if(want < 0 || want > AXF_LEVELS) want = 0;
	if(n > AXF_N) n = AXF_N;
	if(want == axfLevel)
	{
		if(want) AXF_run(L, R, n, &axfState[want - 1], axfCoef[want - 1]);
		return;
	}
	/* the old setting on a copy, the new one in place, then the fade */
	for(i = 0; i < n; i++) { axfOldL[i] = L[i]; axfOldR[i] = R[i]; }
	if(axfLevel)
		AXF_run(axfOldL, axfOldR, n, &axfState[axfLevel - 1], axfCoef[axfLevel - 1]);
	if(want)
	{
		axfStart(want, L[0], R[0]);
		AXF_run(L, R, n, &axfState[want - 1], axfCoef[want - 1]);
	}
	for(i = 0; i < n; i++)
	{
		long w = (long)(i + 1);			/* the new one's share, of n */
		L[i] = (int)(((long)axfOldL[i] * (n - w) + (long)L[i] * w) / n);
		R[i] = (int)(((long)axfOldR[i] * (n - w) + (long)R[i] * w) / n);
	}
	axfLevel = want;
}
