/*****************************************************************************
                           C   M O D U L E   F I L E

    bobris: Now Playing (Right) > Cover.

******************************************************************************/

/// @file
///
/// The playing song's album cover, 112 x 112 pixels, black and white.
/// Up/Down set the volume and FF/REW skip and seek, as on Now Playing
/// (UI_SF_menu.c passes them on); Left (Back) closes. The next song's
/// cover comes up by itself. Nothing is drawn while a window (volume)
/// covers the screen; the cover is drawn again when it shows.
///
/// The covers are made on the PC by neuros-db (artwork.rs) and kept in
/// artwork.dat in the root of the song's disk, found by the same file key
/// as the song maps and lyrics:
///
///   header, 16 words: "NA" "RT", version (1), log2(slots), width,
///                     height (both 112), zeros
///   slots, 6 words:   key hash (2 words), size (2 words, 0 = empty),
///                     offset of the song's picture in words (2 words);
///                     the songs of one album share one picture
///   picture:          column by column, left to right, each column
///                     (height + 15) / 16 words, top row in the high bit
///                     (the LCD's own layout: LCD_wrRect copies it)
///
/// Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "menu.h"
#include "menu_assert.h"
#include "../system/sys_main.h"
#include "../fat/fat.h"
#include "../audio/audio.h"
#include "../lcd/lcd.h"
#include "../timer/timer.h"
#include "../ui/ui.h"
#include "../ui/playQ.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
extern void			cvNone(void);	// tmplt_player.inc text

#define CV_FLD_MSG		0
#define CV_FLD_PIC		1		// the picture's place (8..119 x 1..112)
#define CV_W			112
#define CV_H			112
#define CV_SCRW			128		// the menu area (the status bar is below)
#define CV_SCRH			114
#define CV_COLWORDS		((CV_H + 15) / 16)
#define CV_STRIP		8		// columns drawn at a time (through smBuf)
#define CV_TICKS		25		// TMR_main ticks (20 ms) between looks: 0.5 s
#define CV_HDRWORDS		16
#define CV_SLOTWORDS	6
#define CV_MAXPROBE		64

unsigned long			MENU__songKey(const char * path);	// MENU__lyrics.c

/*-- STATIC DATA ------------------------------------------------------------*/
// in the UI-only external SRAM union with the lyrics (Neuros200.cmd)
#pragma DATA_SECTION(cvName, ".lyr_sram")
#pragma DATA_SECTION(cvSize, ".lyr_sram")
#pragma DATA_SECTION(cvClus, ".lyr_sram")
#pragma DATA_SECTION(cvAt, ".lyr_sram")
#pragma DATA_SECTION(cvCovered, ".lyr_sram")
static char				cvName[3 + 11 + 1];	// "C:/artwork.dat" and its 0
static unsigned long	cvSize;			// song the cover is for
static unsigned long	cvClus;
static unsigned long	cvAt;			// picture in artwork.dat (words), 0 = none
static int				cvCovered;		// a window lay over the screen at the last look

// on-chip: FAT reads go here (Song Map's; the screens are never open together)
extern File				smFile;
extern unsigned short	smBuf[];			// 68 words
#define cvFile			smFile
#define cvBuf			smBuf

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(_cvLong, ".sram1_resident")
static unsigned long _cvLong(const unsigned short * p)
{
	return ((unsigned long)p[0] << 16) | p[1];
}

#pragma CODE_SECTION(_cvFind, ".sram1_resident")
// The playing song's picture in artwork.dat: cvAt, 0 if it has none.
static void _cvFind(void)
{
	static const char	n[] = "artwork.dat";
	st_PLAYQ *			q = UI_playQcurrent();
	unsigned long		key, slots, s;
	int					i, probe;

	cvAt = 0;
	cvSize = Audio.file.size;
	cvClus = Audio.file.startClus;
	if((NULL == q) || (0 == cvSize)) return;
	if(!q->fname[0] || (q->fname[1] != ':') || (q->fname[2] != '/')) return;
	cvName[0] = q->fname[0]; cvName[1] = ':'; cvName[2] = '/';
	for(i = 0; n[i]; i++) cvName[3 + i] = n[i];
	cvName[3 + i] = 0;
	key = MENU__songKey(q->fname);

	if(NULL == FAT_bfopen(cvName, rb, &cvFile)) return;
	if(FAT_fread(&cvFile, cvBuf, CV_HDRWORDS) != CV_HDRWORDS) goto done;
	if((cvBuf[0] != 0x4E41) || (cvBuf[1] != 0x5254) || (cvBuf[2] != 1) || (cvBuf[3] > 20)
		|| (cvBuf[4] != CV_W) || (cvBuf[5] != CV_H)) goto done;
	slots = 1UL << cvBuf[3];
	s = key & (slots - 1);
	for(probe = 0; probe < CV_MAXPROBE; probe++)
	{
		if(FALSE == FAT_fseek(&cvFile, (long)(CV_HDRWORDS + s * CV_SLOTWORDS), SEEK_HEAD)) goto done;
		if(FAT_fread(&cvFile, cvBuf, CV_SLOTWORDS) != CV_SLOTWORDS) goto done;
		if(0 == _cvLong(&cvBuf[2])) goto done;			// empty: not there
		if((_cvLong(&cvBuf[0]) == key) && (_cvLong(&cvBuf[2]) == cvSize))
		{
			cvAt = _cvLong(&cvBuf[4]);
			break;
		}
		s = (s + 1) & (slots - 1);
	}
done:
	FAT_fclose(&cvFile);
}

#pragma CODE_SECTION(_cvClear, ".sram1_resident")
static void _cvClear(const st_RECT * r)
{
	LCD_setPen(NULL);
	LCD_setBrush(NULL);
	LCD_drawRect(r);
}

#pragma CODE_SECTION(_cvDraw, ".sram1_resident")
// The picture, CV_STRIP columns at a time; 0 if it could not be read.
static int _cvDraw(const st_RECT * pic)
{
	st_RECT	r;
	int		x, n, ok = 0;

	if(NULL == FAT_bfopen(cvName, rb, &cvFile)) return 0;
	if(FALSE != FAT_fseek(&cvFile, (long)cvAt, SEEK_HEAD))
	{
		r.ul.y = pic->ul.y;
		r.br.y = pic->ul.y + CV_H - 1;
		for(x = 0; x < CV_W; x += CV_STRIP)
		{
			n = CV_STRIP * CV_COLWORDS;
			// cvBuf[0] is the length word LCD_wrRect skips
			if(FAT_fread(&cvFile, &cvBuf[1], n) != n) break;
			r.ul.x = pic->ul.x + x;
			r.br.x = r.ul.x + CV_STRIP - 1;
			LCD_wrRect(&r, cvBuf);
		}
		ok = (x >= CV_W);
	}
	FAT_fclose(&cvFile);
	return ok;
}

#pragma CODE_SECTION(_cvShow, ".sram1_resident")
// The playing song's cover, or the hint that it has none.
static void _cvShow(st_MENUTMPLT * pTmplt)
{
	st_FIELD *	m = &pTmplt->fld[CV_FLD_MSG];
	st_FIELD *	p = &pTmplt->fld[CV_FLD_PIC];
	st_RECT		all;

	_cvFind();
	// the whole screen above the status bar: the picture leaves a margin
	// that would keep the last screen's pixels
	all.ul.x = 0; all.ul.y = 0; all.br.x = CV_SCRW - 1; all.br.y = CV_SCRH - 1;
	_cvClear(&all);
	m->dptr = 0;
	if(!cvAt || !_cvDraw(&p->rc))
	{
		_cvClear(&p->rc);
		m->dptr = (ULONG)cvNone;
		LCD_printFld(m, NULL);
	}
}

#pragma CODE_SECTION(MENU__createCoverMenu, ".sram1_resident")
void MENU__createCoverMenu(HMENU menu)
{
	st_MENUTMPLT * 	pTmplt = &MENU_regist[menu].tmplt;

	pTmplt->fld[CV_FLD_MSG].dptr = 0;
	cvCovered = 0;
	MENU__create(menu);
	_cvShow(pTmplt);
	TMR_create(TMR_GTUNER, CV_TICKS, TGTUNER, 0, AUTO_RELOAD);
}

#pragma CODE_SECTION(MENU__coverAction, ".sram1_resident")
void MENU__coverAction( HMENU menu, MENUACTION actID)
{
	st_MENUTMPLT *	pTmplt = &MENU_regist[menu].tmplt;

	if((int)actID & 0x8000) return;		// list jumps: nothing to jump through
	switch ( actID )
	{
		case MENU_TIME_UPDT:
			// a window (volume) over the screen: draw nothing; all again after
			if(Menu.level != menu)
			{
				cvCovered = 1;
				return;
			}
			// next song (or uncovered): draw it
			if(cvCovered || (Audio.file.size != cvSize) || (Audio.file.startClus != cvClus))
			{
				cvCovered = 0;
				_cvShow(pTmplt);
			}
			return;
		case MENU_CLOSE:
			TMR_delete(TMR_GTUNER);
			return;
		default:
			return;
	}
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
