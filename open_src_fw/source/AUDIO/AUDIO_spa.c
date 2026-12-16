/* AUDIO_spa.c - bobris: Tools > Spectrum, the analysis.

   The mic's 44117.6 Hz samples come in 64 at a time (SPA_pcm, the codec's
   PCM get handle, set up by MENU__spectrum.c) into a 1024-sample window
   (23 ms); then they are let go until SPA_look (every 40 ms, from the
   screen) has analysed the window: a 1024-point real FFT (a 512-point
   complex one and a split step), a Hann window after it, the power in 20
   bands (86 Hz to 16 kHz, a third of an octave each) and the level of each
   in quarter dB, 0 = a full-scale sine. gen_spa.py has the method and the
   same in Python, bit for bit (tools/sim54/spa.py checks it); the loops
   are in AUDIO_sparun.asm.

   Memory: the window (.spa_global, 1 K words) is in on-chip RAM below
   8000h, in the IDATA union like the guitar tuner's (the interrupt writes
   it in whatever task it comes in). The twiddle table and the band powers
   (.spa_sram) are used by the UI task only and sit in external SRAM data,
   in a union with the tuner's tables. Runs only while no codec does.
   Code in SRAM3 (.sram3_resident): SRAM0 is full.

   Copyright (c) 2026 bobris. Same licence as the rest of the firmware. */
#include "audio_spa.h"

extern void		SPA_take(const int * src, int * dst, int n);
extern unsigned	SPA_peak(const int * x, int n);
extern void		SPA_bitrev(int * x, int sh);
extern void		SPA_fft(int * x, const int * tw);
extern void		SPA_split(int * x, const int * tw);
extern void		SPA_bands(const int * x, const int * edges, long * p, int nb);

typedef struct
{
	int				work[SPA_N];	/* the window, then the FFT in place */
	volatile int	fill;			/* samples in the window */
	volatile int	ready;			/* full, waiting for SPA_look */
} SPA_BUF;

typedef struct
{
	long	p[SPA_BANDS];			/* band powers (even address) */
	int		tw[SPA_N];				/* cos, sin of 2 pi k / 1024, k < 512 */
} SPA_TAB;

#pragma DATA_SECTION(spa, ".spa_global")
static SPA_BUF spa;
#pragma DATA_SECTION(spt, ".spa_sram")
static SPA_TAB spt;

static const int		spaQ[SPA_N / 4 + 1] = SPA_QCOS;
static const int		spaEdges[SPA_BANDS + 1] = SPA_EDGES;
static const unsigned char spaLog[64] = SPA_LOG;

#pragma CODE_SECTION(SPA_reset, ".sram3_resident")
/* Start again (before the mic is switched on). */
void SPA_reset(void)
{
	int k;
	for(k = 0; k < SPA_N / 2; k++)
	{
		if(k <= SPA_N / 4)
		{
			spt.tw[2 * k] = spaQ[k];
			spt.tw[2 * k + 1] = spaQ[SPA_N / 4 - k];
		}
		else
		{
			spt.tw[2 * k] = -spaQ[SPA_N / 2 - k];
			spt.tw[2 * k + 1] = spaQ[k - SPA_N / 4];
		}
	}
	spa.fill = 0;
	spa.ready = 0;
}

#pragma CODE_SECTION(SPA_pcm, ".sram3_resident")
/* The codec's PCM get handle: buf has len words, the left (mic) channel
   in the first half. */
void SPA_pcm(int * buf, int len)
{
	int n = len >> 1;
	if(spa.ready) return;
	if(n > SPA_N - spa.fill) n = SPA_N - spa.fill;
	SPA_take(buf, spa.work + spa.fill, n);
	spa.fill += n;
	if(spa.fill >= SPA_N) spa.ready = 1;
}

#pragma CODE_SECTION(_spaDb, ".sram3_resident")
/* Quarter dB of band power p after a shift of sh, 0 = full scale. */
static int _spaDb(long p, int sh)
{
	int		e, m, d;
	long	l2;
	if(p <= 0) return SPA_DB_FLOOR;
	e = 30;
	while(!(p & (1L << e))) e--;
	if(e >= 6) m = (int)(p >> (e - 6)) & 63;
	else m = (int)(p << (6 - e)) & 63;
	l2 = (long)e * 256 + spaLog[m] - 512L * sh;
	d = (int)((l2 * 3083 + 32768L) >> 16) - SPA_REF;
	return (d < SPA_DB_FLOOR) ? SPA_DB_FLOOR : d;
}

#pragma CODE_SECTION(SPA_look, ".sram3_resident")
/* If a window is full: analyse it, level[b] = quarter dB, start the next. */
int SPA_look(int * level)
{
	unsigned	pk;
	int			sh, b;
	if(!spa.ready) return 0;
	pk = SPA_peak(spa.work, SPA_N);
	sh = SPA_SH_MAX;
	while((sh > -1) && (((unsigned long)pk << sh) >= 0x4000UL)) sh--;
	SPA_bitrev(spa.work, sh);
	SPA_fft(spa.work, spt.tw);
	SPA_split(spa.work, spt.tw);
	spa.work[0] = (int)(((long)spa.work[0] + spa.work[1]) >> 1);
	spa.work[1] = 0;
	SPA_bands(spa.work, spaEdges, spt.p, SPA_BANDS);
	for(b = 0; b < SPA_BANDS; b++) level[b] = _spaDb(spt.p[b], sh);
	spa.fill = 0;
	spa.ready = 0;
	return 1;
}
