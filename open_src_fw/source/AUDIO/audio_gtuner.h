/* audio_gtuner.h - bobris: the guitar tuner's pitch finder (AUDIO_gtuner.c).
   Copyright (c) 2026 bobris. Same licence as the rest of the firmware. */
#ifndef AUDIO_GTUNER_H
#define AUDIO_GTUNER_H

void		GTU_reset(void);
void		GTU_pcm(int * buf, int len);
unsigned	GTU_detect(unsigned * raw, unsigned long * level);
int			GTU_note(unsigned p, int * cents10);
unsigned	GTU_hz10(unsigned p);

#endif
