/* audio_metcoef.h - made by gen_metro.py, do not edit.
   The metronome's clicks and timing (AUDIO_metro.c). */
#ifndef AUDIO_METCOEF_H
#define AUDIO_METCOEF_H
#define MET_FSNUM	272		/* per sample: acc += bpm * MET_FSNUM */
#define MET_PERIOD	720000000L	/* acc at a beat: 60 s * 12 MHz */
#define MET_CLICK_N	1765		/* click length, samples */
#define MET_BPM_MIN	40
#define MET_BPM_MAX	240
/* acc: 1760 Hz, peak about 16000 */
#define MET_ACC_A1	31600
#define MET_ACC_A2	32472
#define MET_ACC_B	4005
/* beat: 1320 Hz, peak about 11000 */
#define MET_BEAT_A1	32045
#define MET_BEAT_A2	32472
#define MET_BEAT_B	2074
#endif
