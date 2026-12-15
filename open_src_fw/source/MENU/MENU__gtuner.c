/*****************************************************************************
                           C   M O D U L E   F I L E

    bobris: Xtra Gear > Guitar Tuner.

******************************************************************************/

/// @file
///
/// A chromatic tuner on the built-in microphone. Opening the screen
/// switches the mic on (the codec as for mic recording, +20 dB, our own
/// PCM handle GTU_pcm instead of the encoder's) and looks at each 112 ms
/// window (checked every 60 ms: TMR_GTUNER -> UI_SF_menu ->
/// MENU_TIME_UPDT): the nearest note, its
/// frequency, how many cents off, and a needle (centre = in tune, the
/// ends = 50 cents). Within 3 cents it says "In tune". Back closes it and
/// switches the mic off. While music or the radio holds the codec (also
/// paused) it only says "Stop the music first". The pitch finder is
/// AUDIO_gtuner.c.
///
/// Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "menu.h"
#include "menu_assert.h"
#include "../system/sys_main.h"
#include "../codec/codec.h"
#include "../codec/aic23.h"
#include "../timer/timer.h"
#include "../audio/audio_gtuner.h"
#include "../audio/audio_gtnotes.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
extern void			gtPlay(void);	// tmplt_player.inc texts
extern void			gtBusy(void);
extern void			gtRadio(void);
extern void			gtInTune(void);
extern void			gtUp(void);
extern void			gtDown(void);

#define GT_FLD_NOTE		1
#define GT_FLD_HZ		2
#define GT_FLD_CENTS	3
#define GT_FLD_HINT		4
#define GT_FLD_NEEDLE	5
#define GT_TICKS		3		// TMR_main ticks (20 ms) between checks for a window
#define GT_INTUNE		30		// 3 cents, in 0.1 cents
#define GT_HALF			54		// pixels for 50 cents

/*-- STATIC DATA ------------------------------------------------------------*/
static int		gtOn;			// mic on, looking
static int		gtWait;			// looks while the codec was still busy
static char		gtNote[6];		// "C#2"
static char		gtHz[12];		// "110.0 Hz"
static char		gtCents[12];	// "+12 cents"
static const char gtNames[] = "C C#D D#E F F#G G#A A#B ";

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(_gtStart, ".menu_code")
// Mic on, if nothing else holds the codec.
static int _gtStart(void)
{
	if((Pcm.codecMode != COP_POWERDOWN) && (Pcm.codecMode != COP_PCMHALTED)) return 0;
	GTU_reset();
	SYS_autoffDisable();
	CODEC_setHandle(GTU_pcm, NULL, NULL, NULL);
	CODEC_config(COP_MIC_RECORD);
	CODEC__spiWrite(AIC23REG_APATH | 0x005);	// mic in, +20 dB
	return 1;
}

#pragma CODE_SECTION(_gtStop, ".menu_code")
static void _gtStop(void)
{
	// only if it is still ours (the codec may have been taken meanwhile)
	if((Pcm.codecMode == COP_MIC_RECORD) && (Pcm.getFunc == GTU_pcm))
	{
		CODEC_setHandle(NULL, NULL, NULL, NULL);
		CODEC_haltPcm();
	}
	SYS_autoffEnable();
}

#pragma CODE_SECTION(_gtNum, ".menu_code")
// Unsigned v to text at s; returns the end.
static char * _gtNum(char * s, unsigned v)
{
	char	d[6];
	int		n = 0;
	do { d[n++] = (char)('0' + v % 10); v /= 10; } while(v);
	while(n) *s++ = d[--n];
	return s;
}

#pragma CODE_SECTION(_gtFill, ".menu_code")
// Set the changing fields' text for period p (0: none); returns cents * 10.
static int _gtFill(st_MENUTMPLT * pTmplt, unsigned p)
{
	int		m, c10, c;
	char *	s;
	unsigned hz;

	if(0 == p)
	{
		gtNote[0] = '-'; gtNote[1] = '-'; gtNote[2] = 0;
		gtHz[0] = gtCents[0] = 0;
		pTmplt->fld[GT_FLD_HINT].dptr = gtOn? (ULONG)gtPlay : (ULONG)gtBusy;
		pTmplt->fld[GT_FLD_NOTE].dptr  = (ULONG)gtNote;
		pTmplt->fld[GT_FLD_HZ].dptr    = 0;
		pTmplt->fld[GT_FLD_CENTS].dptr = 0;
		return 0;
	}

	m = GTU_note(p, &c10);
	s = gtNote;
	*s++ = gtNames[2 * (m % 12)];
	if(gtNames[2 * (m % 12) + 1] != ' ') *s++ = gtNames[2 * (m % 12) + 1];
	s = _gtNum(s, (unsigned)(m / 12 - 1));
	*s = 0;

	hz = GTU_hz10(p);
	s = _gtNum(gtHz, hz / 10);
	*s++ = '.';
	*s++ = (char)('0' + hz % 10);
	*s++ = ' '; *s++ = 'H'; *s++ = 'z';
	*s = 0;

	c = (c10 >= 0)? (c10 + 5) / 10 : -((5 - c10) / 10);
	s = gtCents;
	if(c > 0) *s++ = '+';
	if(c < 0) { *s++ = '-'; c = -c; }
	s = _gtNum(s, (unsigned)c);
	*s++ = ' '; *s++ = 'c'; *s++ = 'e'; *s++ = 'n'; *s++ = 't'; *s++ = 's';
	*s = 0;

	pTmplt->fld[GT_FLD_NOTE].dptr  = (ULONG)gtNote;
	pTmplt->fld[GT_FLD_HZ].dptr    = (ULONG)gtHz;
	pTmplt->fld[GT_FLD_CENTS].dptr = (ULONG)gtCents;
	pTmplt->fld[GT_FLD_HINT].dptr  = (c10 > GT_INTUNE)? (ULONG)gtDown :
									 (c10 < -GT_INTUNE)? (ULONG)gtUp : (ULONG)gtInTune;
	return c10;
}

#pragma CODE_SECTION(_gtBox, ".menu_code")
static void _gtBox(short x0, short y0, short x1, short y1)
{
	st_RECT r;
	r.ul.x = x0; r.ul.y = y0; r.br.x = x1; r.br.y = y1;
	LCD_drawRect(&r);
}

#pragma CODE_SECTION(_gtNeedle, ".menu_code")
// The scale and, with on, the needle at c10 (0.1 cents).
static void _gtNeedle(st_FIELD * pFld, int on, int c10)
{
	st_PEN		pen;
	st_BRUSH	brush;
	short		x0 = pFld->rc.ul.x, y0 = pFld->rc.ul.y;
	short		x1 = pFld->rc.br.x, y1 = pFld->rc.br.y;
	short		xc = (x0 + x1) / 2, x;
	long		d;

	LCD_setPen(NULL);
	LCD_setBrush(NULL);
	LCD_drawRect(&pFld->rc);			// clear
	pen.clr = 3;
	pen.shp = PEN_RECT;
	pen.sz.x = 1;
	pen.sz.y = 1;
	LCD_setPen(&pen);
	LCD_drawRect(&pFld->rc);			// frame
	LCD_setPen(NULL);
	brush.clr = 3;
	LCD_setBrush(&brush);
	_gtBox(xc, y0, xc + 1, y0 + 3);		// centre ticks
	_gtBox(xc, y1 - 3, xc + 1, y1);
	x = xc - GT_HALF / 2;				// 25 cents flat and sharp
	_gtBox(x, y1 - 2, x, y1);
	x = xc + 1 + GT_HALF / 2;
	_gtBox(x, y1 - 2, x, y1);
	if(!on) return;
	d = ((long)c10 * GT_HALF) / 500;
	if(d < -GT_HALF) d = -GT_HALF;
	if(d > GT_HALF) d = GT_HALF;
	x = xc + (short)d;
	if((c10 <= GT_INTUNE) && (c10 >= -GT_INTUNE)) _gtBox(x - 2, y0 + 3, x + 3, y1 - 3);
	else _gtBox(x, y0 + 2, x + 1, y1 - 2);
}

#pragma CODE_SECTION(_gtRedraw, ".menu_code")
static void _gtRedraw(st_FIELD * pFld)
{
	LCD_setPen(NULL);
	LCD_setBrush(NULL);
	LCD_drawRect(&pFld->rc);
	LCD_printFld(pFld, NULL);
}

#pragma CODE_SECTION(MENU__createGTunerMenu, ".menu_code")
void MENU__createGTunerMenu(HMENU menu)
{
	st_MENUTMPLT * 	pTmplt = &MENU_regist[menu].tmplt;

	gtOn = _gtStart();
	gtWait = 0;
	// music playing or paused: ask the play state to stop it (UI_PSF_play.c);
	// the mic goes on at the first look after the codec is free
	if(!gtOn) mMSG_send(uiParentMsgQ, SYS_MSG_ID, SSTOPPLAY, DONTCARE, SYS_FOREVER);
	_gtFill(pTmplt, 0);
	MENU__create(menu);
	_gtNeedle(&pTmplt->fld[GT_FLD_NEEDLE], 0, 0);
	TMR_create(TMR_GTUNER, GT_TICKS, TGTUNER, 0, AUTO_RELOAD);
}

#pragma CODE_SECTION(MENU__gtunerAction, ".menu_code")
void MENU__gtunerAction( HMENU menu, MENUACTION actID)
{
	st_MENUTMPLT *	pTmplt = &MENU_regist[menu].tmplt;
	unsigned		p, raw;
	unsigned long	level;
	int				c10;

	switch ( actID )
	{
		case MENU_TIME_UPDT:
			if(!gtOn)
			{
				gtOn = _gtStart();
				if(!gtOn)
				{
					// still busy after ~2 s: not music (the radio does not stop)
					if(++gtWait == 33)
					{
						pTmplt->fld[GT_FLD_HINT].dptr = (ULONG)gtRadio;
						_gtRedraw(&pTmplt->fld[GT_FLD_HINT]);
					}
					return;
				}
				_gtFill(pTmplt, 0);		// "Play one string"
				_gtRedraw(&pTmplt->fld[GT_FLD_HINT]);
				return;
			}
			p = GTU_detect(&raw, &level);
			if(GTU_NONE == p) return;	// no new window yet
			c10 = _gtFill(pTmplt, p);
			_gtRedraw(&pTmplt->fld[GT_FLD_NOTE]);
			_gtRedraw(&pTmplt->fld[GT_FLD_HZ]);
			_gtRedraw(&pTmplt->fld[GT_FLD_CENTS]);
			_gtRedraw(&pTmplt->fld[GT_FLD_HINT]);
			_gtNeedle(&pTmplt->fld[GT_FLD_NEEDLE], p != 0, c10);
			return;
		case MENU_CLOSE:
			TMR_delete(TMR_GTUNER);
			if(gtOn) _gtStop();
			gtOn = 0;
			return;
		default:
			return;
	}
}
