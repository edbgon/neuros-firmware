/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2004 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides support to allow Neuros to create audio DB on the fly.
///
/// <B>REVISION</B>
/// @li 05/24/2004 M.GAO	<br>
///     Initial creation.
///
/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_main.h"
#include "../system/sys_hardware.h"
#include "../system/sys_assert.h"
#include "../menu/tmplt.h"
#include "../ndb/ndb.h"
#include "profiler.h"
#ifdef SP_SUPPORT

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
#define _MAX_DIR_DEPTH 	8
#define _MAX_BUF_MRIENT 0x1000
#define _IBUF_LEN		(_MAX_BUF_MRIENT*sizeof(st_MRIENTRY)+2)
#define _MAX_BUF_PSIENT ((_IBUF_LEN-2)/sizeof(st_PSIENTRY))

static int _mediaType(const char *);

#define _MP3 1
#define _WMA 2
#define _OGG 3
#define _WAV 4

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
extern st_FATFIND 		FATfindObj[];
extern st_FATDIRENT 	FATentryObj[];
extern st_FATDIRSEARCH 	FATcontrolObj[];

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(PROFILER_main, ".profiler_code")
///
/// Function scans current disk and recreates audio database.
/// 
///
void PROFILER_main( void )
{	
	long			handle;
	int				dirDepth, trackCounter, err;
	File 			* ndbfp,
					* mrifp,
					* ssifp,
					* genre_psifp;
					
	st_FATDIRSEARCH ctlStack[_MAX_DIR_DEPTH];
	st_FATDIRENT 	entStack[_MAX_DIR_DEPTH];
	st_FATFILEINFO 	info;
	unsigned short  ibuf[_IBUF_LEN];
	
int ttt = 1;		
	ibuf[0] = 0;
	NDB_init();
	
	// Create NDB and MRI file.
	//	FAT_cd(strDISKD);
	SYS_isHDDpresent()? FAT_cd(strDISKC):FAT_cd(strDISKD);

	err = 0;
	if( FAT_cd(strDBDIR) == FALSE )
	{		
		if(FAT_mkdir(strDBDIR) == TRUE)
		{
			err = (FAT_cd(strDBDIR) == TRUE)? 0: 1;
		}
	}	

	if(!err)
	{
		err = 0;
		if( FAT_cd(strAUDIODIR) == FALSE )
		{
			if(FAT_mkdir(strAUDIODIR) == TRUE)
			{
				err = (FAT_cd(strAUDIODIR) == TRUE)? 0: 1;
			}
		}
	}
		
	if(!err)
	{
		unsigned short fname[16];
		GEN_readXstr((ULONG)text_audioNdbFname, (USHORT *)fname, 16);
		ndbfp = FAT_fopen((const char *)fname, wb);
				
		GEN_readXstr((ULONG)text_audioMriFname, (USHORT *)fname, 16);
		mrifp = FAT_fopen((const char *)fname, wb);
		
		GEN_readXstr((ULONG)text_audioSsiFname, (USHORT *)fname, 16);
		ssifp = FAT_fopen((const char *)fname, wb);
				
		GEN_readXstr((ULONG)text_genrePsiFname, (USHORT *)fname, 16);
		genre_psifp = FAT_fopen((const char *)fname, wb);
		
/*		GEN_readXstr((ULONG)text_albumPsiFname, (USHORT *)fname, 16);
		album_psifp = FAT_fopen((const char *)fname, wb);

		GEN_readXstr((ULONG)text_artistCsiFname, (USHORT *)fname, 16);
		csifp = FAT_fopen((const char *)fname, wb);

		GEN_readXstr((ULONG)text_artistPsiFname, (USHORT *)fname, 16);
		artist_psifp = FAT_fopen((const char *)fname, wb);
*/
		if( (NULL == ndbfp)||(NULL == mrifp) ) err = 1;
	}
	
	// create header.
	if(!err)
	{
		{
			st_NDBHEADER ndbHeader;
			
			ndbHeader.lengOfHeader = sizeof(st_NDBHEADER);
			ndbHeader.attr = 0;
			ndbHeader.status = 0;
			GEN_zeroOut((UINT16*)ndbHeader.reserve, 3);
			ndbHeader.signature = NDB_SIGNATURE;
			FAT_fwrite(ndbfp, (unsigned short *)&ndbHeader, ndbHeader.lengOfHeader);
			FAT_fclose(ndbfp);
		}
			
		{	
			st_MRIHEADER mriHeader;

			mriHeader.lengOfHeader = sizeof(st_MRIHEADER);
			mriHeader.numOfEntry = 0;
			GEN_zeroOut((UINT16*)mriHeader.reserve, 2);
			FAT_fwrite(mrifp, (unsigned short *)&mriHeader, mriHeader.lengOfHeader);
			FAT_fclose(mrifp);	
		}
		
		{
			st_SSIHEADER ssiHeader;
			
			ssiHeader.lengthOfHeader = sizeof(st_SSIHEADER);
			ssiHeader.pFirstEmptyBlock = 0;
			ssiHeader.reserve1 = 0;
			GEN_zeroOut((UINT16*)ssiHeader.reserve2, 4);
			FAT_fwrite(ssifp, (unsigned short *)&ssiHeader, ssiHeader.lengthOfHeader);
			FAT_fclose(ssifp);	
		}
		
		{
			st_PSIHEADER psiHeader;
			
			psiHeader.lengthOfHeader = sizeof(st_PSIHEADER);
			psiHeader.numOfEntry = 0;
			GEN_zeroOut((UINT16*)psiHeader.reserve, 2);
			FAT_fwrite(genre_psifp, (unsigned short *)&psiHeader, psiHeader.lengthOfHeader);
			FAT_fclose(genre_psifp);	
		}
		
		
		// Re-open files in r_b mode.
		{
			unsigned short fname[16];

			GEN_readXstr((ULONG)text_audioNdbFname, (USHORT *)fname, 16);
			ndbfp = FAT_fopen((const char *)fname, r_b);

			GEN_readXstr((ULONG)text_audioMriFname, (USHORT *)fname, 16);
			mrifp = FAT_fopen((const char *)fname, r_b);

			GEN_readXstr((ULONG)text_audioSsiFname, (USHORT *)fname, 16);
			ssifp = FAT_fopen((const char *)fname, r_b);

			GEN_readXstr((ULONG)text_genrePsiFname, (USHORT *)fname, 16);
			genre_psifp = FAT_fopen((const char *)fname, r_b);
		}
	}
	
	SYS_assert(err == 0, SYS_PROFILER_MAIN2);
	
	// Start to scan disk.
	trackCounter = 0;
	SYS_isHDDpresent()? FAT_cd(strDISKC):FAT_cd(strDISKD);
	handle = FAT_findFirst(NULL, &info);
	dirDepth = 0;
	while(-1 != handle) 
	{
		int mediaType;

		do
		{
			if( (info.attr & ( FAT_ATTR_DIR|FAT_ATTR_VOLUME)) == FAT_ATTR_DIR )
			{
				// Push current search controls on to stack.
				if(dirDepth < _MAX_DIR_DEPTH)
				{
					// Assuming FAT module will reuse the same handle over and over.
					ctlStack[dirDepth] = *FATfindObj[handle]._pCtl;
					entStack[dirDepth] = *FATfindObj[handle]._pEnt;
					dirDepth++;
					FAT_findClose(handle);
						
					FAT_cd((const char *)info.lname);
					// Skip '.' and '..' entry.
					handle = FAT_findFirst(NULL, &info);
					FAT_findNext(handle, &info);
				}					
			}
			else
			{				
				mediaType = _mediaType(info.ext);	
				if(mediaType) 
				{
					st_FATDISK *	pDisk;
					USHORT			usNum;
					ULONG			clus;
					File 			file;
					st_NDBENTRY		entry;
					
					// rb mode open src.
					file.hdlID = FAT__getHdlID();
					if(file.hdlID == 0) SYS_die(SYS_PROFILER_MAIN);
					
					pDisk 			= FAT__getCurWorkDir()->pDisk;
					file.mode 		= rb;
					file.pDisk 		= pDisk;
					file.flushedSize= 0;
					file.ptr 		= 0;
					file.flag 		= 0;
					clus            = info.startClus;				
					usNum           = FAT__findNxtOcupdClus(clus, pDisk);
					
					file.size         = (info.size + 1)/2;
					file.startClus    = clus;
					file.curClus      = clus;
					file.preBroknClus = clus;
					file.nxtBroknClus = clus+usNum;
									
					file.curPhySec = FAT__calcPhySecOfClus(clus, pDisk);
					file.curSecOffsetInClus = 0;
					file.curWordOffsetInSec = 0;
					
					// Fetch tag.
					if(TRUE == TAG_get(&file, &info, &entry, mediaType))
					{
						unsigned long       ndbOffset;
						st_NDBENTRYHEADER * h;
						
						trackCounter++;
						
						FAT_fseek(ndbfp, 0, SEEK_TAIL);
						ndbOffset = ndbfp->ptr;
						h = &entry.header;
						FAT_fwrite(ndbfp, (unsigned short *)&entry, sizeof(st_NDBENTRYHEADER));
						FAT_fwrite(ndbfp, (unsigned short *)entry.title, h->artistOffset);
						FAT_fwrite(ndbfp, (unsigned short *)entry.artist, h->albumOffset-h->artistOffset);
						FAT_fwrite(ndbfp, (unsigned short *)entry.album, h->genreOffset-h->albumOffset);
						FAT_fwrite(ndbfp, (unsigned short *)entry.genre, h->pathOffset-h->genreOffset);
						FAT_fwrite(ndbfp, (unsigned short *)entry.path, h->lengOfEntry-h->pathOffset-sizeof(st_NDBENTRYHEADER));
if(ttt)						
						//NDB_insertMri(ndbOffset, ndbfp, mrifp, NULL, &entry);
						NDB_insertMriBuf(ndbOffset, ndbfp, ibuf, &entry);
						if(ibuf[0] == _MAX_BUF_MRIENT)
						{ 
							NDB_putMriBuf(ndbfp, mrifp, ibuf);
							ibuf[0] = 0;
						}
					}
										
					// Release file object.
					FAT__releaseHdlID(&file);
				}
			}
		} while(TRUE == FAT_findNext(handle, &info));
		
		FAT_findClose(handle);	
		
		if(dirDepth <= 0) break;
		else
		{
			while(1)
			{
				dirDepth--;
				FATfindObj[handle]._pCtl = &ctlStack[dirDepth];
				FATfindObj[handle]._pEnt = &entStack[dirDepth];
				FAT_cd(strDOTDOT);
		
				if(TRUE == FAT_findNext(handle, &info)) break; 
				else if(dirDepth <= 0)
				{
					handle = -1;
					break;
				}
			}
		}
	}
	
	if(ibuf[0]) NDB_putMriBuf(ndbfp, mrifp, ibuf);
	
	// Now to create all other indexes.
	
	// Create Genre index.
	{
		unsigned short ii = 0;
		st_MRIHEADER   mriHeader;
		st_MRIENTRY    mriEntry;
		
		FAT_fseek(mrifp, 0, SEEK_HEAD);
		FAT_fread(mrifp, (unsigned short *)&mriHeader, sizeof(st_MRIHEADER));
		ii = mriHeader.numOfEntry;
		
		while(ii--)
		{
			FAT_fread(mrifp, (unsigned short *)&mriEntry, sizeof(st_MRIENTRY));
			NDB_insertPsiBuf(GENRE_PSI, ssifp, ndbfp, ibuf, &mriEntry);
			if(ibuf[0] == _MAX_BUF_PSIENT)
			{ 
				NDB_putPsiBuf(GENRE_PSI, ndbfp, genre_psifp, ibuf);
				ibuf[0] = 0;
			}			

		}
		if(ibuf[0]) NDB_putPsiBuf(GENRE_PSI, ndbfp, genre_psifp, ibuf);
	}
	
	// Create Album index.
	// Create Artist index.
	
	{
		File * fp;
		unsigned long t;
		st_MRIHEADER h;
		st_MRIENTRY  e;
		unsigned short title[128];
		unsigned short i;
		
		FAT_cd(strDISKC);
		fp = FAT_fopen("test.txt", wb);
		FAT_fseek(mrifp, 0, SEEK_HEAD);
		FAT_fread(mrifp, (unsigned short *)&h, sizeof(st_MRIHEADER));

		t = h.numOfEntry;
		while(t--)
		{
			FAT_fread(mrifp, (unsigned short *)&e, sizeof(st_MRIENTRY));
			
			i = NDB_getTitle(e.ndbOffset, ndbfp, title);
			FAT_fwrite(fp, title, i);
			i = 0x0d0a;
			FAT_fwrite(fp, &i, 1);
		}

		FAT_fclose(fp);
	}

	FAT_fclose(ndbfp);
	FAT_fclose(mrifp);
	FAT_fclose(ssifp);
	FAT_fclose(genre_psifp);
	
	DISKDB_unlock();	
}


#pragma CODE_SECTION(_mediaType, ".profiler_code")
// Function returns media type based on extension.
// CODE SIZE to trade for SPEED.
static int _mediaType(const char * ext)
{
	int t = 0;
	
	if( (*ext == 'm')||(*ext == 'M') )
	{
		ext++;
		if( (*ext == 'p')||(*ext == 'P') )
		{
			ext++;
			if(*ext == '3') t = _MP3;
		}
	}	
	else if( (*ext == 'w')||(*ext == 'W') )
	{
		ext++;
		if( (*ext == 'm')||(*ext == 'M') )
		{
			ext++;
			if( (*ext == 'a')||(*ext == 'A') ) t = _WMA;
		}
	}
	else if( (*ext == 'w')||(*ext == 'W') )
	{
		ext++;
		if( (*ext == 'a')||(*ext == 'A') )
		{
			ext++;
			if( (*ext == 'v')||(*ext == 'V') ) t = _WAV;
		}
	}
	else if( (*ext == 'o')||(*ext == 'O') )
	{
		ext++;
		if( (*ext == 'g')||(*ext == 'G') )
		{
			ext++;
			if( (*ext == 'g')||(*ext == 'G') ) t = _OGG;
		}
	}
	return t;
}

#endif
/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
