/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to fetch the FAT directory entry.
///
/// <B>REVISION</B>
/// @li 10/15/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "fat.h"
#include "fat_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
static BOOL _fetchDir(const unsigned short *, st_FATDIRENT *);
static BOOL _fetchVolume(const unsigned short *, st_FATDIRENT *);
static BOOL _fetchLFN(const unsigned short *, st_FATDIRENT *);
static BOOL _isValidSname(char Ch);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(FAT__getFrstDirEnt, ".fat_code")
///
/// Function fetches the first directory entry under current working directory.
/// @param pCtl
///			Directory search control buffer.
/// @param pEnt
///			Directory entry buffer.
/// @param pDir
///			Current working directory.
///
void FAT__getFrstDirEnt( st_FATDIRSEARCH * 	pCtl, 
						 st_FATDIRENT * 	pEnt, 
						 st_CURWORKDIR * 	pDir )
{	
	unsigned long		sec;
	st_FATDISK *		pDisk = pDir->pDisk;
	unsigned short		buf[16]; // Dir entry buffer, 32 bytes.

	if ( TRUE == pDir->bIsRoot ) 
	{
		if ( pDisk->fileSysType != FAT_32 ) 
		{
			sec = pDisk->rootDirSec + pDisk->brPhySec;
			pCtl->curClus = 0;
		}
		else
		{
			sec = FAT__calcPhySecOfClus( pDisk->rootDirCluster, pDisk );
			pCtl->curClus = pDisk->rootDirCluster;
		}
	}
	else
	{
		sec = FAT__calcPhySecOfClus(pDir->startClus, pDisk);
		pCtl->curClus = pDir->startClus;
	}

	pCtl->pDisk = pDisk;
	pCtl->curEnt = 1;
	
	pCtl->phySec = sec;
	pCtl->secOffset = 0;
	pCtl->wordOffset = 0;

	FAT__readWord(sec, 0, buf, 16, TRUE, pDisk);

	FAT__intprtDirEnt(buf, pEnt, pDisk);
}

#pragma CODE_SECTION(FAT__getNxtDirEnt, ".fat_code")
///
/// Function fetches the next directory entry under current working directory.
/// @param pCtl
///			Directory search control buffer.
/// @param pEnt
///			Directory entry buffer.
/// @return
///			TRUE if entry found, otherwise FALSE.
///
BOOL FAT__getNxtDirEnt( st_FATDIRSEARCH * pCtl, st_FATDIRENT * pEnt)
{	
	unsigned long	clus;
	st_FATDISK *	pDisk = pCtl->pDisk;
	unsigned short	buf[16];

	pCtl->wordOffset += 16;
	pCtl->curEnt++;

	if(pCtl->wordOffset >= 256)
	{
		// Cross sector. 
		pCtl->wordOffset = 0;
		pCtl->secOffset += 1;
		pCtl->phySec += 1;

		if(pCtl->secOffset >= pDisk->secPerClus)
		{
			pCtl->secOffset = 0;
			
			if(pCtl->curClus != 0)
			{
				// Cross cluster boundary.				
				clus = FAT__clusEntry(pCtl->curClus, pDisk);
	
				if( clus >= pDisk->EOC)	return FALSE;
						
				pCtl->curClus = clus;
				pCtl->phySec = FAT__calcPhySecOfClus(clus, pDisk);
			}
			else
			{
				// FAT12/16 support, rootclus = 0.
				if(pCtl->curEnt > pCtl->pDisk->rootEntCnt) return FALSE;
			}
		}	
	}
	
	FAT__readWord(	pCtl->phySec, pCtl->wordOffset,	buf, 16, TRUE, pDisk);
	
	FAT__intprtDirEnt(buf, pEnt, pDisk);
	
	return TRUE;
}


#pragma CODE_SECTION(FAT__intprtDirEnt, ".fat_code")
///
/// Function interpretes the directory entry. 
/// NOTE: Robust code needs to be added here to automatically delete the invalid diretory entry.
///
/// @param pBuf
///			Directory entry data buffer.
/// @param pEnt
///			Directory entry.
///
void FAT__intprtDirEnt(const unsigned short * pBuf,  st_FATDIRENT * pEnt, st_FATDISK * pDisk )
{	
	unsigned short attr;

	switch( (*pBuf)  & 0xFF)
	{
		case 0x00:		// free entry.  
			pEnt->ent = ENT_FREE;
			return;

		case 0xE5:		// deleted entry.  
			pEnt->ent = ENT_DEL;
			return;
#if 0
		case 0x05:		// 0xE5 character.
			break;

		default:		// not a free/deleted entry
			break;
#endif
	}

	// found a none free entry, not deleted either, further process needed. 
	attr = pBuf[5] >> 8;// little endian.
	pEnt->attr = attr;
	
	pEnt->numLFN = 0;

	if( (attr & FAT_LFN_MASK) == FAT_ATTR_LFN) 
	{
		pEnt->ent = (TRUE == _fetchLFN(pBuf, pEnt))? ENT_LFN:ENT_INVALID;
	}
	else if( (attr & ( FAT_ATTR_DIR|FAT_ATTR_VOLUME)) == 0 )
	{
		pEnt->ent = ( (TRUE == _fetchDir(pBuf, pEnt))&&(pEnt->startClus <= pDisk->maxClus))? ENT_FILE:ENT_INVALID;
	}
	else if( (attr & ( FAT_ATTR_DIR|FAT_ATTR_VOLUME)) == FAT_ATTR_DIR )
	{
		pEnt->ent = ( (TRUE == _fetchDir(pBuf, pEnt))&&(pEnt->startClus <= pDisk->maxClus))? ENT_DIR:ENT_INVALID;
	}
	else if( (attr & ( FAT_ATTR_DIR|FAT_ATTR_VOLUME)) == FAT_ATTR_VOLUME )
	{
		pEnt->ent = (TRUE == _fetchVolume(pBuf, pEnt))? ENT_VOL:ENT_INVALID;	
	}
	else pEnt->ent = ENT_INVALID;
}

/*----------------------------------------------------------------------------*/
#pragma CODE_SECTION(_fetchDir, ".fat_code")
static BOOL _fetchDir(const unsigned short * pBuf, st_FATDIRENT * pEnt)
{
	unsigned short  word;
	unsigned short  ii;
	char *			pC;
	unsigned short* pD;
	
	pD = (unsigned short *)pBuf;
	pC = pEnt->sname;
	for(ii=0; ii<4; ii++)
	{
		word = *pD++;
		*pC++ = word&0x0ff;
		*pC++ = word>>8;
	}
	*pC = 0;
	if( pEnt->sname[0] == 0x05 ) pEnt->sname[0] = (char)0x0E5;


	word = pBuf[4];
	pEnt->ext[0] = word & 0xFF;
	pEnt->ext[1] = word >> 8;

	word = pBuf[5];
	pEnt->ext[2] = word & 0xFF;
	pEnt->ext[3] = 0;

	pEnt->startClus = (ULONG)pBuf[13];
	// Do NOT forget the high word!!!
	pEnt->startClus |= ((ULONG)pBuf[10] << 16);

	pEnt->size = ((unsigned long)pBuf[14] & 0x0000FFFF) | (((unsigned long)pBuf[15]<<16)&0xFFFF0000);

#if 1
	// Validate the shortname.
	pC = (char *)pEnt->sname;
	for(ii = 0; ii < 8; ii++ )
	{
		if(_isValidSname(*pC++) == FALSE ) return FALSE;
	} 
	
	pC = (char *)pEnt->ext;
	for(ii = 0; ii < 3; ii++ )
	{
		if(_isValidSname(*pC++) == FALSE ) return FALSE;
	} 
#endif

	return TRUE;
}

/*----------------------------------------------------------------------------*/
#pragma CODE_SECTION(_fetchLFN, ".fat_code")
static BOOL _fetchLFN(const unsigned short * pBuf, st_FATDIRENT * pEnt)
{		
	unsigned short 			cur, next;
	unsigned short 			ii;
	const unsigned short * 	pS;
	unsigned short *		pT;

	cur = pBuf[0];

	if( cur & 0x40)
	{
		pEnt->numLFN = cur & 0x3F;
		if ( pEnt->numLFN == 0 ) return FALSE;
	}
	
	pS = pBuf+1;
	pT = &pEnt->lname[0];
	for(ii=0; ii<5; ii++)
	{		
		next = *pS++;
		*pT++ = ((cur>>8) & 0x00FF) | (next <<8) ;
		cur = next;
	}

	pS = pBuf+7;
	pT = &pEnt->lname[5];
	for(ii=7; ii<13; ii++) *pT++ = *pS++;		

	pS = pBuf+14;
	pT = &pEnt->lname[11];

	for(ii=14; ii<16; ii++) *pT++ = *pS++;		
	
	return TRUE;
}

/*----------------------------------------------------------------------------*/
#pragma CODE_SECTION(_fetchVolume, ".fat_code")
static BOOL _fetchVolume(const unsigned short * pBuf, st_FATDIRENT * pEnt)
{
	return TRUE;
}

/*----------------------------------------------------------------------------*/
#pragma CODE_SECTION(_isValidSname, ".fat_code")
static BOOL _isValidSname(char Ch)
{
	if( (Ch == ' ') || (Ch == '.') ) return TRUE;
	return FAT__isSnameChar(Ch);
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
