/* audio_metro.h - bobris: the metronome's click maker (AUDIO_metro.c).
   Copyright (c) 2026 bobris. Same licence as the rest of the firmware. */
#ifndef AUDIO_METRO_H
#define AUDIO_METRO_H

typedef struct
{
	int		y1, y2;		/* resonator state (y1 first: DELAY moves it to y2) */
	int		a1, a2;		/* 2 r cos w (Q14), r^2 (Q15) */
} MET_OSC;

typedef struct
{
	long		acc;		/* beat phase (even address) */
	MET_OSC		osc;
	int			left;		/* click samples still to go */
	int			beat;		/* beat in the bar of the last click, 0 = accent */
	volatile unsigned count;	/* clicks so far */
	volatile unsigned frames;	/* codec frames so far (64 samples, 1.45 ms) */
	volatile int bpm;		/* set by the screen */
	volatile int beats;		/* per bar, 1 = no accent */
	volatile int run;		/* clicking */
	volatile int sync;		/* next frame: a downbeat at once */
} MET_STATE;

extern MET_STATE met;

void	MET_reset(void);
void	MET_put(int * buf, int len);
void	MET_tone(int * left, int n, MET_OSC * osc);	/* AUDIO_metrun.asm */
#endif
