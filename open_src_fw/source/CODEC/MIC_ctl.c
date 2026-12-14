/* MIC_ctl.c - bobris: the mic clean-up of MIC=clean, one 64-sample block
   at a time (CODEC_recordHdl.c calls it in place of CODEC_micLPF):

   1. MIC_cancel: the 689 Hz whine of the player's own block activity,
      learnt as a whole 64-sample block and subtracted.
   2. MIC_hum: a hum near 120 Hz (odd harmonics) from the mic circuit,
      learnt with sine and cosine weights; its frequency is followed here.
   3. AEQ_band: an 80 Hz high-pass (the EQ's biquad).
   4. MIC_fir: Neuros's low-pass.
   5. A delay of about 150 ms in the SRAM heap: the mic hears the stop
      button (a click on the press, ~100 ms before the release that stops
      the recording, and one on the release). The last 150 ms before a stop
      or a pause are never handed to the encoder, and neither are the first
      150 ms of a recording or after a pause (the ring fills again), so the
      start and resume presses stay out too. Without room in the heap
      (GEN_malloc), smaller rings are tried, then none.

   Both cancellers learn only in quiet blocks, so speech does not leak into
   what they subtract: the block energy smoothed over about 16 blocks
   (23 ms) within 6 dB of the noise floor. A gate on each block alone
   biased the hum weights low (blocks where hum and noise add up were
   left out). The assembly is in MIC_clean.asm, the tables in MIC_coef.asm
   (gen_miccoef.py).

   Copyright (c) 2026 bobris. Same licence as the rest of the firmware. */
#include "../generic/generic.h"

extern long MIC_cancel(int * buf, long * tpl, long gate);
extern void MIC_hum(int * buf, long * st, const int * tab, int learn);
extern void MIC_fir(int * buf, int * hist, const int * co);
extern void AEQ_band(int * buf, int n, int * st, const int * co);
extern void MIC_coefTable(void);		/* program memory, MIC_coef.asm */

#define MIC_N			64				/* samples per block */
#define MIC_COEFS		(10 + 22 + 320)	/* high-pass, low-pass, sine */
#define MIC_GATE_MAX	4000000L		/* never learn above rms 2000 */

/* The hum: 2^32 f / 44100. Followed between 110 and 130 Hz. */
#define HUM_STEP		11716313L		/* 120.302 Hz */
#define HUM_STEP_MIN	10712965L		/* 110 Hz */
#define HUM_STEP_MAX	12660776L		/* 130 Hz */
/* Every HUM_SPAN quiet blocks the turn of the fundamental's weights says
   how far off the frequency is: a turn of d radians over HUM_SPAN blocks
   is d * 2^32 / (2 pi HUM_SPAN 64) in steps; a fraction 0.15 of that is
   applied (HUM_GAIN = 0.15 * 2^32 / (2 pi 128 64), for d in Q12). */
#define HUM_SPAN		128
#define HUM_GAIN		12516L
#define HUM_MIN_DOT		16384L			/* |w1| below 2 LSB: nothing to follow */

/* The delay ring, in 64-sample blocks: 104 = 151 ms, then smaller. */
static const unsigned short micRingTry[3] = { 104, 80, 52 };

#pragma DATA_SECTION(micTpl,	".encoder_global")
#pragma DATA_SECTION(micHum,	".encoder_global")
#pragma DATA_SECTION(micEs,		".encoder_global")
#pragma DATA_SECTION(micFloor,	".encoder_global")
#pragma DATA_SECTION(micHist,	".encoder_global")
#pragma DATA_SECTION(micCo,		".encoder_global")
#pragma DATA_SECTION(micHp,		".encoder_global")
#pragma DATA_SECTION(micRef,	".encoder_global")
#pragma DATA_SECTION(micSpan,	".encoder_global")
#pragma DATA_SECTION(micOut,	".encoder_global")
#pragma DATA_SECTION(micRingN,	".encoder_global")
#pragma DATA_SECTION(micRingPos,".encoder_global")
#pragma DATA_SECTION(micRingFill,".encoder_global")
#pragma DATA_SECTION(micPaused,	".encoder_global")
long micTpl[MIC_N];		// the learnt block, samples << 16
long micHum[11];		// MIC_hum's state, see MIC_clean.asm
long micEs;				// smoothed block energy, -1: none yet
long micFloor;			// noise floor: lowest micEs, rising slowly
int  micHist[85];		// FIR history (21) + block (64)
int  micCo[MIC_COEFS];	// high-pass (10), low-pass (22), sine (320)
int  micHp[6];			// high-pass state
int  micRef[2];			// fundamental's weights at the last look
int  micSpan;			// quiet blocks since then
int  micOut[MIC_N];		// the delayed block handed to the encoder
int  micRingN;			// blocks in the ring
int  micRingPos;		// next block to read, then write
int  micRingFill;		// blocks in the ring since the start or a pause
int  micPaused;
/* Not in the overlay: MIC_close may run after a line-in or FM recording,
   so this must be 0 unless MIC_reset allocated it. */
unsigned long micRing = 0;

#pragma CODE_SECTION(MIC_reset,	".encoder_code")
#pragma CODE_SECTION(_follow,	".encoder_code")
#pragma CODE_SECTION(MIC_block,	".encoder_code")

#ifdef MIC_TAP
int  MIC_tap[4 * MIC_N];	// tools/sim54 bench "mic": the block after each step
int  MIC_learn;
static void _tap(int k, const int * buf)
{
	int i;
	for(i = 0; i < MIC_N; i++) MIC_tap[k * MIC_N + i] = buf[i];
}
#endif

void MIC_close(void);

void MIC_reset(void)
{
	int i;

	GEN_zeroOut((UINT16 *)micTpl, sizeof(micTpl));
	GEN_zeroOut((UINT16 *)micHum, sizeof(micHum));
	GEN_zeroOut((UINT16 *)micHist, sizeof(micHist));
	GEN_zeroOut((UINT16 *)micHp, sizeof(micHp));
	GEN_readXdata((unsigned long)MIC_coefTable, (USHORT *)micCo, MIC_COEFS);
	micHum[1] = HUM_STEP;
	micEs = -1;
	micFloor = 0x7FFFFFFFL;
	micRef[0] = micRef[1] = 0;
	micSpan = 0;
	MIC_close();
	for(i = 0; i < 3 && 0L == micRing; i++)
	{
		micRingN = micRingTry[i];
		micRing = GEN_malloc(micRingN * MIC_N);
	}
	micRingPos = micRingFill = 0;
	micPaused = 0;
}

/* Give the delay ring back to the SRAM heap (ENCODER_releaseObj). Resident
   (.text): the encoder overlay may be gone by then. */
void MIC_close(void)
{
	if(0L != micRing) GEN_free(micRing);
	micRing = 0L;
}

/* Follow the hum's frequency: the fundamental's weights turn when it is
   off. The turn's tangent is cross / dot of the old and new weights. */
static void _follow(void)
{
	int *	w = (int *)micHum + 16;		/* c1, s1 as words */
	long	cross, dot, d, s;

	if(++micSpan < HUM_SPAN) return;
	micSpan = 0;
	cross = (long)micRef[0] * w[1] - (long)micRef[1] * w[0];
	dot = (long)micRef[0] * w[0] + (long)micRef[1] * w[1];
	micRef[0] = w[0];
	micRef[1] = w[1];
	if(dot < HUM_MIN_DOT) return;
	d = cross / (dot >> 12);			/* tan(turn), Q12 */
	if(d > 4096) d = 4096;
	if(d < -4096) d = -4096;
	s = micHum[1] - ((d * HUM_GAIN) >> 12);
	if(s < HUM_STEP_MIN) s = HUM_STEP_MIN;
	if(s > HUM_STEP_MAX) s = HUM_STEP_MAX;
	micHum[1] = s;
}

/* One 64-sample block, in place. Returns the block to hand to the encoder
   (buf, or the one from 150 ms ago), or 0: nothing yet (the ring fills). */
int * MIC_block(int * buf, int paused)
{
	long	gate, m;
	int		learn;

	gate = micFloor < MIC_GATE_MAX / 4 ? micFloor * 4 : MIC_GATE_MAX;
	learn = micEs >= 0 && micEs < gate;
	m = MIC_cancel(buf, micTpl, learn ? 0x7FFFFFFFL : 0L);
	micEs = micEs < 0 ? m : micEs + ((m - micEs) >> 4);
	if(micEs < micFloor) micFloor = micEs;
	else if(micFloor < 0x7F000000L) micFloor += (micFloor >> 11) + 1;
#ifdef MIC_TAP
	MIC_learn = learn;
	_tap(0, buf);
#endif
	MIC_hum(buf, micHum, micCo + 32, learn);
	if(learn) _follow();
#ifdef MIC_TAP
	_tap(1, buf);
#endif
	AEQ_band(buf, MIC_N, micHp, micCo);
#ifdef MIC_TAP
	_tap(2, buf);
#endif
	MIC_fir(buf, micHist, micCo + 10);
#ifdef MIC_TAP
	_tap(3, buf);
#endif
	if(0L == micRing) return buf;
	if(paused) micRingFill = 0;			/* refill after the pause */
	GEN_readXdata(micRing + (unsigned long)micRingPos * MIC_N, (USHORT *)micOut, MIC_N);
	GEN_writeXdata(micRing + (unsigned long)micRingPos * MIC_N, (USHORT *)buf, MIC_N);
	if(++micRingPos == micRingN) micRingPos = 0;
	if(paused) return micOut;			/* the encoder throws it away */
	if(micRingFill < micRingN)
	{
		micRingFill++;
		return 0;
	}
	return micOut;
}
