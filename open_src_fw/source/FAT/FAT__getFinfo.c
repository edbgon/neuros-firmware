/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides function to fetch detailed file info out of directory
///	entry.
///
/// <B>REVISION</B>
/// @li 10/13/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "fat.h"
#include "fat_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
static void _concatSnameExt(char *,const char *,const char *);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(FAT__getFinfo, ".fat_code")
///
/// Function fetches detailed file info out of directory entry. On return, 
///	pEnt->ent will be set to ENT_FILE, ENT_DIR or ENT_INVALID.
///
/// @param pInfo
///			File info buffer.
/// @param pCtl
///			File search control buffer.
/// @param pEnt
///			Directory entry buffer.
///
void FAT__getFinfo(st_FATFILEINFO * pInfo, st_FATDIRSEARCH * pCtl, st_FATDIRENT * pEnt)
{
	unsigned short	usNum;
	unsigned short	usLen;
	unsigned short	usAvlbl;
	unsigned short	ii, jj;
	unsigned short* pS, *pD;
	st_FATDIRSEARCH ctl;

	// Set up LFN part of info if LFN available. 
	pInfo->numLFN = 0;
	pInfo->fstLFNclus = pCtl->curClus;
	pInfo->fstLFNsecOffset = pCtl->secOffset;
	pInfo->fstLFNphySec = pCtl->phySec;
	pInfo->fstLFNwordOffset = pCtl->wordOffset;			
	
	if(pEnt->ent == ENT_LFN)
	{			
		pInfo->numLFN = pEnt->numLFN;
		usNum = 		pEnt->numLFN;

		usLen = 		13 * usNum;
		
		usAvlbl = 		13;
		ii = 			pEnt->lname[12];
		if( (ii != 0)&&( ii != 0xFFFF) )
		{
			// LFN just fits the entry, manually append NULL.
			pInfo->lname[usLen] = 0; 			
		}
		else
		{
			ii = 0;
			pS = &pEnt->lname[12];
			
			while( *pS-- == 0x0ffff)
			{
				usLen--;
				usAvlbl--;
			}
		}

		pS = &pEnt->lname[0];
		pD = &pInfo->lname[usLen-usAvlbl];
		for(jj = 0; jj< usAvlbl; jj++) *pD++ = *pS++;
		usLen -= usAvlbl;

		// Get the rest of the LFN entries. Check sum needs to checked here???
		for(ii = 0; ii < usNum -1 ; ii++)
		{
			usLen -= 13;
			ctl = *pCtl;
			FAT__getNxtDirEnt(pCtl, pEnt);
			if(pEnt->ent != ENT_LFN) 
			{
				pEnt->ent = ENT_INVALID;
				*pCtl = ctl;
				return;
			}
			pS = &pEnt->lname[0];
			pD = &pInfo->lname[usLen];
			for(jj = 0; jj< 13; jj++) *pD++ = *pS++;			
		}
		
		// Get the short name entry. 
		ctl = *pCtl;
		FAT__getNxtDirEnt(pCtl, pEnt);
		if( (pEnt->ent != ENT_FILE)&&(pEnt->ent != ENT_DIR) ) 
		{
			pEnt->ent = ENT_INVALID;
			*pCtl = ctl;
			return;
		}
	}
	
	// Precess the sname entry. 
	pInfo->phySec = pCtl->phySec;
	pInfo->wordOffset = pCtl->wordOffset;

	strcpy(pInfo->sname, pEnt->sname);
	strcpy(pInfo->ext, pEnt->ext);

	if(pInfo->numLFN == 0)
	{
		_concatSnameExt((char *)pInfo->lname, pInfo->sname, pInfo->ext);
	}

	pInfo->attr = pEnt->attr;
	pInfo->size = pEnt->size;
	pInfo->startClus = pEnt->startClus;
}

#pragma CODE_SECTION(_concatSnameExt, ".fat_code")
// Function concatenates the short name and extension, throwing the tailing 
// spaces if there is any.
static void _concatSnameExt(char * pSname_ext, const char * pSname, const char * pExt )
{	
	unsigned short	ii = 0;
	char *			pC;
	while(*pSname != ' ')
	{
		if(*pSname == 0) break;
		*pSname_ext++ = *pSname++;
	}

	pC = pSname_ext++;

	while(*pExt != ' ')
	{	
		if(*pExt == 0) break;
		ii++;	
		*pSname_ext++ =	*pExt++;
	}
	
	if( ii )
	{
		*pC = '.';
		*pSname_ext = 0;
	}
	else *pC = 0;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
