/*****************************************************************************
                           C   M O D U L E   F I L E

    bobris: Tools > Spectrum.

******************************************************************************/

/// @file
///
/// A spectrum analyzer on the built-in microphone: 20 bars, 86 Hz to
/// 16 kHz in thirds of an octave, 1 dB a pixel (72 dB), the top = a
/// full-scale sine without gain. Opening the screen switches the mic on
/// (as the guitar tuner: mic recording mode, +20 dB, our own PCM get
/// handle SPA_pcm); AUDIO_spa.c analyses 23 ms every 40 ms (TMR_GTUNER ->
/// UI_SF_menu -> MENU_TIME_UPDT). Bars rise at once and fall 75 dB/s; a
/// mark shows each band's peak for a second. Up/Down: gain 0 to +36 dB
/// (6 dB steps); Play holds the picture and lets it go. Back closes it and
/// switches the mic off. While music or the radio holds the codec it
/// stops the music first. Code in SRAM3 (.sram3_resident): SRAM0, where
/// .menu_code goes, is full.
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
#include "../audio/audio_spa.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
extern void			gtBusy(void);	// tmplt_player.inc texts
extern void			gtRadio(void);

#define SP_FLD_HINT		4
#define SP_FLD_BARS		5
#define SP_TICKS		2		// TMR_main ticks (20 ms) between looks
#define SP_H			72		// bar height, pixels = dB
#define SP_X0			4		// first bar; bars 5 wide, 6 apart
#define SP_FALL			3		// pixels a look
#define SP_HOLD			25		// looks a peak mark stays (1 s)
#define SP_GAIN_MAX		36

/*-- STATIC DATA ------------------------------------------------------------*/
static int		spOn;			// mic on, looking
static int		spWait;			// looks while the codec was still busy
static int		spHeld;			// picture held (Play)
static int		spGain = 0;		// dB, kept while the player is on (.bss is not zeroed)
// UI task only: in external SRAM data with the analyzer's tables (on-chip
// .bss is short)
#pragma DATA_SECTION(spLevel, ".spa_sram")
static int		spLevel[SPA_BANDS];	// quarter dB, from SPA_look
#pragma DATA_SECTION(spDisp, ".spa_sram")
static int		spDisp[SPA_BANDS];	// bar heights shown
#pragma DATA_SECTION(spPeak, ".spa_sram")
static int		spPeak[SPA_BANDS];	// peak marks shown
#pragma DATA_SECTION(spPeakT, ".spa_sram")
static int		spPeakT[SPA_BANDS];	// looks the peak mark still stays
#pragma DATA_SECTION(spHint, ".spa_sram")
static char		spHint[28];

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(_spStart, ".sram3_resident")
// Mic on, if nothing else holds the codec.
static int _spStart(void)
{
	if((Pcm.codecMode != COP_POWERDOWN) && (Pcm.codecMode != COP_PCMHALTED)) return 0;
	SPA_reset();
	SYS_autoffDisable();
	CODEC_setHandle(SPA_pcm, NULL, NULL, NULL);
	CODEC_config(COP_MIC_RECORD);
	CODEC__spiWrite(AIC23REG_APATH | 0x005);	// mic in, +20 dB
	return 1;
}

#pragma CODE_SECTION(_spStop, ".sram3_resident")
static void _spStop(void)
{
	// only if it is still ours (the codec may have been taken meanwhile)
	if((Pcm.codecMode == COP_MIC_RECORD) && (Pcm.getFunc == SPA_pcm))
	{
		CODEC_setHandle(NULL, NULL, NULL, NULL);
		CODEC_haltPcm();
	}
	SYS_autoffEnable();
}

#pragma CODE_SECTION(_spStr, ".sram3_resident")
static char * _spStr(char * s, const char * t)
{
	while(*t) *s++ = *t++;
	return s;
}

#pragma CODE_SECTION(_spFill, ".sram3_resident")
static void _spFill(st_MENUTMPLT * pTmplt)
{
	char * s = spHint;
	if(!spOn)
	{
		pTmplt->fld[SP_FLD_HINT].dptr = (spWait >= 50)? (ULONG)gtRadio : (ULONG)gtBusy;
		return;
	}
	if(spHeld) s = _spStr(s, "Held, Play: go on");
	else
	{
		s = _spStr(s, "Gain +");
		if(spGain >= 10) *s++ = (char)('0' + spGain / 10);
		*s++ = (char)('0' + spGain % 10);
		s = _spStr(s, " dB, Play: hold");
	}
	*s = 0;
	pTmplt->fld[SP_FLD_HINT].dptr = (ULONG)spHint;
}

#pragma CODE_SECTION(_spBox, ".sram3_resident")
static void _spBox(short x0, short y0, short x1, short y1)
{
	st_RECT r;
	r.ul.x = x0; r.ul.y = y0; r.br.x = x1; r.br.y = y1;
	LCD_drawRect(&r);
}

#pragma CODE_SECTION(_spRedraw, ".sram3_resident")
static void _spRedraw(st_FIELD * pFld)
{
	LCD_setPen(NULL);
	LCD_setBrush(NULL);
	LCD_drawRect(&pFld->rc);
	LCD_printFld(pFld, NULL);
}

#pragma CODE_SECTION(_spBar, ".sram3_resident")
// Band b: its bar and peak mark (bottom at y1).
static void _spBar(int b, short y1)
{
	st_BRUSH	brush;
	short		x = SP_X0 + 6 * b;

	LCD_setPen(NULL);
	LCD_setBrush(NULL);
	_spBox(x, y1 - SP_H + 1, x + 4, y1);
	if(spDisp[b] > 0)
	{
		brush.clr = 3;
		LCD_setBrush(&brush);
		_spBox(x, y1 - spDisp[b] + 1, x + 4, y1);
	}
	if(spPeak[b] > spDisp[b])
	{
		brush.clr = 2;
		LCD_setBrush(&brush);
		_spBox(x, y1 - spPeak[b] + 1, x + 4, y1 - spPeak[b] + 1);
	}
	LCD_setBrush(NULL);
}

#pragma CODE_SECTION(_spFrame, ".sram3_resident")
// Clear the bars and draw the scale: a tick every 12 dB at the left.
static void _spFrame(st_FIELD * pFld)
{
	st_BRUSH	brush;
	short		y;
	int			b;

	LCD_setPen(NULL);
	LCD_setBrush(NULL);
	LCD_drawRect(&pFld->rc);
	brush.clr = 2;
	LCD_setBrush(&brush);
	for(y = pFld->rc.br.y - 1; y > pFld->rc.br.y - 1 - SP_H; y -= 12) _spBox(0, y, 1, y);
	LCD_setBrush(NULL);
	for(b = 0; b < SPA_BANDS; b++) _spBar(b, pFld->rc.br.y - 1);
}

#pragma CODE_SECTION(_spUpdate, ".sram3_resident")
// New levels: the bars that changed.
static void _spUpdate(st_FIELD * pFld)
{
	int		b, v, d, p;
	for(b = 0; b < SPA_BANDS; b++)
	{
		v = spLevel[b] + 4 * (spGain + SP_H);
		v = (v < 0)? 0 : (v >> 2);
		if(v > SP_H) v = SP_H;
		d = spDisp[b] - SP_FALL;
		if(d < v) d = v;
		if(d < 0) d = 0;
		p = spPeak[b];
		if(d >= p)
		{
			p = d;
			spPeakT[b] = SP_HOLD;
		}
		else if(spPeakT[b] > 0) spPeakT[b]--;
		else if(--p < d) p = d;
		if((d != spDisp[b]) || (p != spPeak[b]))
		{
			spDisp[b] = d;
			spPeak[b] = p;
			_spBar(b, pFld->rc.br.y - 1);
		}
	}
}

#pragma CODE_SECTION(MENU__createSpectrumMenu, ".sram3_resident")
void MENU__createSpectrumMenu(HMENU menu)
{
	st_MENUTMPLT * 	pTmplt = &MENU_regist[menu].tmplt;
	int				b;

	for(b = 0; b < SPA_BANDS; b++) spDisp[b] = spPeak[b] = spPeakT[b] = 0;
	spHeld = 0;
	// bobris: from 0 dB unless set to a step in range since power-on
	if((spGain < 0) || (spGain > SP_GAIN_MAX) || (spGain % 6)) spGain = 0;
	spOn = _spStart();
	spWait = 0;
	// music playing or paused: ask the play state to stop it (UI_PSF_play.c);
	// the mic goes on at the first look after the codec is free
	if(!spOn) mMSG_send(uiParentMsgQ, SYS_MSG_ID, SSTOPPLAY, DONTCARE, SYS_FOREVER);
	_spFill(pTmplt);
	MENU__create(menu);
	_spFrame(&pTmplt->fld[SP_FLD_BARS]);
	TMR_create(TMR_GTUNER, SP_TICKS, TGTUNER, 0, AUTO_RELOAD);
}

#pragma CODE_SECTION(MENU__spectrumAction, ".sram3_resident")
void MENU__spectrumAction( HMENU menu, MENUACTION actID)
{
	st_MENUTMPLT *	pTmplt = &MENU_regist[menu].tmplt;
	unsigned		a = (unsigned)actID;
	int				g = spGain;

	if(a & 0x8000) return;		// JUMPUP/DN: Up/Down held, a 2PREV/2NEXT follows
	switch ( actID )
	{
		case MENU_2PREV:	g += 6;	break;		// Up: more gain
		case MENU_2NEXT:	g -= 6;	break;
		case MENU_TSELECT:		// Play: hold, go on
			if(!spOn) return;
			spHeld = !spHeld;
			_spFill(pTmplt);
			_spRedraw(&pTmplt->fld[SP_FLD_HINT]);
			return;
		case MENU_TIME_UPDT:
			if(!spOn)
			{
				spOn = _spStart();
				if(!spOn)
				{
					// still busy after ~2 s: not music (the radio does not stop)
					if(++spWait == 50)
					{
						_spFill(pTmplt);
						_spRedraw(&pTmplt->fld[SP_FLD_HINT]);
					}
					return;
				}
				_spFill(pTmplt);
				_spRedraw(&pTmplt->fld[SP_FLD_HINT]);
				return;
			}
			if(SPA_look(spLevel) && !spHeld) _spUpdate(&pTmplt->fld[SP_FLD_BARS]);
			return;
		case MENU_CLOSE:
			TMR_delete(TMR_GTUNER);
			if(spOn) _spStop();
			spOn = 0;
			return;
		default:
			return;
	}
	if(g < 0) g = 0;
	if(g > SP_GAIN_MAX) g = SP_GAIN_MAX;
	if(g == spGain) return;
	spGain = g;
	if(spOn && !spHeld)
	{
		_spFill(pTmplt);
		_spRedraw(&pTmplt->fld[SP_FLD_HINT]);
	}
}
