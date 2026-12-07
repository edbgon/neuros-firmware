/*****************************************************************************
    AUDIO_src.c - bobris: sample-rate converter, replacing TI's SRC from
    utils_far.lib.

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.

    Used for playback (the file's rate, 8 to 48 kHz, into 44.1 kHz) and WAV
    recording (44.1 kHz into 8, 44.1 or 48 kHz). The same rates in and out
    are a plain copy. Otherwise each output sample comes from a 24-tap
    windowed-sinc kernel at its position between the inputs (32 phases,
    linear interpolation between them; gen_srccoef.py: about -75 dB THD+N
    at 1 kHz). Recording at 8 kHz first runs an 8th-order low-pass at
    3.5 kHz over the 44.1 kHz input (on the equaliser's biquad loop).

    Streaming, as the callers use it: setOutput gives a buffer to fill
    (outSize samples), setInput a block of inSize samples; apply works until
    the input block is used up or the output buffer is full. Left and right
    are separate objects fed the same way, so they stay in step.
 *****************************************************************************/
#include "../system/sys_hardware.h"
#include "../generic/generic.h"
#include "../system/sys_main.h"
#include "../system/sys_assert.h"
#include "audio_src.h"

extern const int ASRC_kernel[ASRC_PHASES + 1][ASRC_TAPS];
extern const int ASRC_lowpass8k[4][10];
extern int ASRC_run(ASRC * s);		/* AUDIO_srcdot.asm: 1 = input block used up */
extern void AEQ_band(int * buf, int n, void * st, const int * co);	/* AUDIO_eqband.asm */

#pragma CODE_SECTION(setStep, ".audio_code")
static void setStep(ASRC * s)
{
	s->step = (unsigned long)(((unsigned long)s->inRate << 16) / (unsigned long)s->outRate);
	s->copy = (s->inRate == s->outRate);
}

#pragma CODE_SECTION(ASRC_init, ".audio_code")
void ASRC_init(ASRC * s, int inSize, int outSize, long inRate, long outRate)
{
	// ASRC_run (assembly) reads these fields at fixed offsets
	if((int *)&s->inSize - (int *)s != 2 || (int *)&s->outPos - (int *)s != 5 ||
	   (int *)&s->step - (int *)s != 10 || (int *)&s->t - (int *)s != 12 ||
	   (int *)&s->edge[0] - (int *)s != 39)
		SYS_die(SYS_ERR | 0x7D0);
	GEN_zeroOut((UINT16 *)s, sizeof(ASRC));
	s->inSize = inSize;
	s->outSize = outSize;
	s->outPos = outSize;		// nothing to fill until setOutput
	s->inPos = inSize;			// no input yet
	s->inRate = inRate;
	s->outRate = outRate;
	s->lowpass = (outRate <= 8000L && inRate > 3L * outRate);
	setStep(s);
}

#pragma CODE_SECTION(ASRC_setInputRate, ".saram0_3_resident")
void ASRC_setInputRate(ASRC * s, long rate)
{
	if(rate <= 0) return;
	s->inRate = rate;
	setStep(s);
}

#pragma CODE_SECTION(ASRC_setOutput, ".saram0_3_resident")
void ASRC_setOutput(ASRC * s, int * out)
{
	s->out = out;
	s->outPos = 0;
}

#pragma CODE_SECTION(ASRC_setInput, ".saram0_3_resident")
void ASRC_setInput(ASRC * s, int * in)
{
	int i;

	if(s->lowpass)
	{
		int b;
		for(b = 0; b < 4; b++) AEQ_band(in, s->inSize, s->lp[b], ASRC_lowpass8k[b]);
	}
	s->in = in;
	s->inPos = 0;
	// window across the block boundary: the last TAPS-1 inputs of the
	// previous block, then the first TAPS-1 of this one
	for(i = 0; i < ASRC_TAPS - 1; i++)
	{
		s->edge[i] = s->hist[i];
		s->edge[ASRC_TAPS - 1 + i] = in[i];
	}
}

#pragma CODE_SECTION(ASRC_isInputBufferEmpty, ".saram0_3_resident")
int ASRC_isInputBufferEmpty(const ASRC * s)
{
	return s->inPos >= s->inSize;
}

#pragma CODE_SECTION(ASRC_isOutputBufferFull, ".saram0_3_resident")
int ASRC_isOutputBufferFull(const ASRC * s)
{
	return s->outPos >= s->outSize;
}

#pragma CODE_SECTION(ASRC_apply, ".saram0_3_resident")
void ASRC_apply(ASRC * s)
{
	if(s->inPos >= s->inSize || s->outPos >= s->outSize) return;

	if(s->copy)
	{
		int n = s->inSize - s->inPos, room = s->outSize - s->outPos, i;
		if(n > room) n = room;
		for(i = 0; i < n; i++) s->out[s->outPos + i] = s->in[s->inPos + i];
		s->inPos += n;
		s->outPos += n;
	}
	else if(ASRC_run(s))
		s->inPos = s->inSize;				// block used up

	if(s->inPos >= s->inSize)
	{
		int i;
		// keep the block's last inputs for the next window; the position
		// continues into the next block
		for(i = 0; i < ASRC_TAPS - 1; i++) s->hist[i] = s->in[s->inSize - (ASRC_TAPS - 1) + i];
		if(!s->copy) s->t -= (unsigned long)s->inSize << 16;
	}
}
ASRC LeftSRC, RightSRC;			/* set up by ASRC_init (AUDIO_control.c) */
