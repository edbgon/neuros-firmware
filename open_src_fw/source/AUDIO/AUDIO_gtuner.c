/* AUDIO_gtuner.c - bobris: Xtra Gear > Guitar Tuner, the pitch finder.

   The mic's 44117.6 Hz samples come in 64 at a time (GTU_pcm, from the
   codec's input interrupt, set up by MENU__gtuner.c); they are taken down
   to 11029.4 Hz with a 7 Hz high-pass and a 1 kHz low-pass and collected
   into one 112 ms window; then they only run through the filters until
   GTU_detect (every 60 ms) has looked at the window (YIN:
   the difference function, its cumulative mean, the first dip under 0.15,
   a parabola through the minimum) and gives the period in 1/256 samples.
   gen_gtnotes.py has the whole method and the same in Python, bit for bit
   (tools/sim54/gtuner.py checks it); the sample loops are in
   AUDIO_gtrun.asm.

   Memory: the window and the filters (.gtu_global, 1.3 K words) are in
   on-chip RAM below 8000h, shared with the encoder's data (the IDATA
   union in Neuros200.cmd): the interrupt writes them in whatever task it
   comes in, and above 8000h a task sees on-chip or external RAM by its own
   DROM setting (SYS_hook.c), the UI tasks external. The difference tables
   (.gtu_sram, 804 words) are used by the UI task only and sit in the
   external SRAM data (SRAMDATA). The tuner runs only while no codec does.

   Copyright (c) 2026 bobris. Same licence as the rest of the firmware. */
#include "audio_gtuner.h"
#include "audio_gtnotes.h"

typedef struct
{
	long	dc;			/* high-pass state, Q16 (even address) */
	int		l1, l2;		/* low-pass states */
	int		k;			/* low-pass coefficient, Q15 */
} GTU_FILT;

extern void GTU_decim(const int * in, int * out, int n4, GTU_FILT * f);
extern long GTU_copy(const int * src, int * dst, int n);
extern void GTU_diff(const int * w, long * D, int negsh);

#define GTU_LEARN_SH	6		/* learn the noise only while sh <= this */

typedef struct
{
	GTU_FILT	f;
	int			work[GTU_NF];		/* the window */
	int			spare[16];			/* output while the window waits */
} GTU_BUF;

typedef struct
{
	long		D[GTU_TMAX + 1];	/* difference function, D[0] unused */
	long		Dn[GTU_TMAX + 1];	/* the noise's own, at sh = 0 */
} GTU_TAB;

#pragma DATA_SECTION(gtu, ".gtu_global")
static GTU_BUF gtu;
#pragma DATA_SECTION(gtd, ".gtu_sram")
static GTU_TAB gtd;

static volatile int		gtuFill;	/* samples in the window */
static volatile int		gtuReady;	/* the window is full, waiting */
static volatile int		gtuBlocks;	/* 64-sample blocks so far, up to GTU_WARMUP */
static unsigned long	gtuFloor;	/* the noise's E */
static unsigned			gtuHist[3];	/* last periods found */
static int				gtuHistN;
static int				gtuMiss;	/* looks in a row without a note */
static const unsigned	gtuPn[GTU_NOTES] = GTU_PERIODS;

#pragma CODE_SECTION(GTU_reset, ".menu_code")
/* Start again (before the mic is switched on). */
void GTU_reset(void)
{
	int i;
	for(i = 0; i <= GTU_TMAX; i++) gtd.Dn[i] = 0;
	gtu.f.dc = 0;
	gtu.f.l1 = gtu.f.l2 = 0;
	gtu.f.k = GTU_LP_K;
	gtuFill = 0;
	gtuReady = 0;
	gtuBlocks = 0;
	gtuFloor = GTU_GATE / 16;
	gtuHistN = 0;
	gtuMiss = 0;
}

#pragma CODE_SECTION(GTU_pcm, ".menu_code")
/* The codec's PCM get handle: buf has len words, the left (mic) channel
   in the first half. 64 samples give 16 (the window holds a whole number
   of them). */
void GTU_pcm(int * buf, int len)
{
	int n4 = len >> 3;
	if(gtuReady) GTU_decim(buf, gtu.spare, n4, &gtu.f);
	else
	{
		GTU_decim(buf, gtu.work + gtuFill, n4, &gtu.f);
		gtuFill += n4;
		if(gtuFill >= GTU_NF) gtuReady = 1;
	}
	if(gtuBlocks < GTU_WARMUP) gtuBlocks++;
}

#pragma CODE_SECTION(_gtuRaw, ".menu_code")
/* The period (Q8) of the window, or 0. */
static unsigned _gtuRaw(unsigned long * level)
{
	unsigned long	e, v, cum;
	int				sh, t, learn;
	long			a, b, c, den, off;

	e = GTU_copy(gtu.work, gtu.work, GTU_N);	/* in place: only the sum */
	*level = e;
	if(gtuBlocks < GTU_WARMUP) return 0;

	if(e < gtuFloor) gtuFloor = e;
	else gtuFloor += (gtuFloor >> 6) + 1;

	sh = 0;
	for(v = (e + 2) >> 14; v; v >>= 1) sh++;
	learn = ((e >> 1) <= gtuFloor) && (sh <= GTU_LEARN_SH);
	if(!learn && ((e < GTU_GATE) || ((e >> 4) < gtuFloor))) return 0;

	GTU_diff(gtu.work, &gtd.D[1], -sh);

	if(learn)
	{
		for(t = 1; t <= GTU_TMAX; t++)
			gtd.Dn[t] += ((gtd.D[t] << sh) - gtd.Dn[t]) >> 3;
		return 0;
	}
	for(t = 1; t <= GTU_TMAX; t++)
	{
		a = gtd.D[t] - (gtd.Dn[t] >> sh);
		gtd.D[t] = (a < 0)? 0 : a;
	}

	cum = 0;
	for(t = 1; t < GTU_TMAX; t++)
	{
		cum += (unsigned long)gtd.D[t];
		if((t >= GTU_TMIN) && ((unsigned long)t * (unsigned long)gtd.D[t] < (cum / 20) * 3)) break;
	}
	if(t >= GTU_TMAX) return 0;
	while((t < GTU_TMAX - 1) && (gtd.D[t + 1] < gtd.D[t])) t++;

	a = gtd.D[t - 1];
	b = gtd.D[t];
	c = gtd.D[t + 1];
	den = a - 2 * b + c;
	off = 0;
	if(den > 0)
	{
		off = ((a - c) * 128) / den;
		if(off > 128) off = 128;
		if(off < -128) off = -128;
	}
	return (unsigned)((long)t * 256 + off);
}

#pragma CODE_SECTION(GTU_detect, ".menu_code")
/* The period to show (Q8 samples), or 0 for none; GTU_NONE if no new
   window is waiting (show what was shown). *raw: this look's own period
   (0: none), *level: its E (both for the bench). */
unsigned GTU_detect(unsigned * raw, unsigned long * level)
{
	unsigned p, q, lo, hi, m;

	if(!gtuReady)
	{
		*raw = GTU_NONE;
		*level = 0;
		return GTU_NONE;
	}
	p = _gtuRaw(level);
	gtuFill = 0;
	gtuReady = 0;			/* the interrupt starts the next window */

	*raw = p;
	if(0 == p)
	{
		if(++gtuMiss >= 3) gtuHistN = 0;
		return 0;
	}
	gtuMiss = 0;
	if(gtuHistN < 3) gtuHist[gtuHistN++] = p;
	else
	{
		gtuHist[0] = gtuHist[1];
		gtuHist[1] = gtuHist[2];
		gtuHist[2] = p;
	}
	if(gtuHistN < 2) return 0;		/* the first one: half silence */
	q = p;
	if(3 == gtuHistN)
	{
		lo = hi = gtuHist[0];
		if(gtuHist[1] < lo) lo = gtuHist[1];
		if(gtuHist[2] < lo) lo = gtuHist[2];
		if(gtuHist[1] > hi) hi = gtuHist[1];
		if(gtuHist[2] > hi) hi = gtuHist[2];
		if((unsigned long)hi * 100 <= (unsigned long)lo * 103)
		{
			/* the median */
			m = gtuHist[0] + gtuHist[1] + gtuHist[2];
			q = m - lo - hi;
		}
	}
	return q;
}

#pragma CODE_SECTION(_gtuCents, ".menu_code")
static int _gtuCents(unsigned pn, unsigned p)
{
	return (int)((34625L * ((long)pn - (long)p)) / ((long)pn + (long)p));
}

#pragma CODE_SECTION(GTU_note, ".menu_code")
/* The MIDI note nearest to period p (Q8) and how far off, in 0.1 cents
   (+ = sharp). */
int GTU_note(unsigned p, int * cents10)
{
	int k = 0, c, c2;
	while((k < GTU_NOTES - 1) && (gtuPn[k] > p)) k++;
	c = _gtuCents(gtuPn[k], p);
	if(k > 0)
	{
		c2 = _gtuCents(gtuPn[k - 1], p);
		if(((c2 < 0)? -c2 : c2) < ((c < 0)? -c : c))
		{
			k--;
			c = c2;
		}
	}
	*cents10 = c;
	return k + GTU_MIDI_LO;
}

#pragma CODE_SECTION(GTU_hz10, ".menu_code")
/* The frequency of period p (Q8) in 0.1 Hz. */
unsigned GTU_hz10(unsigned p)
{
	return (unsigned)(GTU_F10 / p);
}
