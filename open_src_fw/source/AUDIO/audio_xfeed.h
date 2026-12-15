/*****************************************************************************
    audio_xfeed.h - bobris: headphone crossfeed (AUDIO_xfeed.c).

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
 *****************************************************************************/
#ifndef AUDIO_XFEED_H
#define AUDIO_XFEED_H

void AXF_reset(void);					// new track: start the filters again
void AXF_apply(int * L, int * R, int n);	// both channels in place, n <= 64

#endif
