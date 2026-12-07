/*****************************************************************************
    AUTOSCAN_own.c - bobris: search of a free FM channel for the MyFi
    transmitter, in place of the closed autoscan.lib (build with
    AUTOSCAN=own; OPEN_SOURCE_ROADMAP.md step 5).

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.

    The tuner goes through all channels. On a free one it gives static:
    loud, and as strong at high frequencies as at low ones, while a station
    is mostly low frequencies, and the tuner reports a lock. Per channel:
      energy  the mean power of left + right
      hiss    the power of the sample to sample difference over the power
              of the signal (Q8: about 2 * 256 for white noise, small for
              music and speech)
    The score of a channel is its hiss (an eighth of it when locked or far
    quieter than the static elsewhere: an unmodulated carrier), twice, plus
    its two neighbours', as a strong station next door spoils a channel
    too. A quick pass over all channels is followed by a longer measurement
    of the best AS_BEST, which decides.

    AUTOSCAN_scan is called every 20 ms (UI_SF_autoscan).
 *****************************************************************************/
#include "../system/sys_hardware.h"
#include "../system/sys_main.h"
#include "../system/sys_clock.h"
#include "../codec/codec.h"
#include "../tuner/tuner.h"
#include "../fmxmit/xmit_inc.h"
#include "autoscan.h"
#include "autoscan_score.h"

#define AS_START		25		/* ticks: the codec and tuner start up */
#define AS_SETTLE		3		/* after tuning */
#define AS_QUICK		6		/* measuring, first pass */
#define AS_LONG			20		/* measuring, second pass */
#define AS_LOCKS		3		/* locks in a row: a station */

enum { AS_WAIT, AS_TUNED, AS_MEASURE, AS_DONE };

#pragma DATA_SECTION(AutoscanGlobals, ".autoscan_global")
st_AUTOSCAN AutoscanGlobals;

#pragma DATA_SECTION(as, ".autoscan_global")
static struct
{
	int			state, wait, locks;
	int			pass;			/* 0 all channels, 1 the best */
	int			at;				/* channel, or index in best */
	int			channel;		/* tuned one */
	AS_SCORE	score;
} as;

#pragma CODE_SECTION(_tune, ".autoscan_code")
static void _tune(void)
{
	as.channel = as.pass ? as.score.best[as.at] : as.at;
	TUNER_tune(TUNER_SET, MAX_CHANNEL - 2 * as.channel);
	as.state = AS_TUNED;
	as.wait = AS_SETTLE;
}

#pragma CODE_SECTION(AUTOSCAN_init, ".autoscan_code")
///
/// Function starts the search: tuner on, its sound to the codec.
///
void AUTOSCAN_init(void)
{
	if(sysFlag2 & F_SYS_ENHANCEDMYFI)
	{
		MAX_CHANNEL = MAX_CHANNEL2;
		MIN_CHANNEL = MIN_CHANNEL2;
		CHANNELCOUNT = CHANNELCOUNT_2;
	}
	else
	{
		MAX_CHANNEL = MAX_CHANNEL1;
		MIN_CHANNEL = MIN_CHANNEL1;
		CHANNELCOUNT = CHANNELCOUNT_1;
	}
	TUNER_control(1);
	SYS_clockSetup(CLOCK_FMTUNER);

	AutoscanGlobals.Enable = 0;
	as.pass = 0;
	as.at = 0;
	as.channel = 0;
	as_clear(&as.score, CHANNELCOUNT);

	TUNER_initFIR();
	SYS_delayMicrosecond(200000);
	TUNER_tune(TUNER_SET, MAX_CHANNEL);
	SYS_delayMicrosecond(200000);
	TUNER_tune(TUNER_SET, MAX_CHANNEL);

	CODEC_setHandle(CODEC_autoscanPcmGet, CODEC_autoscanPcmPut, NULL, NULL);
	CODEC_config(COP_AUTOSCAN);
	as.state = AS_WAIT;
	as.wait = AS_START;
}

#pragma CODE_SECTION(AUTOSCAN_stop, ".autoscan_code")
///
/// Function ends the search.
///
void AUTOSCAN_stop(void)
{
	AutoscanGlobals.Enable = 0;
	CODEC_setHandle(NULL, NULL, NULL, NULL);
	CODEC_config(COP_POWERDOWN);
}

#pragma CODE_SECTION(_result, ".autoscan_code")
// Function takes the measurement of the tuned channel (interrupt stopped).
static void _result(void)
{
	AutoscanGlobals.Enable = 0;
	as_result(&as.score, as.channel, AutoscanGlobals.Energy, AutoscanGlobals.Diff,
			  AutoscanGlobals.Frames, as.locks >= AS_LOCKS);
}

#pragma CODE_SECTION(AUTOSCAN_scan, ".autoscan_code")
///
/// Function is the search's step, every 20 ms.
///
/// @param channel
///			The channel being tried; at the end the chosen one.
/// @return
///			TRUE when the search is over.
///
BOOL AUTOSCAN_scan(int * channel)
{
	if(as.state == AS_DONE)
	{
		*channel = as.channel;
		return TRUE;
	}

	if(as.state == AS_MEASURE)
	{
		if(TUNER__spiReadStatus() & TUNER_STATUS_LOCKED) { if(as.locks < AS_LOCKS) as.locks++; }
		else if(as.locks < AS_LOCKS) as.locks = 0;
	}

	if(--as.wait > 0)
	{
		*channel = as.channel;
		return FALSE;
	}

	switch(as.state)
	{
	case AS_WAIT:
		_tune();
		break;

	case AS_TUNED:
		AutoscanGlobals.Energy = 0;
		AutoscanGlobals.Diff = 0;
		AutoscanGlobals.Frames = 0;
		AutoscanGlobals.Last = 0;
		AutoscanGlobals.Enable = 1;
		as.locks = 0;
		as.wait = as.pass ? AS_LONG : AS_QUICK;
		as.state = AS_MEASURE;
		break;

	case AS_MEASURE:
		_result();
		as.at++;
		if(as.pass == 0 && as.at >= CHANNELCOUNT)
		{
			as_best(&as.score);
			as.pass = 1;
			as.at = 0;
		}
		if(as.pass == 1 && as.at >= as.score.nbest)
		{
			as.channel = as_choose(&as.score);
			TUNER_tune(TUNER_SET, MAX_CHANNEL - 2 * as.channel);
			AUTOSCAN_stop();
			as.state = AS_DONE;
			*channel = as.channel;
			return TRUE;
		}
		_tune();
		break;
	}
	*channel = as.channel;
	return FALSE;
}

extern void AUTOSCAN_sums(int *, int *, int, int *, unsigned long *);

#pragma CODE_SECTION(AUTOSCAN_genMetrics, ".autoscan_code")
///
/// Function adds one block of sound to the measurement (PCM interrupt).
/// One output block is at most 64 samples per channel.
///
void AUTOSCAN_genMetrics(st_AUTOSCAN * g)
{
	unsigned long	s[2];

	if(!g->Enable) return;
	s[0] = s[1] = 0;
	AUTOSCAN_sums(g->pLeftInput, g->pRightInput, AS_BLOCK, &g->Last, s);	/* AUTOSCAN_loop.asm */
	if(g->Frames < AS_MAXFRAMES)
	{
		g->Energy += s[0] >> 4;
		g->Diff += s[1] >> 2;			/* y was halved: back to the same scale */
		g->Frames++;
	}
}
