/*****************************************************************************
                           C   M O D U L E   F I L E

    bobris: Now Playing (Right) > Song Map.

******************************************************************************/

/// @file
///
/// The whole playing song as a loudness picture, 128 columns over the
/// file's bytes; FF/REW (or Up/Down) move a cursor, Right (Select) jumps
/// there, Left (Back) closes. The part already played is darker.
///
/// The pictures are made on the PC by neuros-db (songmap.rs) and kept in
/// songmap.dat in the root of the disk the song is on:
///
///   16 words header: "NSMP", version 1, log2(slots), 128 columns,
///                    136 bytes per slot
///   slots, 68 words: key hash (2 words), size in words (2 words, 0 = empty),
///                    128 loudness bytes (high byte first; 0 = no audio,
///                    1..255 = -48..0 dBFS)
///
/// A song's slot is (hash & (slots - 1)), then the next ones until the key
/// matches or a slot is empty. The key is the size in words and an FNV-1a
/// hash over the file's first 256 words as FAT_fread gives them. Without a
/// map the screen still jumps, over a flat line.
///
/// Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "menu.h"
#include "menu_assert.h"
#include "../system/sys_main.h"
#include "../fat/fat.h"
#include "../audio/audio.h"
#include "../ui/ui.h"
#include "../ui/playQ.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
extern void			smJump(void);	// tmplt_player.inc texts
extern void			smNoMap(void);

#define SM_FLD_TIME		1
#define SM_FLD_HINT		2
#define SM_FLD_WAVE		3
#define SM_COLS			128
#define SM_SLOTWORDS	68		// 136 bytes
#define SM_HDRWORDS		16
#define SM_MAXPROBE		64
#define SM_MINSPAN		32		// map units (255 = 48 dB, so 6 dB)
#define SM_STEP			4		// columns per held FF/REW repeat

/*-- STATIC DATA ------------------------------------------------------------*/
static unsigned char	smMap[SM_COLS];	// loudness per column, 0 = none
// also used by the Lyrics screen (MENU__lyrics.c; never open at the same time),
// on-chip room being short
unsigned short			smBuf[SM_SLOTWORDS];	// a whole slot (also the key's 64-word chunks)
File					smFile;
static int				smHave;		// smMap is from songmap.dat
static int				smCur;		// cursor column
static int				smPlay;		// first column not yet played
static unsigned long	smSize;		// song the map is for (words)
static unsigned long	smClus;
static int				smLo, smHi;	// shown loudness range
static char				smTime[24];	// "1:23 / 3:45", up to "99999:59 / 99999:59"
static const char		smMapName[] = "songmap.dat";

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(_smKey, ".menu_code")
// FNV-1a over the song's first 256 words (zeros past its end).
static unsigned long _smKey(const char * path)
{
	unsigned long	h = 0x811C9DC5UL;
	int				i, j, eof = 0;

	if(NULL == FAT_bfopen(path, rb, &smFile)) return 0;
	for(i = 0; i < 256; i += 64)
	{
		for(j = 0; j < 64; j++) smBuf[j] = 0;
		if(!eof && (FAT_fread(&smFile, smBuf, 64) < 64)) eof = 1;
		for(j = 0; j < 64; j++)
		{
			h ^= smBuf[j];
			h = (h * 0x01000193UL) & 0xFFFFFFFFUL;	// 32 bits also off the DSP
		}
	}
	FAT_fclose(&smFile);
	return h;
}

#pragma CODE_SECTION(_smRange, ".menu_code")
// Shown range: from the song's quiet end (the loudness 1/16 of its columns
// are below; quieter ones show as a line) to its loudest column, at least
// SM_MINSPAN wide so a steady song is not blown up.
static void _smRange(void)
{
	int		i, j, n = 0, k, below;

	smHi = 0;
	for(i = 0; i < SM_COLS; i++)
	{
		if(smMap[i] > smHi) smHi = smMap[i];
		if(smMap[i]) n++;
	}
	smLo = 0;
	k = n / 16;
	for(i = 0; i < SM_COLS; i++)
	{
		if(0 == smMap[i]) continue;
		below = 0;
		for(j = 0; j < SM_COLS; j++) if(smMap[j] && (smMap[j] < smMap[i])) below++;
		if((below <= k) && (smMap[i] > smLo)) smLo = smMap[i];
	}
	if(smLo > 0) smLo--;				// the k-th quietest still shows
	if(smHi - smLo < SM_MINSPAN) smLo = (smHi > SM_MINSPAN)? smHi - SM_MINSPAN : 0;
}

#pragma CODE_SECTION(_smLoad, ".menu_code")
// Find the playing song's map; smHave says if there is one.
static void _smLoad(void)
{
	st_PLAYQ *		q = UI_playQcurrent();
	char			name[8 + sizeof(smMapName)];
	unsigned long	key, slots, s, size, hdr;
	int				i, probe;

	smHave = 0;
	smSize = Audio.file.size;
	smClus = Audio.file.startClus;
	for(i = 0; i < SM_COLS; i++) smMap[i] = 0;
	if((NULL == q) || (0 == smSize)) return;

	// songmap.dat in the root of the song's disk ("C:/...")
	for(i = 0; (i < 3) && q->fname[i]; i++) name[i] = q->fname[i];
	if((i < 3) || (name[1] != ':')) return;
	for(probe = 0; smMapName[probe]; probe++) name[i++] = smMapName[probe];
	name[i] = 0;

	key = _smKey(q->fname);
	if(NULL == FAT_bfopen(name, rb, &smFile)) return;
	if(FAT_fread(&smFile, smBuf, SM_HDRWORDS) != SM_HDRWORDS) goto done;
	if((smBuf[0] != 0x4E53) || (smBuf[1] != 0x4D50) || (smBuf[2] != 1) ||
	   (smBuf[3] > 20) || (smBuf[4] != SM_COLS) || (smBuf[5] != 2 * SM_SLOTWORDS)) goto done;
	slots = 1UL << smBuf[3];
	s = key & (slots - 1);
	for(probe = 0; probe < SM_MAXPROBE; probe++)
	{
		hdr = SM_HDRWORDS + s * SM_SLOTWORDS;
		if(FALSE == FAT_fseek(&smFile, (long)hdr, SEEK_HEAD)) goto done;
		if(FAT_fread(&smFile, smBuf, SM_SLOTWORDS) != SM_SLOTWORDS) goto done;
		size = ((unsigned long)smBuf[2] << 16) | smBuf[3];
		if(0 == size) goto done;		// empty slot: no map
		if((size == smSize) && ((((unsigned long)smBuf[0] << 16) | smBuf[1]) == key))
		{
			for(i = 0; i < SM_COLS / 2; i++)
			{
				smMap[2 * i]     = (unsigned char)(smBuf[4 + i] >> 8);
				smMap[2 * i + 1] = (unsigned char)(smBuf[4 + i] & 0xFF);
			}
			smHave = 1;
			goto done;
		}
		s = (s + 1) & (slots - 1);
	}
done:
	FAT_fclose(&smFile);

	_smRange();
}

#pragma CODE_SECTION(_smColOf, ".menu_code")
// Column of word position p.
static int _smColOf(unsigned long p)
{
	int c;
	if(0 == smSize) return 0;
	if(p >= smSize) return SM_COLS;
	// p * 128 / size without overflowing 32 bits
	c = (int)(p / (smSize / SM_COLS + 1));
	while((c < SM_COLS) && ((smSize / SM_COLS) * (c + 1) + ((smSize % SM_COLS) * (c + 1)) / SM_COLS <= p)) c++;
	while((c > 0) && ((smSize / SM_COLS) * c + ((smSize % SM_COLS) * c) / SM_COLS > p)) c--;
	return c;
}

#pragma CODE_SECTION(_smBox, ".menu_code")
static void _smBox(short x0, short y0, short x1, short y1, int clr)
{
	st_RECT		r;
	st_BRUSH	brush;
	LCD_setPen(NULL);
	if(clr) { brush.clr = clr; LCD_setBrush(&brush); }
	else LCD_setBrush(NULL);
	r.ul.x = x0; r.ul.y = y0; r.br.x = x1; r.br.y = y1;
	LCD_drawRect(&r);
}

#pragma CODE_SECTION(_smDrawCol, ".menu_code")
// One column: a bar around the middle, darker where played; the cursor
// column is inverted and marked above and below.
static void _smDrawCol(st_FIELD * pFld, int c)
{
	short	x = pFld->rc.ul.x + c;
	short	y0 = pFld->rc.ul.y, y1 = pFld->rc.br.y;
	short	mid = (y0 + y1) / 2, half = (y1 - y0) / 2 - 1, h;
	int		v = smMap[c], cur = (c == smCur);

	if(!smHave) h = 0;
	else if(0 == v) h = -1;					// no audio here (tags)
	else if(v <= smLo) h = 0;
	else if(smHi == smLo) h = half;
	else h = (short)(((long)(v - smLo) * half) / (smHi - smLo));

	_smBox(x, y0, x, y1, cur? 3 : 0);
	if(h >= 0) _smBox(x, mid - h, x, mid + h, cur? 0 : (c < smPlay)? 3 : 2);
	// cursor marks outside the picture
	_smBox(x, y0 - 3, x, y0 - 1, cur? 3 : 0);
	_smBox(x, y1 + 1, x, y1 + 3, cur? 3 : 0);
}

#pragma CODE_SECTION(_smNum, ".menu_code")
// "m:ss" of s seconds at p; returns the end.
static char * _smNum(char * p, unsigned long s)
{
	unsigned	m = (unsigned)(s / 60), n = (unsigned)(s % 60);
	char		d[6];
	int			k = 0;
	do { d[k++] = (char)('0' + m % 10); m /= 10; } while(m && (k < 5));
	while(k) *p++ = d[--k];
	*p++ = ':';
	*p++ = (char)('0' + n / 10);
	*p++ = (char)('0' + n % 10);
	return p;
}

#pragma CODE_SECTION(_smText, ".menu_code")
// Time at the cursor and the song's length.
static void _smText(st_MENUTMPLT * pTmplt)
{
	char *			p = smTime;
	unsigned long	d = Audio.duration;
	if(d)
	{
		p = _smNum(p, (d * smCur) / SM_COLS);
		*p++ = ' '; *p++ = '/'; *p++ = ' ';
		p = _smNum(p, d);
	}
	*p = 0;
	pTmplt->fld[SM_FLD_TIME].dptr = (ULONG)smTime;
	pTmplt->fld[SM_FLD_HINT].dptr = smHave? (ULONG)smJump : (ULONG)smNoMap;
}

#pragma CODE_SECTION(_smRedraw, ".menu_code")
static void _smRedraw(st_FIELD * pFld)
{
	LCD_setPen(NULL);
	LCD_setBrush(NULL);
	LCD_drawRect(&pFld->rc);
	LCD_printFld(pFld, NULL);
}

#pragma CODE_SECTION(_smDrawAll, ".menu_code")
static void _smDrawAll(st_MENUTMPLT * pTmplt)
{
	int c;
	for(c = 0; c < SM_COLS; c++) _smDrawCol(&pTmplt->fld[SM_FLD_WAVE], c);
}

#pragma CODE_SECTION(_smMove, ".menu_code")
static void _smMove(st_MENUTMPLT * pTmplt, int d)
{
	int old = smCur;
	smCur += d;
	if(smCur < 0) smCur = 0;
	if(smCur > SM_COLS - 1) smCur = SM_COLS - 1;
	if(smCur == old) return;
	_smDrawCol(&pTmplt->fld[SM_FLD_WAVE], old);
	_smDrawCol(&pTmplt->fld[SM_FLD_WAVE], smCur);
	_smText(pTmplt);
	_smRedraw(&pTmplt->fld[SM_FLD_TIME]);
}

#pragma CODE_SECTION(_smPlayed, ".menu_code")
// Move the played part to where the song is now.
static void _smPlayed(st_MENUTMPLT * pTmplt, int now)
{
	int c, a = smPlay, b = now;
	if(a == b) return;
	smPlay = now;
	if(a > b) { c = a; a = b; b = c; }
	if(b > SM_COLS) b = SM_COLS;
	for(c = a; c < b; c++) _smDrawCol(&pTmplt->fld[SM_FLD_WAVE], c);
}

#pragma CODE_SECTION(MENU__createSongmapMenu, ".menu_code")
void MENU__createSongmapMenu(HMENU menu)
{
	st_MENUTMPLT * 	pTmplt = &MENU_regist[menu].tmplt;

	_smLoad();
	smPlay = _smColOf(Audio.fptr);
	smCur = (smPlay < SM_COLS)? smPlay : SM_COLS - 1;
	_smText(pTmplt);
	MENU__create(menu);
	_smDrawAll(pTmplt);
}

#pragma CODE_SECTION(MENU__songmapAction, ".menu_code")
void MENU__songmapAction( HMENU menu, MENUACTION actID)
{
	st_MENUTMPLT *	pTmplt = &MENU_regist[menu].tmplt;
	unsigned long	p;
	int				c;

	if(((int)actID & 0xC000) == (int)MENU_JUMPDN)
	{
		_smMove(pTmplt, SM_STEP);
		return;
	}
	if(((int)actID & 0xC000) == (int)MENU_JUMPUP)
	{
		_smMove(pTmplt, -SM_STEP);
		return;
	}
	switch ( actID )
	{
		case MENU_2PREV:
		case MENU_RWD:
			_smMove(pTmplt, -1);
			return;
		case MENU_2NEXT:
		case MENU_FWD:
			_smMove(pTmplt, 1);
			return;
		case MENU_SELECT:
			if((0 == smSize) || (Audio.file.size != smSize)) return;
			c = smCur;
			// not into the tags in front of the audio
			if(smHave) while((c < SM_COLS - 1) && (0 == smMap[c])) c++;
			p = (smSize / SM_COLS) * c + ((smSize % SM_COLS) * c) / SM_COLS;
			AUDIO_setFilePtr(p);
			_smPlayed(pTmplt, c);
			return;
		case MENU_TIME_UPDT:
			// next song: its map
			if((Audio.file.size != smSize) || (Audio.file.startClus != smClus))
			{
				_smLoad();
				smPlay = _smColOf(Audio.fptr);
				smCur = (smPlay < SM_COLS)? smPlay : SM_COLS - 1;
				_smText(pTmplt);
				_smDrawAll(pTmplt);
				_smRedraw(&pTmplt->fld[SM_FLD_TIME]);
				_smRedraw(&pTmplt->fld[SM_FLD_HINT]);
				return;
			}
			_smPlayed(pTmplt, _smColOf(Audio.fptr));
			return;
		default:
			return;
	}
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
