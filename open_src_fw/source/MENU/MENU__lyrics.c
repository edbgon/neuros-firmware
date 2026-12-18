/*****************************************************************************
                           C   M O D U L E   F I L E

    bobris: Now Playing (Right) > Lyrics.

******************************************************************************/

/// @file
///
/// Synced lyrics of the playing song: the line being sung (marked by a
/// bar on the left), the one before and the ones after, word-wrapped.
/// Up/Down set the volume and FF/REW skip and seek, as on Now Playing
/// (UI_SF_menu.c passes them on). Select switches to timing: then Up/Down
/// shift the lyrics (0.2 s a press; kept until the song changes) until
/// Select again or 3 s without a press. Left (Back) closes. Nothing is
/// drawn while a window (volume) covers the screen; it is drawn whole
/// when it shows again.
///
/// The lyrics are gathered on the PC by neuros-db (lyrics.rs) and kept in
/// lyrics.dat in the root of the song's disk, found by the same file key
/// as the song maps (MENU__songmap.c):
///
///   header, 16 words: "NL" "YR", version (1), log2(slots), zeros
///   slots, 6 words:   key hash (2 words), size in words (2 words,
///                     0 = empty), offset of the song's block in words
///                     (2 words)
///   block:            lines n, text bytes, time[n] (1/10 s, rising),
///                     start[n + 1] (byte offset of each line in the
///                     text), text (two characters a word, first high)
///
/// Only the line table stays in memory; the text of the lines shown is
/// read again when the line changes. The play time (Audio.playtime) has
/// whole seconds only, so the screen counts tenths on its own 100 ms
/// timer from when the second last changed.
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
extern void			lyKeys(void);	// tmplt_player.inc texts
extern void			lyNone(void);

#define LY_FLD_ROW0		1		// 8 text rows
#define LY_ROWS			8
#define LY_FLD_HINT		9
#define LY_FLD_MARK		10		// the bar beside the current line
#define LY_MAXLINES		250		// as neuros-db (MAX_LINES)
#define LY_MAXLINE		160		// characters (MAX_LINE)
#define LY_ROWCHARS		43		// characters a row holds at most
#define LY_WIDTH		124		// pixels a row holds (field 4..127)
#define LY_TICKS		5		// TMR_main ticks (20 ms) between looks
#define LY_HDRWORDS		16
#define LY_SLOTWORDS	6
#define LY_MAXPROBE		64
#define LY_OFSSTEP		2		// tenths of a second a press
#define LY_OFSMAX		100
#define LY_TIMING		30		// looks (3 s) timing stays on after a press
#define LY_WRAPS		16		// rows of one line kept while wrapping

/*-- STATIC DATA ------------------------------------------------------------*/
// in the UI-only external SRAM union (Neuros200.cmd, .lyr_sramdata)
#pragma DATA_SECTION(lyTime, ".lyr_sram")
#pragma DATA_SECTION(lyStart, ".lyr_sram")
#pragma DATA_SECTION(lyRow, ".lyr_sram")
#pragma DATA_SECTION(lyRowLine, ".lyr_sram")
#pragma DATA_SECTION(lyHint, ".lyr_sram")
#pragma DATA_SECTION(lyText, ".lyr_sram")
#pragma DATA_SECTION(lyN, ".lyr_sram")
#pragma DATA_SECTION(lyTextAt, ".lyr_sram")
#pragma DATA_SECTION(lySize, ".lyr_sram")
#pragma DATA_SECTION(lyClus, ".lyr_sram")
#pragma DATA_SECTION(lyCur, ".lyr_sram")
#pragma DATA_SECTION(lySec, ".lyr_sram")
#pragma DATA_SECTION(lyTenth, ".lyr_sram")
#pragma DATA_SECTION(lyRowsUsed, ".lyr_sram")
#pragma DATA_SECTION(lyName, ".lyr_sram")
static unsigned short	lyTime[LY_MAXLINES];		// line starts, 1/10 s
static unsigned short	lyStart[LY_MAXLINES + 1];	// line text, bytes
static char				lyRow[LY_ROWS][LY_ROWCHARS + 1];
static short			lyRowLine[LY_ROWS];			// line of each row, -1 none
static char				lyHint[20];
static char				lyText[LY_MAXLINE + 1];

// on-chip: FAT reads go here (Song Map's; the two screens are never open
// together and on-chip memory is full)
extern File				smFile;
extern unsigned short	smBuf[];			// 68 words
#define lyFile			smFile
#define lyBuf			smBuf
#define LY_CHUNK		64
static int				lyN;			// lines; 0 = no lyrics
static unsigned long	lyTextAt;		// first word of the text in lyrics.dat
static unsigned long	lySize;			// song the lyrics are for (words)
static unsigned long	lyClus;
static int				lyCur;			// line shown as current (-1 before the first)
static unsigned long	lySec;			// Audio.playtime at the last look
static int				lyTenth;		// tenths since it changed
static int				lyRowsUsed;
static char				lyName[3 + 11];	// "C:/lyrics.dat"
static int				lyOfs;			// timing shift, tenths (+ = sooner); 0 for each new song
static int				lyTiming;		// > 0: Up/Down shift the timing (looks left)
static int				lyCovered;		// a window lay over the screen at the last look

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(_lyName, ".sram1_resident")
// "X:/lyrics.dat" for the song's disk; 0 if the path has no drive.
static int _lyName(const char * song)
{
	static const char	n[] = "lyrics.dat";
	int					i;
	if(!song[0] || (song[1] != ':') || (song[2] != '/')) return 0;
	lyName[0] = song[0]; lyName[1] = ':'; lyName[2] = '/';
	for(i = 0; n[i]; i++) lyName[3 + i] = n[i];
	lyName[3 + i] = 0;
	return 1;
}

#pragma CODE_SECTION(MENU__songKey, ".sram1_resident")
/// FNV-1a over the song's first 256 words (zeros past its end), as songmap;
/// also the Cover screen's (MENU__cover.c). Uses smFile and smBuf.
unsigned long MENU__songKey(const char * path)
{
	unsigned long	h = 0x811C9DC5UL;
	int				i, j, eof = 0;

	if(NULL == FAT_bfopen(path, rb, &lyFile)) return 0;
	for(i = 0; i < 256; i += 64)
	{
		for(j = 0; j < 64; j++) lyBuf[j] = 0;
		if(!eof && (FAT_fread(&lyFile, lyBuf, 64) < 64)) eof = 1;
		for(j = 0; j < 64; j++)
		{
			h ^= lyBuf[j];
			h = (h * 0x01000193UL) & 0xFFFFFFFFUL;
		}
	}
	FAT_fclose(&lyFile);
	return h;
}

#pragma CODE_SECTION(_lyLong, ".sram1_resident")
static unsigned long _lyLong(const unsigned short * p)
{
	return ((unsigned long)p[0] << 16) | p[1];
}

#pragma CODE_SECTION(_lyTable, ".sram1_resident")
// n words of lyrics.dat into dst, through lyBuf (lyFile is at them).
static int _lyTable(unsigned short * dst, int n)
{
	int k, j;
	while(n > 0)
	{
		k = (n > 64)? 64 : n;
		if(FAT_fread(&lyFile, lyBuf, k) != k) return 0;
		for(j = 0; j < k; j++) *dst++ = lyBuf[j];
		n -= k;
	}
	return 1;
}

#pragma CODE_SECTION(_lyLoad, ".sram1_resident")
// Find the playing song's lyrics; lyN = 0 if there are none.
static void _lyLoad(void)
{
	st_PLAYQ *		q = UI_playQcurrent();
	unsigned long	key, slots, s, off;
	int				probe, i, n;

	lyN = 0;
	lyCur = -2;
	// bobris: a new song starts with no timing shift (.bss is not zeroed
	// at boot, so lyOfs held garbage, often shown as 10 s, before this)
	if((lySize != Audio.file.size) || (lyClus != Audio.file.startClus)) lyOfs = 0;
	lySize = Audio.file.size;
	lyClus = Audio.file.startClus;
	if((NULL == q) || (0 == lySize) || !_lyName(q->fname)) return;
	key = MENU__songKey(q->fname);

	if(NULL == FAT_bfopen(lyName, rb, &lyFile)) return;
	if(FAT_fread(&lyFile, lyBuf, LY_HDRWORDS) != LY_HDRWORDS) goto done;
	if((lyBuf[0] != 0x4E4C) || (lyBuf[1] != 0x5952) || (lyBuf[2] != 1) || (lyBuf[3] > 20)) goto done;
	slots = 1UL << lyBuf[3];
	s = key & (slots - 1);
	for(probe = 0; probe < LY_MAXPROBE; probe++)
	{
		if(FALSE == FAT_fseek(&lyFile, (long)(LY_HDRWORDS + s * LY_SLOTWORDS), SEEK_HEAD)) goto done;
		if(FAT_fread(&lyFile, lyBuf, LY_SLOTWORDS) != LY_SLOTWORDS) goto done;
		if(0 == _lyLong(&lyBuf[2])) goto done;			// empty: not there
		if((_lyLong(&lyBuf[0]) == key) && (_lyLong(&lyBuf[2]) == lySize)) break;
		s = (s + 1) & (slots - 1);
	}
	if(probe == LY_MAXPROBE) goto done;
	off = _lyLong(&lyBuf[4]);
	if(FALSE == FAT_fseek(&lyFile, (long)off, SEEK_HEAD)) goto done;
	if(FAT_fread(&lyFile, lyBuf, 2) != 2) goto done;
	n = (int)lyBuf[0];
	if((n <= 0) || (n > LY_MAXLINES)) goto done;
	if(!_lyTable(lyTime, n)) goto done;
	if(!_lyTable(lyStart, n + 1)) goto done;
	for(i = 0; i < n; i++)
		if((lyStart[i + 1] < lyStart[i]) || (lyStart[i + 1] - lyStart[i] > LY_MAXLINE)) goto done;
	lyTextAt = off + 2 + n + n + 1;
	lyN = n;
done:
	FAT_fclose(&lyFile);
}

#pragma CODE_SECTION(_lyRead, ".sram1_resident")
// Line i's text into lyText (0-terminated); its length.
static int _lyRead(int i)
{
	unsigned short	a = lyStart[i], len = lyStart[i + 1] - lyStart[i];
	int				w = (int)(((a & 1) + len + 1) / 2), k = 0, c, b, n, at = 0;

	lyText[0] = 0;
	if(0 == len) return 0;
	if(NULL == FAT_bfopen(lyName, rb, &lyFile)) return 0;
	if(FALSE != FAT_fseek(&lyFile, (long)(lyTextAt + a / 2), SEEK_HEAD))
	{
		// LY_CHUNK words at a time; byte b of the run is in word b >> 1
		b = (int)(a & 1);
		while((at < w) && (k < (int)len))
		{
			n = ((w - at) > LY_CHUNK)? LY_CHUNK : (w - at);
			if(FAT_fread(&lyFile, lyBuf, n) != n) { k = 0; break; }
			for(c = 0; (c < 2 * n - b) && (k < (int)len); c++)
			{
				int x = b + c;
				lyText[k++] = (char)((x & 1)? (lyBuf[x >> 1] & 0xFF) : (lyBuf[x >> 1] >> 8));
			}
			at += n;
			b = 0;
		}
	}
	FAT_fclose(&lyFile);
	lyText[k] = 0;
	return k;
}

#pragma CODE_SECTION(_lyWrap, ".sram1_resident")
// Line `line` (in lyText, len chars) as rows from lyRowsUsed on, at most
// max of them; with last only its last row.
static void _lyWrap(int line, int len, int max, int last)
{
	int		p = 0, q, brk, wid, r, k, rows = 0;
	int		from[LY_WRAPS], to[LY_WRAPS];	// past LY_WRAPS rows the last slot is reused

	LCD_setFont(FONT_TITLE10);
	do
	{
		while((p < len) && (' ' == lyText[p])) p++;
		wid = 0; brk = -1;
		for(q = p; (q < len) && (q - p < LY_ROWCHARS); q++)
		{
			wid += LCD__charWidth((unsigned char)lyText[q]) + 1;
			if(wid > LY_WIDTH + 1) break;
			if(' ' == lyText[q]) brk = q;
		}
		if((q < len) && (brk > p)) q = brk;		// at the last space
		if(q == p) q = p + 1;					// a character at least
		if(q > len) q = len;
		k = (rows < LY_WRAPS)? rows : LY_WRAPS - 1;
		from[k] = p; to[k] = q;
		if(rows < LY_WRAPS) rows++;
		p = q;
	} while(p < len);

	for(k = last? rows - 1 : 0; (k < rows) && (max > 0); k++, max--)
	{
		r = lyRowsUsed++;
		for(q = 0; q < to[k] - from[k]; q++) lyRow[r][q] = lyText[from[k] + q];
		lyRow[r][q] = 0;
		lyRowLine[r] = (short)line;
	}
}

#pragma CODE_SECTION(_lyBox, ".sram1_resident")
static void _lyBox(short x0, short y0, short x1, short y1, int clr)
{
	st_RECT		r;
	st_BRUSH	brush;
	LCD_setPen(NULL);
	if(clr) { brush.clr = clr; LCD_setBrush(&brush); }
	else LCD_setBrush(NULL);
	r.ul.x = x0; r.ul.y = y0; r.br.x = x1; r.br.y = y1;
	LCD_drawRect(&r);
}

#pragma CODE_SECTION(_lyRedraw, ".sram1_resident")
static void _lyRedraw(st_FIELD * pFld)
{
	LCD_setPen(NULL);
	LCD_setBrush(NULL);
	LCD_drawRect(&pFld->rc);
	LCD_printFld(pFld, NULL);
}

#pragma CODE_SECTION(_lyRows, ".sram1_resident")
// The rows around line cur (-1: before the first line), and draw them.
static void _lyRows(st_MENUTMPLT * pTmplt, int cur)
{
	st_FIELD *	m = &pTmplt->fld[LY_FLD_MARK];
	int			i, r, len;
	short		y;

	lyRowsUsed = 0;
	for(r = 0; r < LY_ROWS; r++) { lyRow[r][0] = 0; lyRowLine[r] = -1; }
	if(lyN)
	{
		// the end of the line before, then the current one and on
		if(cur >= 1)
		{
			len = _lyRead(cur - 1);
			_lyWrap(cur - 1, len, 1, 1);
		}
		for(i = (cur < 0)? 0 : cur; (i < lyN) && (lyRowsUsed < LY_ROWS); i++)
		{
			len = _lyRead(i);
			_lyWrap(i, len, LY_ROWS - lyRowsUsed, 0);
		}
	}
	for(r = 0; r < LY_ROWS; r++)
	{
		pTmplt->fld[LY_FLD_ROW0 + r].dptr = (ULONG)lyRow[r];
		_lyRedraw(&pTmplt->fld[LY_FLD_ROW0 + r]);
	}
	// the bar beside the current line's rows
	_lyBox(m->rc.ul.x, m->rc.ul.y, m->rc.br.x, m->rc.br.y, 0);
	for(r = 0; r < LY_ROWS; r++)
	{
		if((cur < 0) || (lyRowLine[r] != cur)) continue;
		y = pTmplt->fld[LY_FLD_ROW0 + r].rc.ul.y;
		_lyBox(m->rc.ul.x, y, m->rc.ul.x + 1, pTmplt->fld[LY_FLD_ROW0 + r].rc.br.y, 3);
	}
}

#pragma CODE_SECTION(_lyHint, ".sram1_resident")
// "Up/Down: timing", "Timing +0.4 s" or "No lyrics: ...".
static void _lyHint(st_MENUTMPLT * pTmplt)
{
	char *	p = lyHint;
	int		a = (lyOfs < 0)? -lyOfs : lyOfs;

	if(0 == lyN) pTmplt->fld[LY_FLD_HINT].dptr = (ULONG)lyNone;
	else if((0 == lyOfs) && !lyTiming) pTmplt->fld[LY_FLD_HINT].dptr = (ULONG)lyKeys;
	else
	{
		if(lyTiming)
		{
			*p++ = 'U'; *p++ = 'p'; *p++ = '/'; *p++ = 'D'; *p++ = 'o'; *p++ = 'w'; *p++ = 'n'; *p++ = ':'; *p++ = ' ';
		}
		else
		{
			*p++ = 'T'; *p++ = 'i'; *p++ = 'm'; *p++ = 'i'; *p++ = 'n'; *p++ = 'g'; *p++ = ' ';
		}
		if(lyOfs) *p++ = (lyOfs > 0)? '+' : '-';
		if(a >= 100) *p++ = (char)('0' + a / 100);
		*p++ = (char)('0' + (a / 10) % 10);
		*p++ = '.';
		*p++ = (char)('0' + a % 10);
		*p++ = ' '; *p++ = 's';
		*p = 0;
		pTmplt->fld[LY_FLD_HINT].dptr = (ULONG)lyHint;
	}
	_lyRedraw(&pTmplt->fld[LY_FLD_HINT]);
}

#pragma CODE_SECTION(_lyLine, ".sram1_resident")
// The line at time t (tenths): the last one started by then, -1 before.
static int _lyLine(long t)
{
	int lo = 0, hi = lyN - 1, mid, r = -1;
	while(lo <= hi)
	{
		mid = (lo + hi) / 2;
		if((long)lyTime[mid] <= t) { r = mid; lo = mid + 1; }
		else hi = mid - 1;
	}
	return r;
}

#pragma CODE_SECTION(_lyLook, ".sram1_resident")
// Where the song is now; redraw when the line changed (or force).
static void _lyLook(st_MENUTMPLT * pTmplt, int force)
{
	int		c;
	long	t;

	if(Audio.playtime != lySec)
	{
		lySec = Audio.playtime;
		lyTenth = 0;
	}
	else if(lyTenth < 9) lyTenth++;
	t = (long)lySec * 10 + lyTenth + lyOfs;
	c = lyN? _lyLine(t) : -1;
	if(force || (c != lyCur))
	{
		lyCur = c;
		_lyRows(pTmplt, c);
	}
}

#pragma CODE_SECTION(_lyAll, ".sram1_resident")
// A new song: its lyrics and everything drawn.
static void _lyAll(st_MENUTMPLT * pTmplt)
{
	_lyLoad();
	lySec = Audio.playtime;
	lyTenth = -1;						// the look below makes it 0
	_lyHint(pTmplt);
	_lyLook(pTmplt, 1);
}

#pragma CODE_SECTION(MENU__createLyricsMenu, ".sram1_resident")
void MENU__createLyricsMenu(HMENU menu)
{
	st_MENUTMPLT * 	pTmplt = &MENU_regist[menu].tmplt;
	int				r;

	for(r = 0; r < LY_ROWS; r++)
	{
		lyRow[r][0] = 0;
		pTmplt->fld[LY_FLD_ROW0 + r].dptr = (ULONG)lyRow[r];
	}
	lyN = 0;
	lyTiming = 0;
	lyCovered = 0;
	pTmplt->fld[LY_FLD_HINT].dptr = (ULONG)lyKeys;
	MENU__create(menu);
	_lyAll(pTmplt);
	TMR_create(TMR_GTUNER, LY_TICKS, TGTUNER, 0, AUTO_RELOAD);
}

#pragma CODE_SECTION(MENU__lyricsTiming, ".sram1_resident")
/// Up/Down shift the timing now (else UI_SF_menu.c sends them on for the volume).
int MENU__lyricsTiming(void)
{
	return lyTiming > 0;
}

#pragma CODE_SECTION(MENU__lyricsAction, ".sram1_resident")
void MENU__lyricsAction( HMENU menu, MENUACTION actID)
{
	st_MENUTMPLT *	pTmplt = &MENU_regist[menu].tmplt;

	if((int)actID & 0x8000) return;		// list jumps: nothing to jump through
	switch ( actID )
	{
		case MENU_SELECT:					// timing on / off
			if(0 == lyN) return;
			lyTiming = lyTiming? 0 : LY_TIMING;
			_lyHint(pTmplt);
			return;
		case MENU_2PREV:					// Up: lyrics sooner (timing only)
		case MENU_2NEXT:					// Down: later
			if((0 == lyN) || !lyTiming) return;
			lyTiming = LY_TIMING;
			lyOfs += (MENU_2PREV == actID)? LY_OFSSTEP : -LY_OFSSTEP;
			if(lyOfs > LY_OFSMAX) lyOfs = LY_OFSMAX;
			if(lyOfs < -LY_OFSMAX) lyOfs = -LY_OFSMAX;
			_lyHint(pTmplt);
			lyTenth--;						// the look below counts it again
			_lyLook(pTmplt, 0);
			return;
		case MENU_TIME_UPDT:
			// a window (volume) over the screen: draw nothing; all again after
			if(Menu.level != menu)
			{
				lyCovered = 1;
				return;
			}
			if(lyTiming && (0 == --lyTiming)) _lyHint(pTmplt);
			// next song: its lyrics
			if((Audio.file.size != lySize) || (Audio.file.startClus != lyClus))
			{
				lyCovered = 0;
				_lyAll(pTmplt);
				return;
			}
			if(lyCovered)
			{
				lyCovered = 0;
				_lyHint(pTmplt);
				lyTenth--;					// the look below counts it again
				_lyLook(pTmplt, 1);
				return;
			}
			_lyLook(pTmplt, 0);
			return;
		case MENU_CLOSE:
			lyTiming = 0;
			TMR_delete(TMR_GTUNER);
			return;
		default:
			return;
	}
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
