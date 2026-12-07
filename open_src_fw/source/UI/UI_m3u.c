/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2004 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides M3U playlist support rountines.
///
/// <B>REVISION</B>
/// @li 04/27/2004 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "m3u.h"
#include "m3u_assert.h"
#include "../fat/fat.h"
#include "../menu/tmplt.h"
#ifdef M3U_SUPPORT

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
typedef struct
{
	unsigned int	flag;
	unsigned short	entryNum;
	unsigned short	actvItem;
	unsigned short  curItem;
	int				mode;
	File 			m3u;
	#ifdef INDEXED_Q
	File 			idx;
	#endif
	unsigned char 	cwp[FAT_MAXLFN];
} st_M3U;


static unsigned short 	_m3uFindEntry(st_M3U *, 
									unsigned short *, 
									unsigned short *, 
									unsigned short *, 
									int);
static int 				_m3uEntryType(unsigned short *);
static unsigned short * _m3uNextLine(unsigned short *, unsigned short);


#define _M3U_PATH 			0
#define _M3U_TITLE 			1
#define _M3U_ALBUM			2
#define _M3U_ARTIST			3
#define _M3U_GENRE			4
#define _M3U_SIZE			5
#define _M3U_DURATION		6
#define _M3U_NEWENTRY		7
#define _M3U_DELETEDENTRY	8
#define _M3U_COMMENT		15


// M3U structure control flag bit definitions.
#define F_M3U_IS_NEUROS_FORMAT	0x0001

/*-- STATIC DATA ------------------------------------------------------------*/

st_M3U M3U_obj[MAX_CONCURRENT_M3U];
unsigned short M3U_reg[MAX_CONCURRENT_M3U];

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/

#pragma CODE_SECTION(UI_m3uInit, ".sram3_resident")
///
/// Function checks to initialize the M3U controls.
///
void UI_m3uInit(void)
{
	unsigned short 	ii;
	File *			fp;
	unsigned char	fname[16];
	
	for(ii = 0; ii < MAX_CONCURRENT_M3U; ii++ )
	{
		M3U_reg[ii] = 0;	
	}

 	// Create the default "neuros.m3u" play queue.
	FAT_cd(strDISKD);
	GEN_readXstr((ULONG)text_NEUROSM3U, (USHORT*)fname, 16);
	fp = FAT_fopen((const char *)fname, rb);
	if(NULL == fp)
	{
		unsigned short buf[NM3U_HEADER_LEN];
		FAT_cd(strDISKD);
		fp = FAT_fopen((const char *)fname, wb);
		if(NULL == fp) SYS_die(M3U_DEFAULTQ_CREATE_FAILED);
		GEN_readXstr((ULONG)text_NEUROS_PLAYLIST, (USHORT*)buf, NM3U_HEADER_LEN);
		FAT_fwrite(fp, buf, NM3U_HEADER_LEN);
		FAT_fclose(fp);
		
		#ifdef INDEXED_Q
		GEN_readXstr((ULONG)text_NEUROSM3U_IDX, (USHORT*)fname, 16);
		fp = FAT_fopen(fname, wb);
		if(NULL == fp) SYS_die(M3U_DEFAULTQ_CREATE_FAILED2);
		GEN_readXdata((ULONG)text_NEUROSM3U_IDX_HEADER, (USHORT*)buf, 8);
		FAT_fwrite(fp, buf, 8);
		FAT_fclose(fp);
		#endif
	}
	else FAT_fclose(fp);
	
	UI_m3uOpen(NULL, 0);
}


#pragma CODE_SECTION(UI_m3uClear, ".sram3_resident")
///
/// Function clears the given M3U list.
///
/// @param m3uHdl
///				M3U handle.
///
void UI_m3uClear(int m3uHdl)
{
	File *			fp;
	unsigned char	fname[16];
	
	if( (m3uHdl < 0)||(m3uHdl >= MAX_CONCURRENT_M3U) ) return;
	if( 0 == M3U_reg[m3uHdl] ) return;
	
	UI_m3uClose(m3uHdl);
	
	FAT_cd(strDISKD);
	GEN_readXstr((ULONG)text_NEUROSM3U, (USHORT*)fname, 16);
	fp = FAT_fopen((const char *)fname, wb);
	if(NULL == fp){ SYS_die(M3U_DEFAULTQ_CREATE_FAILED);}
	else
	{
		unsigned short buf[NM3U_HEADER_LEN];
	
		GEN_readXstr((ULONG)text_NEUROS_PLAYLIST, (USHORT*)buf, NM3U_HEADER_LEN);
		FAT_fwrite(fp, buf, NM3U_HEADER_LEN);
		FAT_fclose(fp);
	}
	
	// Reopen default m3u handle.
	if(0 == m3uHdl)	UI_m3uOpen(NULL, 0);
}


#pragma CODE_SECTION(UI_m3uRemove, ".sram3_resident")
///
/// Function removes entry from the given M3U list.
///
/// @param m3uHdl
///				M3U handle.
/// @param entry
///				Entry that is going to be removed.
///
void UI_m3uRemove(int m3uHdl, int entry)
{
	st_M3U * 		pM3u;
	File *    		fp;
	unsigned short  entryLen,
					pathLen;
	
	if( (m3uHdl < 0)||(m3uHdl >= MAX_CONCURRENT_M3U) ) return;
	if( 0 == M3U_reg[m3uHdl] ) return;
	
	pM3u = &M3U_obj[m3uHdl];
	pM3u->entryNum--;
	if(0 == pM3u->entryNum) 
	{
		UI_m3uClear(m3uHdl);
		return;
	}
	
	fp   = &pM3u->m3u;
	if(entry == _m3uFindEntry(pM3u, NULL, &entryLen, &pathLen, entry))
	{
		unsigned short comment = ('#'<<8)|' ';
		unsigned short delete  = NM3U_NEW_ENTRY_LO;
		FAT_fseek(fp, 1, SEEK_MID);
		FAT_fwrite(fp, &delete, 1);
		FAT_fseek(fp, (long)(entryLen-pathLen-NM3U_HEADER_FOOTER_LEN-2), SEEK_MID);
		FAT_fwrite(fp, &comment, 1);
		
		FAT_fseek(fp, pathLen, SEEK_MID);
		FAT_fwrite(fp, &delete, 1);
		
		// Void current item.
		pM3u->curItem = 0;		
	}	
	
	FAT_fflush(fp);
}

#pragma CODE_SECTION(UI_m3uChgOrder, ".sram3_resident")
///
/// Function changes M3U entry order.
///
/// @param m3uHdl
///				M3U handle.
/// @param upDown
///				Order change direction. 0: up, 1: down.
///
void UI_m3uChgOrder(int m3uHdl, int upDown)
{
	st_M3U * 		pM3u;
	File *			fp;
	unsigned long	offset;
	unsigned short 	len,
					buf[MAX_M3U_ENTRY_LEN];

	if( (m3uHdl < 0)||(m3uHdl >= MAX_CONCURRENT_M3U) ) return;
	if( 0 == M3U_reg[m3uHdl] ) return;

	pM3u = &M3U_obj[m3uHdl];	
	fp   = &pM3u->m3u;
	
	if(1 == pM3u->entryNum) return;
	
	if(0 == upDown)
	{
		_m3uFindEntry(pM3u, buf, &len, NULL, pM3u->actvItem);
		offset = fp->ptr + len;
		
		pM3u->actvItem -= 1;
		
		if(pM3u->actvItem <= 0)
		{
			unsigned short d;
			
			pM3u->actvItem = pM3u->entryNum;
			while(1)
			{
				FAT_fseek(fp, offset, SEEK_HEAD);
				d = FAT_fread(fp, buf, MAX_M3U_ENTRY_LEN);
				FAT_finsert(fp, offset-len, buf, d, offset+d);
				
				if(d < MAX_M3U_ENTRY_LEN) break;
				else offset += d;
			}
		}
		else
		{
			_m3uFindEntry(pM3u, NULL, NULL, NULL, pM3u->actvItem);
			FAT_finsert(fp, fp->ptr, buf, len, offset);
		}
	}
	else
	{
		if(pM3u->actvItem == pM3u->entryNum) 
		{
			_m3uFindEntry(pM3u, buf, &len, NULL, pM3u->actvItem);
			pM3u->actvItem = 1;
			FAT_finsert(fp, NM3U_HEADER_LEN, buf, len, fp->ptr+len);
		}
		else
		{
			_m3uFindEntry(pM3u, NULL, NULL, NULL, pM3u->actvItem);
			offset = fp->ptr;
			
			pM3u->actvItem += 1;
			_m3uFindEntry(pM3u, buf, &len, NULL, pM3u->actvItem);
			FAT_finsert(fp, offset, buf, len, fp->ptr+len);
		}
	}
	
	FAT_fflush(fp);	
	
	// Void current item.
	pM3u->curItem = 0;	
}

#pragma CODE_SECTION(UI_m3uActvItem, ".sram3_resident")
///
/// Function returns actively selected item of given M3U list.
///
/// @param m3uHdl
///				M3U handle.
/// @return
///				M3U list active selected item.
///
int	UI_m3uActvItem(int m3uHdl)
{
	return M3U_obj[m3uHdl].actvItem;	
}


#pragma CODE_SECTION(UI_m3uActvItemPtr, ".sram3_resident")
///
/// Function returns pointer to the actively selected item of given M3U list.
///
/// @param m3uHdl
///				M3U handle.
/// @return
///				pointer to M3U list active selected item.
///
int * UI_m3uActvItemPtr(int m3uHdl)
{
	return (int*)&M3U_obj[m3uHdl].actvItem;	
}


#pragma CODE_SECTION(UI_m3uEntryNum, ".sram3_resident")
///
/// Function returns total entry number of given M3U list.
///
/// @param m3uHdl
///				M3U handle.
/// @return
///				M3U list total entry number.
///
int	UI_m3uEntryNum(int m3uHdl)
{
	return M3U_obj[m3uHdl].entryNum;
}


#pragma CODE_SECTION(UI_m3uOpen, ".sram3_resident")
///
/// Function checks to open the given M3U file.
///
/// @param name
///				M3U file name.
/// @param mode
///				M3U open mode, 0: neuros read-write mode.
/// @return
///				valid M3U handle if M3U successfully opened, -1 otherwise.
///
int UI_m3uOpen(const char * name, int mode)
{
	unsigned short 	ii;
	st_M3U * 		pM3u;
	
	for(ii = 0; ii < MAX_CONCURRENT_M3U; ii++ )
	{
		if(M3U_reg[ii] == 0) break;
	}
	
	if( MAX_CONCURRENT_M3U == ii ) return -1;
	M3U_reg[ii] = 0x55AA;
	
	pM3u = &M3U_obj[ii];
	pM3u->mode = mode;
	
	// Open m3u file itself.
	if( 0 == mode )
	{
		unsigned char fname[16];
		
		FAT_cd(strDISKD);
		
		GEN_readXstr((ULONG)text_NEUROSM3U, (USHORT*)fname, 16);
		FAT_bfopen((const char *)fname, r_b, &pM3u->m3u);
		
		// Void the current item.
		pM3u->curItem = 0;
		
		#ifdef INDEXED_Q
		GEN_readXstr((ULONG)text_NEUROSM3U_IDX, (USHORT*)fname, 16);
		FAT_bfopen(fname, r_b, &pM3u->idx);		
		#endif
	}
	
	// Fetch number of entries.
	pM3u->actvItem = 1;
	pM3u->entryNum = _m3uFindEntry(pM3u, NULL, NULL, NULL, -1);
	
	return ii;	
}


#pragma CODE_SECTION(UI_m3uClose, ".sram3_resident")
///
/// Function closes the given M3U handle and releases allocated M3U object.
///
/// @param m3uHdl
///				M3U handle.
///
void UI_m3uClose(int m3uHdl)
{
	if( (m3uHdl >= 0)&&(m3uHdl < MAX_CONCURRENT_M3U) )
	{
	 	st_M3U * 	pM3u;
	 	
	 	M3U_reg[m3uHdl] = 0;
	 	pM3u = &M3U_obj[m3uHdl];	
	 	FAT_fclose(&pM3u->m3u);
	 	
	 	#ifdef INDEXED_Q
	 	if(0 == pM3u->mode)	FAT_fclose(&pM3u->idx);
	 	#endif
	}	
}


#pragma CODE_SECTION(UI_m3uGet, ".sram3_resident")
///
/// Function gets specified entry from M3U playlist.
///
/// @param m3uHdl
/// 			M3U handle.
/// @param ent
///				M3U entry, started from 1.
/// @param fname
///				File path name.
/// @param artist
///				Artist name.
/// @param title
///				Title name.
/// @param album
///				Album name
///	@param genre
///				Genre name
/// @param pDuration
///				Duration in seconds of current audio record.				
/// @param pSize
///				Size in kilo-bytes of current audio track file.
/// @return
///			TRUE if track found, otherwise FALSE.
///
BOOL UI_m3uGet(		int				m3uHdl,
					unsigned short 	ent,
					char *			fname,
					char *			artist,
					char *			title,
					char *			album,
					char *			genre,
					ULONG *			pDuration,
					ULONG *			pSize )
{
	st_M3U * 		pM3u;
	unsigned short 	buf[MAX_M3U_ENTRY_LEN];
	unsigned short 	*curln,
					*nextln,
					flag,
					len;
	
	#define TITLE_FOUND 		1
	#define ARTIST_FOUND		2
	#define ALBUM_FOUND			4
	#define GENRE_FOUND			8
	#define DURATION_FOUND		16
	#define SIZE_FOUND			32
	
	if( (m3uHdl < 0)||(m3uHdl >= MAX_CONCURRENT_M3U) ) return FALSE;
	if( 0 == M3U_reg[m3uHdl] ) return FALSE;

	pM3u = &M3U_obj[m3uHdl];	
 	
 	if( ent != _m3uFindEntry(pM3u, buf, NULL, NULL, ent) ) return FALSE;
 	
 	flag = 0;
 	
 	// Interpret entry.
	curln = buf;
		
	while(1)
	{
		nextln = _m3uNextLine(curln, MAX_M3U_ENTRY_LEN);
		switch(_m3uEntryType(curln))
		{
			case _M3U_TITLE:
				flag |= TITLE_FOUND;
				if(title)
				{
					len = nextln-curln-5;
					memcpy(title, curln+4, len);
					title[len] = 0;
				}
				break;
					
			case _M3U_ARTIST:
				flag |= ARTIST_FOUND;
				if(artist)
				{
					len = nextln-curln-5;
					memcpy(artist, curln+4, len);
					artist[len] = 0;
				}
				break;
					
			case _M3U_ALBUM:
				flag |= ALBUM_FOUND;
				if(album)
				{
					len = nextln-curln-5;
					memcpy(album, curln+4, len);
					album[len] = 0;
				}
				break;
					
			case _M3U_GENRE:
				flag |= GENRE_FOUND;
				if(genre)
				{
					len = nextln-curln-5;
					memcpy(genre, curln+4, len);
					genre[len] = 0;
				}
				break;
					
			case _M3U_PATH:	// Mandatory entry.
			
				if( (!(flag&TITLE_FOUND))&&title )
				{
					// NOT HANDLED YET.
					title[0] = 0;
				}
				if( (!(flag&ARTIST_FOUND))&&artist )
				{
					GEN_readXstr((ULONG)text_unknownArtist, (USHORT*)artist, 16);
				}
				if( (!(flag&ALBUM_FOUND))&&album )
				{
					album[0] = 0;
				}
				if( (!(flag&GENRE_FOUND))&&genre )
				{
					genre[0] = 0;
				}
				if( (!(flag&DURATION_FOUND))&&pDuration )
				{
					*pDuration = 0;
				}
				if( (!(flag&SIZE_FOUND))&&pSize )
				{
					*pSize = 0;
				}

				if(fname)
				{
					memcpy(fname, curln+1, nextln-curln-2);
					GEN_strUnpack((unsigned int *)fname, nextln-curln-2);
					fname[2*(nextln-curln-2)] = 0;
				}
				return TRUE;
					
			case _M3U_DURATION:
				flag |= DURATION_FOUND;
				if(pDuration)
				{
					unsigned short * p = curln+5;
					unsigned char    c;
					*pDuration = 0;
					while(1)
					{
						c = *p>>8;
						if(c < '0') break;
						*pDuration *= 10;
						*pDuration |= c - '0';
						c = *p&0x0ff;
						if(c < '0') break;
						*pDuration *= 10;
						*pDuration |= c - '0';
						p++;
					}						
				}
				break;
					
			case _M3U_SIZE:
				flag |= SIZE_FOUND;
				if(pSize)
				{
					unsigned short * p = curln+3;
					unsigned char    c;
					*pSize = 0;
					while(1)
					{
						c = *p>>8;
						if( (c < '0')||(c == 'K') ) break;
						*pSize *= 10;
						*pSize |= c - '0';
						c = *p&0x0ff;
						if( (c < '0')||(c == 'K') ) break;
						*pSize *= 10;
						*pSize |= c - '0';
						p++;
					}
				}
				break;
		}
		curln = nextln;
	}		
}

#pragma CODE_SECTION(UI_m3uPut, ".sram3_resident")
///
/// Function puts specified entry to M3U playlist.
///
/// @param m3uHdl
/// 			M3U handle.
/// @param fname
///				File path name.
/// @param artist
///				Artist name.
/// @param title
///				Title name.
/// @param album
///				Album name
///	@param genre
///				Genre name
/// @param duration
///				Duration in seconds of current audio record.				
/// @param size
///				Size in kilo-bytes of current audio track file.
/// @return
///			TRUE if track successfully entered, otherwise FALSE.
///
BOOL UI_m3uPut(		int				m3uHdl,
					char *			fname,
					char *			artist,
					char *			title,
					char *			album,
					char *			genre,
					ULONG			duration,
					ULONG			size )
{
	st_M3U * 		pM3u;
	File *			fp;
	unsigned short 	tag[8],
					tagLen,
					t,
					space  = 0x202E,
					kb     = ('K'<<8)|'B',
					lnfeed = 0x0d0a,
					len    = 0,
					buf[MAX_M3U_ENTRY_LEN];
					
	if( (m3uHdl < 0)||(m3uHdl >= MAX_CONCURRENT_M3U) ) return FALSE;
	if( 0 == M3U_reg[m3uHdl] ) return FALSE;

 	pM3u = &M3U_obj[m3uHdl];	
 	fp = &pM3u->m3u;
 	
 		
 	buf[0] = NM3U_NEW_ENTRY_HI;
 	buf[1] = NM3U_NEW_ENTRY_HI;	
 	//buf[2] = 0;	// entry length
 	//buf[3] = 0;  	// path length
 	{
 		t = 4;
 		while(t < NM3U_HEADER_FOOTER_LEN-1) buf[t++] = 0x20;
 	}
 	buf[NM3U_HEADER_FOOTER_LEN-1] = 0x0d0a;
 	len += NM3U_HEADER_FOOTER_LEN;
 	 	
 	if( (artist)&&(*artist) )
 	{
 		tagLen = GEN_readXstr((ULONG)text_tagARTIST, buf+len, 8);
 		len += tagLen-1;
 		t = strlen(artist);
 		memcpy(buf+len, artist, t);
 		len += t;
 		buf[len]= lnfeed;
 		len++;
 	}
 	
 	if( (title)&&(*title) )
 	{
 		tagLen = GEN_readXstr((ULONG)text_tagTITLE, buf+len, 8);
 		len += tagLen-1;
 		t = strlen(title);
 		memcpy(buf+len, title, t);
 		len += t;
 		buf[len]= lnfeed;
 		len++;
 	}
 	
 	if( (album)&&(*album) )
 	{
 		tagLen = GEN_readXstr((ULONG)text_tagALBUM, buf+len, 8);
 		len += tagLen-1;
 		t = strlen(album);
 		memcpy(buf+len, album, t);
 		len += t;
 		buf[len]= lnfeed;
 		len++;
 	}
 	
 	if( (genre)&&(*genre) )
 	{
 		tagLen = GEN_readXstr((ULONG)text_tagGENRE, buf+len, 8);
 		len += tagLen-1;
 		t = strlen(genre);
 		memcpy(buf+len, genre, t);
 		len += t;
 		buf[len]= lnfeed;
 		len++;
 	}
 	

	tagLen = GEN_readXstr((ULONG)text_tagDURATION, buf+len, 8);
	len += tagLen-1;
	tagLen = GEN_int2ASCII(duration, (char *)tag, FALSE, 0);
 	tagLen = GEN_strPack((char *)tag, (char *)tag, tagLen+1);
	memcpy(buf+len, tag, tagLen-1);
	len += tagLen-1;
	buf[len]= lnfeed;
	len++;

	tagLen = GEN_readXstr((ULONG)text_tagSIZE, buf+len, 8);
	len += tagLen-1;
	tagLen = GEN_int2ASCII(size, (char *)tag, FALSE, 0);
 	tagLen = GEN_strPack((char *)tag, (char *)tag, tagLen+1);
	memcpy(buf+len, tag, tagLen-1);
	len += tagLen-1;
	buf[len]= kb;
	len++;
	buf[len]= lnfeed;
	len++;
 	
	buf[len]= space;
	len++;
 	{
 		char 	pfname[FAT_MAXLFN/2];
 		tagLen = GEN_strPack(pfname, fname+2, strlen(fname)-2);
		memcpy(buf+len, pfname, tagLen);
		len += tagLen;
		buf[3] = tagLen+2; // path+space+ln_feed.
 	}
	buf[len]= lnfeed;
	len++;
 	
 	// Append footer.
 	buf[len]   = NM3U_FOOTER_HI;
 	buf[len+1] = NM3U_FOOTER_HI;	
 	buf[len+2] = len+NM3U_HEADER_FOOTER_LEN; 	// Entry length
 	buf[len+3] = tagLen+2;						// path length.
 	{
 		t = len+4;
 		while(t < len+NM3U_HEADER_FOOTER_LEN-1) buf[t++] = 0x20;
 	}
 	buf[len+NM3U_HEADER_FOOTER_LEN-1] = 0x0d0a;
 	len += NM3U_HEADER_FOOTER_LEN;
 	
 	buf[2] = len;
 	M3U_assert(len <= MAX_M3U_ENTRY_LEN, M3U_BUF_OVERFLOW);
 	FAT_fseek(fp, 0, SEEK_TAIL);
 	FAT_fwrite(fp, buf, len);
 	FAT_fflush(fp);
 	pM3u->entryNum++;
 	
 	// Void current item.
 	pM3u->curItem = 0;
 	
 	// Update Neuros play queue index.
 	if( 0 == pM3u->mode)
 	{
 		
 	}
 	return TRUE;
}

#pragma CODE_SECTION(_m3uFindEntry, ".sram3_resident")
// Function finds the specified m3u entry from given file stream.
// if entryNum == -1, find the last entry.
// return the found entry.
static unsigned short _m3uFindEntry( 	st_M3U * 			pM3u, 
										unsigned short * 	m3uEnt, 
										unsigned short * 	pEntryLen, 
										unsigned short * 	pPathLen, 
										int 				entryNum )
{
	File *			fp  = &pM3u->m3u;
	unsigned long	ptr = NM3U_HEADER_LEN; // Skip #NEUROS_PLAYLIST header.
	unsigned short 	len,
   					entry = 0,
   					entryLen,
   					buf[MAX_M3U_ENTRY_BUF_LEN];
   					
	if( (entryNum > pM3u->curItem)||(-1 == entryNum) )
	{
		if(0 != pM3u->curItem)
		{
			entry = pM3u->curItem-1;
			ptr   = fp->ptr;
		}	
	
		while(1)
		{
			int				entryType;
			unsigned short 	dataConsumed = 0,
							entryStartOffset = 0,
							*curln;
							
			FAT_fseek(fp, ptr, SEEK_HEAD);
				
			len = FAT_fread(fp, buf, MAX_M3U_ENTRY_BUF_LEN);
			curln = buf;
			
			while(dataConsumed+4 < len) // at least has an entry header in buffer.
			{
				entryType = _m3uEntryType(curln);
				
				if(_M3U_NEWENTRY == entryType)
				{
					entryLen = curln[2];
					
					if(entryLen > MAX_M3U_ENTRY_LEN)
					{
						entryType = _M3U_COMMENT;
					}
					else
					{
						if(entryLen+dataConsumed > len) break;
						
						entry++;
						if( -1 != entryNum )
						{
							if(entryNum == entry) 
							{
								if(m3uEnt) memcpy(m3uEnt, curln, entryLen);
								if(pEntryLen) *pEntryLen = entryLen;
								if(pPathLen)  *pPathLen  = curln[3];
								
								// Reset fp to the start of path.
								//FAT_fseek(fp, ptr+dataConsumed-(nextln - curln), SEEK_HEAD);
								// Reset fp to the start of entry.
								FAT_fseek(fp, ptr+entryStartOffset, SEEK_HEAD);

								pM3u->curItem = entry;
								return entry;
							}
						}
					
						entryStartOffset += entryLen;
						dataConsumed     += entryLen;
						curln            += entryLen;
					}
				}
				else if(_M3U_DELETEDENTRY == entryType)
				{
					entryLen = curln[2];
					if(entryLen > MAX_M3U_ENTRY_LEN)
					{
						entryType = _M3U_COMMENT;
					}
					else
					{
						entryStartOffset += entryLen;
						dataConsumed     += entryLen;
						curln            += entryLen;
					}
				}
				
				if( (_M3U_NEWENTRY != entryType)&&(_M3U_DELETEDENTRY != entryType) )
				{
					unsigned short * nextln;
					nextln = _m3uNextLine(curln, len-dataConsumed);
					if(nextln == curln)
					{
						if(0 == dataConsumed) dataConsumed = len;
					 	break;
					}
					
					entryLen = nextln-curln;
					curln = nextln;
	
					entryStartOffset += entryLen;
					dataConsumed     += entryLen;
				}
			}
			
			ptr += dataConsumed;
				
			if(len < MAX_M3U_ENTRY_BUF_LEN) return entry;
		}		
	}
	else if(entryNum < pM3u->curItem)
	{
		entryLen = 0;
		
		entry = pM3u->curItem;
		
		while(1)
		{
			entry--;
			
			while(1)
			{
				// Points to the footer of previous entry.	
				FAT_fseek(fp, -(long)entryLen-NM3U_HEADER_FOOTER_LEN, SEEK_MID);
				FAT_fread(fp, buf, NM3U_HEADER_FOOTER_LEN);
				
				entryLen = buf[2];
				if(_M3U_NEWENTRY == _m3uEntryType(buf)) break;
			}
			
			if(entryNum == entry)
			{
				FAT_fseek(fp, -(long)entryLen, SEEK_MID);
				pM3u->curItem = entry;
				break;
			}
		}				
	}
	else
	{
		entry    = pM3u->curItem;
		entryLen = MAX_M3U_ENTRY_LEN;
	}
	

	len = FAT_fread(fp, buf, entryLen);
	entryLen = buf[2];
	
	if(m3uEnt) memcpy(m3uEnt, buf, entryLen);
	if(pEntryLen) *pEntryLen = entryLen;
	if(pPathLen)  *pPathLen  = buf[3];
								
	// Reset fp to the start of path.
	//FAT_fseek(fp, ptr+dataConsumed-(nextln - curln), SEEK_HEAD);
	// Reset fp to the start of entry.
	FAT_fseek(fp, -(long)len, SEEK_MID);
	
	return entry;
}

#pragma CODE_SECTION(_m3uEntryType, ".sram3_resident")
// Function returns the entry type of current line.
static int _m3uEntryType(unsigned short * buf)
{
	unsigned short 	num = 0;

	while(++num < MAX_M3U_ENTRY_LEN)
	{
		// KNOWN ISSUE:
		// buf has to be word aligned.
		unsigned char c = *buf >> 8;
		if( c > ' ' )
		{
			if(c != '#') return _M3U_PATH;
			else
			{
				unsigned long sig = (unsigned long)(*buf) << 16;
				buf++;
				sig |= (unsigned long)*buf;
				switch(sig)
				{
					case NM3U_TITLE:  		return _M3U_TITLE;
					case NM3U_ARTIST:  		return _M3U_ARTIST;
					case NM3U_ALBUM:  		return _M3U_ALBUM;
					case NM3U_GENRE:  		return _M3U_GENRE;
					case NM3U_SIZE: 		return _M3U_SIZE;
					case NM3U_DURATION: 	return _M3U_DURATION;
					case NM3U_NEW_ENTRY:	return _M3U_NEWENTRY;
					case NM3U_DELETED_ENTRY:return _M3U_DELETEDENTRY;
					default: 				return _M3U_COMMENT;
				}
			}
		}
		buf++;
	}
	
	SYS_die(M3U_LINE_OVERFLOW);
}


#pragma CODE_SECTION(_m3uNextLine, ".sram3_resident")
// Function advances buffer to next line start.
static unsigned short * _m3uNextLine(unsigned short * buf, unsigned short len)
{
	unsigned short 	num = 0,
					*p;
	
	p = buf;
	while(num++ < len)
	{
		// KNOWN ISSUE:
		// buf has to be word aligned.
		if( *p++ == 0x0D0A ) return p;
	}
	
	return buf;
}

#endif // M3U_SUPPORT
/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
