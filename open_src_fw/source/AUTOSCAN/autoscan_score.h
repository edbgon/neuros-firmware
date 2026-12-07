/*****************************************************************************
    autoscan_score.h - bobris: how the free channel is chosen (see
    AUTOSCAN_own.c). Plain C, also built on the PC (tools/autoscantest).

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
 *****************************************************************************/
#ifndef AUTOSCAN_SCORE_H
#define AUTOSCAN_SCORE_H

#define AS_MAXCH		103
#define AS_BEST			8
#define AS_BLOCK		64		/* samples per channel and block */
#define AS_MAXFRAMES	512		/* Energy below 2^22 * 512 = 2^31 */

#ifdef AS_HOST
#include <stdint.h>
typedef uint32_t		as_u32;
typedef uint16_t		as_u16;
#else
typedef unsigned long	as_u32;
typedef unsigned int	as_u16;
#endif

typedef struct
{
	int		count;				/* channels */
	int		nbest;
	int		best[AS_BEST];
	as_u16	hiss[AS_MAXCH];		/* Q8 */
	as_u16	level[AS_MAXCH];	/* mean power */
	as_u16	locked[AS_MAXCH];
} AS_SCORE;

#ifndef AS_HOST
#pragma CODE_SECTION(as_clear, ".autoscan_code")
#pragma CODE_SECTION(as_result, ".autoscan_code")
#pragma CODE_SECTION(_hiss, ".autoscan_code")
#pragma CODE_SECTION(_score, ".autoscan_code")
#pragma CODE_SECTION(as_best, ".autoscan_code")
#pragma CODE_SECTION(as_loud, ".autoscan_code")
#pragma CODE_SECTION(as_choose, ".autoscan_code")
#endif

static void as_clear(AS_SCORE *s, int count)
{
	int i;
	s->count = count;
	s->nbest = 0;
	for(i = 0; i < AS_MAXCH; i++) s->hiss[i] = s->level[i] = s->locked[i] = 0;
}

/* the measurement of channel ch: energy, diff summed over frames blocks */
static void as_result(AS_SCORE *s, int ch, as_u32 energy, as_u32 diff, int frames, int lock)
{
	as_u32 v;
	s->locked[ch] = lock;
	s->level[ch] = 0;
	s->hiss[ch] = 0;
	if(frames <= 0) return;				/* no sound came: never chosen */
	v = energy / frames >> 6;
	s->level[ch] = v > 0xffff ? 0xffff : (as_u16)v;
	while(diff > 0x00ffffffUL || energy > 0x00ffffffUL) { diff >>= 1; energy >>= 1; }
	v = (diff << 8) / (energy + 1);
	s->hiss[ch] = v > 2047 ? 2047 : (as_u16)v;
}

/* the hiss that counts: little if there is a station or a silent carrier
   (static: mean power of the loudest unlocked channel) */
static as_u16 _hiss(const AS_SCORE *s, int ch, as_u16 loud)
{
	as_u16 h = s->hiss[ch];
	if(s->locked[ch] || s->level[ch] < (loud >> 4)) h >>= 3;
	return h;
}

static as_u16 _score(const AS_SCORE *s, int ch, as_u16 loud)
{
	as_u16 h = _hiss(s, ch, loud);
	as_u16 a = ch > 0 ? _hiss(s, ch - 1, loud) : h;
	as_u16 b = ch < s->count - 1 ? _hiss(s, ch + 1, loud) : h;
	return 2 * h + a + b;
}

static as_u16 as_loud(const AS_SCORE *s)
{
	as_u16	loud = 0;
	int		i;
	for(i = 0; i < s->count; i++)
		if(!s->locked[i] && s->level[i] > loud) loud = s->level[i];
	return loud;
}

/* the AS_BEST channels with the highest scores, best first */
static void as_best(AS_SCORE *s)
{
	as_u16	loud = as_loud(s), val[AS_BEST];
	int		i, k;
	s->nbest = 0;
	for(i = 0; i < s->count; i++)
	{
		as_u16 v = _score(s, i, loud);
		if(s->nbest == AS_BEST && v <= val[AS_BEST - 1]) continue;
		if(s->nbest < AS_BEST) s->nbest++;
		for(k = s->nbest - 1; k > 0 && val[k - 1] < v; k--)
		{
			val[k] = val[k - 1];
			s->best[k] = s->best[k - 1];
		}
		val[k] = v;
		s->best[k] = i;
	}
}

/* the channel, after the best were measured again */
static int as_choose(const AS_SCORE *s)
{
	as_u16	loud = as_loud(s), top = 0;
	int		i, ch = s->best[0];
	for(i = 0; i < s->nbest; i++)
	{
		as_u16 v = _score(s, s->best[i], loud);
		if(v > top) { top = v; ch = s->best[i]; }
	}
	return ch;
}

#endif
