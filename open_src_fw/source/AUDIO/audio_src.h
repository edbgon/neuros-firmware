/*****************************************************************************
    audio_src.h - bobris: sample-rate converter (AUDIO_src.c).

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
 *****************************************************************************/
#ifndef AUDIO_SRC_H
#define AUDIO_SRC_H

#define ASRC_TAPS	24
#define ASRC_PHASES	32

typedef struct
{
	int *			in;
	int *			out;
	int				inSize, outSize;
	int				inPos, outPos;
	long			inRate, outRate;
	unsigned long	step;			/* input samples per output, 16.16 */
	unsigned long	t;				/* next output's position in the block, 16.16 */
	int				copy;			/* same rate in and out */
	int				lowpass;		/* 8 kHz out: low-pass the input first */
	int				hist[ASRC_TAPS - 1];
	int				edge[2 * (ASRC_TAPS - 1)];
	int				lp[4][6];		/* low-pass biquad states (AUDIO_eqband.asm) */
} ASRC;

extern ASRC LeftSRC, RightSRC;

void	ASRC_init(ASRC * s, int inSize, int outSize, long inRate, long outRate);
void	ASRC_setInputRate(ASRC * s, long rate);
void	ASRC_setInput(ASRC * s, int * in);
void	ASRC_setOutput(ASRC * s, int * out);
void	ASRC_apply(ASRC * s);
int		ASRC_isInputBufferEmpty(const ASRC * s);
int		ASRC_isOutputBufferFull(const ASRC * s);

#endif
