/* audio_spa.h - bobris: the spectrum analyzer's FFT (AUDIO_spa.c).
   Copyright (c) 2026 bobris. Same licence as the rest of the firmware. */
#ifndef AUDIO_SPA_H
#define AUDIO_SPA_H
#include "audio_spacoef.h"

void	SPA_reset(void);
void	SPA_pcm(int * buf, int len);
int		SPA_look(int * level);	/* 1: level[SPA_BANDS] new, quarter dB */
#endif
