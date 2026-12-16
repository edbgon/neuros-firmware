/*****************************************************************************
                           C   M O D U L E   F I L E

    bobris: Tools > Metronome.

******************************************************************************/

/// @file
///
/// A metronome in the headphones. Opening the screen takes the codec (as
/// for music, with our own PCM put handle MET_put and no decoder); the
/// clicks are made in AUDIO_metro.c, exact to the codec's clock. Play
/// starts and stops; Up/Down change the tempo (40-240 BPM, held: faster);
/// Select taps the tempo (from the second tap it clicks along, the tap is
/// the first beat; the last 4 taps are averaged); FF/REW change the beats
/// a bar (1-8, the first one higher and louder; 1 = no accent); FF/REW
/// held change the volume. Back stops it. While music or the radio holds
/// the codec it stops the music first, as the guitar tuner does.
///
/// Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "menu.h"
#include "menu_assert.h"
#include "../system/sys_main.h"
#include "../codec/codec.h"
#include "../audio/audio.h"
#include "../timer/timer.h"
#include "../audio/audio_metro.h"
#include "../audio/audio_metcoef.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
extern void			metStart(void);	// tmplt_player.inc texts
extern void			metTap(void);
extern void			gtBusy(void);
extern void			gtRadio(void);

#define MT_FLD_INFO		1
#define MT_FLD_HINT		2
#define MT_FLD_DIGITS	4
#define MT_FLD_BEATS	5
#define MT_TICKS		1		// TMR_main ticks (20 ms) between looks
#define MT_FLASH		5		// looks a beat box stays lit (100 ms)
#define MT_BEATS_MAX	8
#define MT_TAP_MIN		160		// frames (1.45 ms) between taps: 258 BPM
#define MT_TAP_MAX		1100	// 37.6 BPM; longer starts a new series
#define MT_TAPS			4		// intervals averaged
#define MT_FPM			41360L	// frames a minute: 60 * 44117.6 / 64
#define MT_DW			18		// digit width, height, stroke, gap
#define MT_DH			30
#define MT_DT			4
#define MT_DG			6

/*-- STATIC DATA ------------------------------------------------------------*/
static int		mtOn;			// the codec is ours
static int		mtWait;			// looks while the codec was still busy
static int		mtBpm = 120;	// kept while the player is on
static int		mtBeats = 4;
static unsigned	mtSeen;			// met.count drawn
static int		mtLit;			// beat box lit, -1 none
static int		mtFlash;		// looks until it goes dark
static unsigned	mtTapLast;		// met.frames at the last tap
static int		mtTapN;			// taps in this series
static unsigned	mtTapIv[MT_TAPS];
static char		mtInfo[28];		// "4 beats a bar, vol 30"
static const unsigned char mtSeg[10] =
	{ 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F };

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(_mtStart, ".menu_code")
// The codec for the clicks, if nothing else holds it.
static int _mtStart(void)
{
	if((Pcm.codecMode != COP_POWERDOWN) && (Pcm.codecMode != COP_PCMHALTED)) return 0;
	SYS_autoffDisable();
	MET_reset();
	met.bpm = mtBpm;
	met.beats = mtBeats;
	CODEC_setHandle(NULL, MET_put, NULL, NULL);
	CODEC_config(COP_MUSIC);
	CODEC_unmute();
	return 1;
}

#pragma CODE_SECTION(_mtStop, ".menu_code")
static void _mtStop(void)
{
	met.run = 0;
	// only if it is still ours (the codec may have been taken meanwhile)
	if((Pcm.codecMode == COP_MUSIC) && (Pcm.putFunc == MET_put))
	{
		CODEC_mute();
		CODEC_setHandle(NULL, NULL, NULL, NULL);
		CODEC_haltPcm();
	}
	SYS_autoffEnable();
}

#pragma CODE_SECTION(_mtNum, ".menu_code")
// Unsigned v to text at s; returns the end.
static char * _mtNum(char * s, unsigned v)
{
	char	d[6];
	int		n = 0;
	do { d[n++] = (char)('0' + v % 10); v /= 10; } while(v);
	while(n) *s++ = d[--n];
	return s;
}

#pragma CODE_SECTION(_mtStr, ".menu_code")
static char * _mtStr(char * s, const char * t)
{
	while(*t) *s++ = *t++;
	return s;
}

#pragma CODE_SECTION(_mtBox, ".menu_code")
static void _mtBox(short x0, short y0, short x1, short y1)
{
	st_RECT r;
	r.ul.x = x0; r.ul.y = y0; r.br.x = x1; r.br.y = y1;
	LCD_drawRect(&r);
}

#pragma CODE_SECTION(_mtRedraw, ".menu_code")
static void _mtRedraw(st_FIELD * pFld)
{
	LCD_setPen(NULL);
	LCD_setBrush(NULL);
	LCD_drawRect(&pFld->rc);
	LCD_printFld(pFld, NULL);
}

#pragma CODE_SECTION(_mtFill, ".menu_code")
// The texts: beats and volume, and the hint.
static void _mtFill(st_MENUTMPLT * pTmplt)
{
	char * s = mtInfo;
	if(mtBeats > 1)
	{
		s = _mtNum(s, (unsigned)mtBeats);
		s = _mtStr(s, " beats a bar");
	}
	else s = _mtStr(s, "No accent");
	s = _mtStr(s, ", vol ");
	s = _mtNum(s, (unsigned)sysParam.volume);
	*s = 0;
	pTmplt->fld[MT_FLD_INFO].dptr = (ULONG)mtInfo;
	if(!mtOn) pTmplt->fld[MT_FLD_HINT].dptr = (mtWait >= 100)? (ULONG)gtRadio : (ULONG)gtBusy;
	else pTmplt->fld[MT_FLD_HINT].dptr = met.run? (ULONG)metTap : (ULONG)metStart;
}

#pragma CODE_SECTION(_mtDigits, ".menu_code")
// The tempo in big seven-segment digits.
static void _mtDigits(st_FIELD * pFld)
{
	st_BRUSH	brush;
	short		x, y = pFld->rc.ul.y + 1;
	int			i, d[3], m;

	LCD_setPen(NULL);
	LCD_setBrush(NULL);
	LCD_drawRect(&pFld->rc);
	brush.clr = 3;
	LCD_setBrush(&brush);
	d[0] = mtBpm / 100;
	d[1] = (mtBpm / 10) % 10;
	d[2] = mtBpm % 10;
	x = (pFld->rc.ul.x + pFld->rc.br.x + 1 - (3 * MT_DW + 2 * MT_DG)) / 2;
	for(i = 0; i < 3; i++, x += MT_DW + MT_DG)
	{
		if((0 == i) && (0 == d[0])) continue;
		m = mtSeg[d[i]];
		if(m & 0x01) _mtBox(x, y, x + MT_DW - 1, y + MT_DT - 1);							// a
		if(m & 0x02) _mtBox(x + MT_DW - MT_DT, y, x + MT_DW - 1, y + MT_DH / 2);			// b
		if(m & 0x04) _mtBox(x + MT_DW - MT_DT, y + MT_DH / 2 - 1, x + MT_DW - 1, y + MT_DH - 1);	// c
		if(m & 0x08) _mtBox(x, y + MT_DH - MT_DT, x + MT_DW - 1, y + MT_DH - 1);			// d
		if(m & 0x10) _mtBox(x, y + MT_DH / 2 - 1, x + MT_DT - 1, y + MT_DH - 1);			// e
		if(m & 0x20) _mtBox(x, y, x + MT_DT - 1, y + MT_DH / 2);							// f
		if(m & 0x40) _mtBox(x, y + MT_DH / 2 - 2, x + MT_DW - 1, y + MT_DH / 2 + 1);		// g
	}
}

#pragma CODE_SECTION(_mtBeatBoxes, ".menu_code")
// One box a beat, the first (the accent) taller; lit = the beat now.
static void _mtBeatBoxes(st_FIELD * pFld, int lit)
{
	st_PEN		pen;
	st_BRUSH	brush;
	short		x0 = pFld->rc.ul.x, y0 = pFld->rc.ul.y;
	short		x1 = pFld->rc.br.x, y1 = pFld->rc.br.y;
	short		w, x, yt;
	int			b, n = mtBeats;

	LCD_setPen(NULL);
	LCD_setBrush(NULL);
	LCD_drawRect(&pFld->rc);
	w = (short)((x1 - x0 + 1 - 4 * (n - 1)) / n);
	if(w > 26) w = 26;
	x = x0 + (x1 - x0 + 1 - (n * w + 4 * (n - 1))) / 2;
	pen.shp = PEN_RECT;
	pen.sz.x = 1;
	pen.sz.y = 1;
	pen.clr = 3;
	brush.clr = 3;
	for(b = 0; b < n; b++, x += w + 4)
	{
		yt = ((0 == b) && (n > 1))? y0 : y0 + 4;
		if(b == lit)
		{
			LCD_setPen(NULL);
			LCD_setBrush(&brush);
		}
		else
		{
			LCD_setPen(&pen);
			LCD_setBrush(NULL);
		}
		_mtBox(x, yt, x + w - 1, y1);
	}
	LCD_setPen(NULL);
	LCD_setBrush(NULL);
}

#pragma CODE_SECTION(_mtTempo, ".menu_code")
static void _mtTempo(st_MENUTMPLT * pTmplt, int bpm)
{
	if(bpm < MET_BPM_MIN) bpm = MET_BPM_MIN;
	if(bpm > MET_BPM_MAX) bpm = MET_BPM_MAX;
	if(bpm == mtBpm) return;
	mtBpm = bpm;
	met.bpm = bpm;
	_mtDigits(&pTmplt->fld[MT_FLD_DIGITS]);
}

#pragma CODE_SECTION(_mtTap, ".menu_code")
// Select: from the second tap in a row the tempo of the taps, clicking.
static void _mtTap(st_MENUTMPLT * pTmplt)
{
	unsigned	f = met.frames, d = f - mtTapLast;
	long		sum = 0;
	int			i, n;

	mtTapLast = f;
	if((mtTapN > 0) && (d >= MT_TAP_MIN) && (d <= MT_TAP_MAX))
	{
		for(i = MT_TAPS - 1; i > 0; i--) mtTapIv[i] = mtTapIv[i - 1];
		mtTapIv[0] = d;
		n = (mtTapN < MT_TAPS)? mtTapN : MT_TAPS;
		for(i = 0; i < n; i++) sum += mtTapIv[i];
		// round(MT_FPM / (sum / n))
		_mtTempo(pTmplt, (int)((2 * MT_FPM * n + sum) / (2 * sum)));
		met.sync = 1;
		if(!met.run)
		{
			met.run = 1;
			_mtFill(pTmplt);
			_mtRedraw(&pTmplt->fld[MT_FLD_HINT]);
		}
		if(mtTapN < 100) mtTapN++;
	}
	else mtTapN = 1;
}

#pragma CODE_SECTION(MENU__createMetroMenu, ".menu_code")
void MENU__createMetroMenu(HMENU menu)
{
	st_MENUTMPLT * 	pTmplt = &MENU_regist[menu].tmplt;

	mtOn = _mtStart();
	mtWait = 0;
	mtTapN = 0;
	mtSeen = met.count;
	mtLit = -1;
	mtFlash = 0;
	// music playing or paused: ask the play state to stop it (UI_PSF_play.c);
	// the codec is taken at the first look after it is free
	if(!mtOn) mMSG_send(uiParentMsgQ, SYS_MSG_ID, SSTOPPLAY, DONTCARE, SYS_FOREVER);
	_mtFill(pTmplt);
	MENU__create(menu);
	_mtDigits(&pTmplt->fld[MT_FLD_DIGITS]);
	_mtBeatBoxes(&pTmplt->fld[MT_FLD_BEATS], -1);
	TMR_create(TMR_GTUNER, MT_TICKS, TGTUNER, 0, AUTO_RELOAD);
}

#pragma CODE_SECTION(MENU__metroAction, ".menu_code")
void MENU__metroAction( HMENU menu, MENUACTION actID)
{
	st_MENUTMPLT *	pTmplt = &MENU_regist[menu].tmplt;
	unsigned		a = (unsigned)actID;
	int				v;

	if((a & 0xC000) == 0xC000)		// MENU_JUMPUP | n: Up held
	{
		_mtTempo(pTmplt, mtBpm + (int)(a & 0x3FFF));
		return;
	}
	if((a & 0xC000) == 0x8000)		// MENU_JUMPDN | n
	{
		_mtTempo(pTmplt, mtBpm - (int)(a & 0x3FFF));
		return;
	}
	switch ( actID )
	{
		case MENU_2PREV:	_mtTempo(pTmplt, mtBpm + 1);	return;
		case MENU_2NEXT:	_mtTempo(pTmplt, mtBpm - 1);	return;
		case MENU_SELECT:
			if(mtOn) _mtTap(pTmplt);
			return;
		case MENU_TSELECT:		// Play: start, stop
			if(!mtOn) return;
			if(met.run) met.run = 0;
			else
			{
				met.sync = 1;
				met.run = 1;
			}
			mtTapN = 0;
			_mtFill(pTmplt);
			_mtRedraw(&pTmplt->fld[MT_FLD_HINT]);
			if(!met.run)
			{
				mtLit = -1;
				mtFlash = 0;
				_mtBeatBoxes(&pTmplt->fld[MT_FLD_BEATS], -1);
			}
			return;
		case MENU_FWD:			// beats a bar
		case MENU_RWD:
			v = mtBeats + ((MENU_FWD == actID)? 1 : -1);
			if((v < 1) || (v > MT_BEATS_MAX)) return;
			mtBeats = v;
			met.beats = v;
			_mtFill(pTmplt);
			_mtRedraw(&pTmplt->fld[MT_FLD_INFO]);
			_mtBeatBoxes(&pTmplt->fld[MT_FLD_BEATS], (mtLit < mtBeats)? mtLit : -1);
			return;
		case MENU_TNEXT:		// volume (FF/REW held)
		case MENU_TPREV:
			v = sysParam.volume + ((MENU_TNEXT == actID)? 1 : -1);
			if((v < 0) || (v > MAX_VOLUME)) return;
			sysParam.volume = v;
			if(mtOn) CODEC_hpVolume(v);
			_mtFill(pTmplt);
			_mtRedraw(&pTmplt->fld[MT_FLD_INFO]);
			return;
		case MENU_TIME_UPDT:
			if(!mtOn)
			{
				mtOn = _mtStart();
				if(!mtOn)
				{
					// still busy after ~2 s: not music (the radio does not stop)
					if(++mtWait == 100)
					{
						_mtFill(pTmplt);
						_mtRedraw(&pTmplt->fld[MT_FLD_HINT]);
					}
					return;
				}
				mtSeen = met.count;
				_mtFill(pTmplt);
				_mtRedraw(&pTmplt->fld[MT_FLD_HINT]);
				return;
			}
			if(met.count != mtSeen)		// a click: its box lights up
			{
				mtSeen = met.count;
				if(met.run)
				{
					mtLit = met.beat;
					mtFlash = MT_FLASH;
					_mtBeatBoxes(&pTmplt->fld[MT_FLD_BEATS], mtLit);
				}
			}
			else if(mtFlash && !--mtFlash)
			{
				mtLit = -1;
				_mtBeatBoxes(&pTmplt->fld[MT_FLD_BEATS], -1);
			}
			return;
		case MENU_CLOSE:
			TMR_delete(TMR_GTUNER);
			if(mtOn) _mtStop();
			mtOn = 0;
			return;
		default:
			return;
	}
}
