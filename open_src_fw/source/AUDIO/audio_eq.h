/*****************************************************************************
    audio_eq.h - bobris: five-band equaliser (AUDIO_eq.c).

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
 *****************************************************************************/
#ifndef AUDIO_EQ_H
#define AUDIO_EQ_H

void AEQ_reset(void);					// clear the filter state (new track)
void AEQ_setGains(const int * gains);	// 5 bands, dB, -15..15; ramps there
void AEQ_apply(int ch, int * buf, int n);	// ch 0 (first), then 1; in place

#endif
