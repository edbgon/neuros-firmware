/* AUDIO_metro.c - bobris: Tools > Metronome, the clicks.

   MET_put is the codec's PCM put handle (set up by MENU__metro.c, codec in
   music mode with no decoder): every 1.45 ms it fills one frame, 64 left
   then 64 right samples. A click is a damped sine (AUDIO_metrun.asm) that
   starts at the exact sample of the beat: per sample acc += bpm * 272 and
   a beat comes where acc reaches 60 s * 12 MHz (the codec runs at
   12 MHz / 272). gen_metro.py has the same in Python, bit for bit
   (tools/sim54/metro.py checks it).

   Memory: the state (.met_global) is in on-chip RAM below 8000h, in the
   IDATA union with the encoder's data like the guitar tuner's: the codec
   interrupt uses it whatever task it comes in. The screen sets bpm, beats,
   run and sync (single words) and reads beat, count and frames.

   Copyright (c) 2026 bobris. Same licence as the rest of the firmware. */
#include "audio_metro.h"
#include "audio_metcoef.h"

#define MET_BLK		64		/* samples per channel per frame */

#pragma DATA_SECTION(met, ".met_global")
MET_STATE met;

#pragma CODE_SECTION(MET_reset, ".menu_code")
/* Silence, not clicking; keeps bpm and beats. */
void MET_reset(void)
{
	met.run = 0;
	met.sync = 0;
	met.acc = 0;
	met.osc.y1 = met.osc.y2 = 0;
	met.osc.a1 = met.osc.a2 = 0;
	met.left = 0;
	met.beat = 0;
	met.count = 0;
	met.frames = 0;
}

#pragma CODE_SECTION(_metRender, ".menu_code")
/* m samples at out (the right channel MET_BLK further on). */
static void _metRender(int * out, int m)
{
	int r;
	while(m > 0)
	{
		r = m;
		if((met.left > 0) && (met.left < r)) r = met.left;
		MET_tone(out, r, &met.osc);
		if(met.left > 0)
		{
			met.left -= r;
			if(0 == met.left) met.osc.y1 = met.osc.y2 = 0;
		}
		out += r;
		m -= r;
	}
}

#pragma CODE_SECTION(_metTrigger, ".menu_code")
static void _metTrigger(void)
{
	int b = met.beat + 1;
	if(b >= met.beats) b = 0;
	met.beat = b;
	met.osc.y1 = 0;
	if((0 == b) && (met.beats > 1))
	{
		met.osc.y2 = -MET_ACC_B;
		met.osc.a1 = MET_ACC_A1;
		met.osc.a2 = MET_ACC_A2;
	}
	else
	{
		met.osc.y2 = -MET_BEAT_B;
		met.osc.a1 = MET_BEAT_A1;
		met.osc.a2 = MET_BEAT_A2;
	}
	met.left = MET_CLICK_N;
	met.count++;
}

#pragma CODE_SECTION(MET_put, ".menu_code")
/* The codec's PCM put handle: buf has len (128) words, left then right. */
void MET_put(int * buf, int len)
{
	int		pos = 0, n;
	long	step, k;

	(void)len;
	met.frames++;
	if(met.sync)
	{
		met.sync = 0;
		met.acc = MET_PERIOD - 1;
		met.beat = met.beats - 1;
	}
	while(pos < MET_BLK)
	{
		n = MET_BLK - pos;
		if(met.run)
		{
			step = (long)met.bpm * MET_FSNUM;
			k = (MET_PERIOD - met.acc + step - 1) / step;	/* >= 1 */
			if(k <= n)
			{
				_metRender(buf + pos, (int)k - 1);
				met.acc += k * step - MET_PERIOD;
				_metTrigger();
				pos += (int)k - 1;
				_metRender(buf + pos, 1);
				pos++;
				continue;
			}
			met.acc += n * step;
		}
		_metRender(buf + pos, n);
		pos += n;
	}
}
