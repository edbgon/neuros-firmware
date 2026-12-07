/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to create file under current working directory.
///
/// <B>REVISION</B>
/// @li 10/16/2003 M.GAO	<br>
///     Initial creation.
/// @li 07/09/2004 M.GAO	<br>
///		"clus" has to be initialized.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "fat.h"
#include "fat_assert.h"
#ifdef SET_DATETIME
#include "../system/rtc_inc.h"
#endif

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
static BOOL _createDotEnt(unsigned long, char *, char *, unsigned short *, st_CURWORKDIR *);
static BOOL _createSname(char *, char *, const char *);
static void _check2tailSname(char *, const char *, st_CURWORKDIR *);
static void _tailSname(char *, unsigned short);
static BOOL _clearSec(unsigned long, unsigned short,unsigned short,st_FATDISK *);
static BOOL _createDirEnt(	st_FATDIRSEARCH *,unsigned short *,unsigned short,unsigned long);
static void _fillLFN(unsigned char, unsigned char, const char *, unsigned short *);
static void _genrtDirEnt(unsigned long clus,const char *,const char *,const char *,unsigned short,unsigned short *);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(FAT__createFile, ".fat_code")
///
/// Function creates directory/file under current working directory. 
/// pName should NOT contain any invalid file name characters, pName should NOT
/// contain any trailing/prefixing spaces either. 
///
/// @param pName
///			Dir/file name to be created.
/// @param attr
///			Dir/file attribute.
/// @param pPhySec
///			Short name dir/file entry physical sector pointer.
/// @param pWordOffset
///			Short name dir/file entry word offset.
/// @param pDir
///			Current workding directory.
/// @return
///			TRUE if dir/file successfully created, otherwise FALSE.
///
BOOL FAT__createFile(	const char * 	pName, 
						unsigned short 	attr, 
						unsigned long *	pPhySec,
						unsigned short* pWordOffset,
						st_CURWORKDIR * pDir )
{
	unsigned short		ii;
	char 				sname[9];
	char				ext[4];
	unsigned short *	pEnt;
	unsigned long		clus = 0L;
	unsigned long		nextAvlblClus;
	st_FATDISK *		pDisk = pDir->pDisk;
	BOOL				isDir;
	BOOL				bLFN;
	char *				pC;
	unsigned short		numEnt;
	ENT_TYPE			entry;
	st_FATDIRENT		ent;
	st_FATDIRSEARCH		ctl;
	st_FATDIRSEARCH		startCtl;
	BOOL				bStarted; // To work with dir ent search. 	
	BOOL				ret = TRUE;
	
	bLFN = _createSname(sname, ext, pName);
	_check2tailSname(sname, ext, pDir);
	
	// Calculate LFN numbers.
	pC = (char *)pName;
	while((*pC != 0)&&(*pC != '/')) pC++;
	
	// Num of LFN entries plus sname entry.
	// NULL is part of LFN!!!
	// But, when LFN is exactly a multiple of 13, no NULL or padded FFFF is needed.
	numEnt = 1;
	if(bLFN == TRUE)
	{
		ii = pC-pName;
		while(1)
		{
			numEnt++;
			if(ii <= 13) break;
			ii -= 13;
		}
	}
	
	isDir = (attr & FAT_ATTR_DIR)? TRUE:FALSE;

	if(isDir == TRUE)
	{
		// If creating dir, try to allocate a cluster first.
		// while creating a file, we hold to the caller to allocate this.
		if( FAT__findNxtAvlblClus(&clus, 1, pDisk) == 0)
		{
			// No cluster available, unable to create directory.
			return FALSE;
		}
			
		// update the starting search point 
		// make the startSrchClus point to the end of the reserved cluster
		//pDisk->startSrchClus = clus;
		//pDisk->newStartSrchClus = clus + 1;
	}
	
	if( ((pDisk->fileSysType != FAT_32) && (pDir->bIsRoot == FALSE)) ||
		(pDisk->fileSysType == FAT_32) ) 
	{
		// If (FAT12/16 & Not root) OR FAT32, attempt to pre-allocate a cluster,
		// in case cross cluster happens while updating dir entries. 

		// No error handling here since NO-CLUSTER does not mean 
		// error if cross-cluster does not happen. 
		FAT__findNxtAvlblClus(&nextAvlblClus, 1, pDisk);

		// Rare case, FAT rewind.
		//if(nextAvlblClus == clus) nextAvlblClus = 0;
		// should never happen.
		if(nextAvlblClus == clus) SYS_die(FAT__CREATEFILE);
			
		// update the starting search point, do not plus 1 since this cluster may
		// not be used.
		//else pDisk->startSrchClus = nextAvlblClus+1;
		if(nextAvlblClus) pDisk->newStartSrchClus = nextAvlblClus;
		
	}
	
	pEnt = (unsigned short *)malloc(16 * numEnt * sizeof(unsigned short));
	if(pEnt == NULL) SYS_die(FAT__CREATEFILE2);

	if(bLFN == TRUE)
		_genrtDirEnt(clus, sname, ext, pName, attr, pEnt);
	else
		_genrtDirEnt(clus, sname, ext, NULL, attr, pEnt);

	
	// Try to locate numEnt of dir entries, make sure we have enough 
	// DELETED entries if there is any. If reach the end of dir entry, we'll
	// leave and let __createDirEnt funtion to check if there are enough free
	// entries available.
	// Also be careful that FAT12/16 can only support limited number of entries.
	ent.sname 	= (char *)ent.lname;
	ent.ext 	= (char *)ent.lname+9;
	
	FAT__getFrstDirEnt(&ctl, &ent, pDir);	
	entry = ent.ent;

	ii = 0;
	bStarted = FALSE;
	while(entry != ENT_FREE)
	{
		if( entry == ENT_DEL )
		{
			if(bStarted == FALSE)
			{
				startCtl = ctl;
				bStarted = TRUE;
			}
			
			if(++ii == numEnt) 
			{
				ctl = startCtl;								
				break;
			}
		}
		else
		{
			bStarted = FALSE;
			ii = 0;
		}

		if(FAT__getNxtDirEnt(&ctl, &ent) == FALSE)
		{
			// Reached the end of dir entries.
			if( (nextAvlblClus == 0)||( (pDir->bIsRoot==TRUE)&&(pDisk->fileSysType != FAT_32) ) )
			{
				//certainly ERROR! no cluster left or root is full.
				ret = FALSE;	
				break;
			}
			else
			{
				// Update the FAT table here.
				FAT__updateFAT(ctl.curClus, nextAvlblClus, 1, pDisk);
				FAT__updateFAT(nextAvlblClus, pDisk->EOC, 1, pDisk);

				// Only update this varialb here if pre-allocated cluster is used.
				pDisk->newStartSrchClus = nextAvlblClus + 1;
				
				ctl.curClus = nextAvlblClus;
				ctl.curEnt++;

				ctl.phySec = FAT__calcPhySecOfClus(nextAvlblClus, pDisk);

				// Zero out the directory entries.
				_clearSec(ctl.phySec, 0, pDisk->secPerClus,	pDisk );
	
				ctl.secOffset = 0;
				ctl.wordOffset = 0;
				break;
			}
		}
		entry = ent.ent;
	}

	// Create dir/file entry. 
	if(ret == TRUE)
	{
		ret = _createDirEnt(&ctl, pEnt, numEnt, nextAvlblClus);
		
		// record to return short name entry position.
		if(pPhySec) 	*pPhySec 		= ctl.phySec;
		if(pWordOffset) *pWordOffset 	= ctl.wordOffset;
	}
	
	free(pEnt);

	if(ret == FALSE) return FALSE;

	// Create '.', '..' entry.
	if(isDir == TRUE)
	{
		if(_createDotEnt(clus, sname, ext, pEnt, pDir) == FALSE)	return FALSE;

		// Write FAT entry of dir cluster. 
		FAT__updateFAT(clus, pDisk->EOC, 1, pDisk);
	}	

	// Flush disk after creation to make sure all write happens.
	return ( FAT__flush(pDisk) );
}

/*----------------------------------------------------------------------------*/
#pragma CODE_SECTION(_createDotEnt, ".fat_code")
// Create '.' and '..' entry under current directory. 
static BOOL _createDotEnt(unsigned long clus, char * sname, char * ext, unsigned short * pEnt, st_CURWORKDIR * pDir)
{
	char *					pC;
	unsigned short			ii;
	unsigned long			sec;
	st_FATDISK *			pDisk = pDir->pDisk;
	
	pC = &sname[0];
	*pC++ = '.';
	for(ii=1; ii<8; ii++) *pC++ = ' ';
	*pC = 0;
	
	pC = &ext[0];
	for(ii=0; ii<3; ii++) *pC++ = ' ';
	*pC = 0;
	
	_genrtDirEnt(clus, sname, ext, NULL, FAT_ATTR_DIR, pEnt);

	sec = FAT__calcPhySecOfClus(clus, pDisk);
	
	// Clear the entire cluster. 
	if(_clearSec(sec, 0, pDisk->secPerClus, pDisk) == FALSE) return FALSE;
	
	if( FAT__writeWord(sec, 0, pEnt, 16, pDisk) == FALSE) return FALSE;
	
	sname[1] = '.';	
	_genrtDirEnt(pDir->startClus, sname, ext, NULL, FAT_ATTR_DIR, pEnt);

	if( FAT__writeWord(sec, 16, pEnt, 16, pDisk) == FALSE) return FALSE;

	return TRUE;
}

#pragma CODE_SECTION(_createSname, ".fat_code")
// Function will create the first attempt of the short name out LFN, it is 
// the caller's responsibility to make sure this does not conflict, otherwise
// it is still the call caller's responsiblity to create the '~#' thing.
// Function returns TRUE if an LFN is detected, currently always return TRUE.
static BOOL _createSname(char * pSname, char * pExt, const char * pName)
{
	char * 			pC;
	char * 			tmpPc;
	char * 			pEnd;
	unsigned short 	ii;
	
	// Look for NULL or '/' as terminator.
	tmpPc 	=
	pC 		= (char *)pName;
	while( (*pC != 0)&&(*pC != '/') )
	{
		if(*pC == '.') tmpPc = pC;
		pC++;
	}
	pEnd = pC;
	
	// no '.' found, set looking boundry to the last char
	if ( tmpPc == pName )tmpPc = pC;
	
	
	// Create sname.
	ii = 0;
	pC = (char *)pName;
	while ( (pC < tmpPc) && (ii < 6 ) )
	{
		if ( FAT__isSnameChar(*pC) )
		{
			*pSname++ = toupper(*pC);
			ii++;
		}
		pC++;
	}
	*pSname++ = '~';
	*pSname++ = '1';
	ii 		 += 2;
	while ( ii < 8 )
	{ 
		*pSname++ = ' ';
		ii++;
	}
	*pSname = 0;
	
	
	// Create extension.
	ii = 0;
	// if there is a '.' in long name
	if ( pEnd != tmpPc )
	{
		tmpPc++;
		while( (tmpPc < pEnd) && (ii < 3 ) )
		{
			if ( FAT__isSnameChar(*tmpPc) )
			{
				*pExt++ = toupper(*tmpPc);
				ii++;
			}
			tmpPc++;
		}
	}
	while ( ii < 3 )
	{
		*pExt++ = ' ';
		ii++;
	}
	*pExt = 0;
	
	return TRUE;
}

#pragma CODE_SECTION(_check2tailSname, ".fat_code")
// Function checks if short name entry already exists under current working 
// directory and append ~# if needed.
static void _check2tailSname(char * sname, const char * pExt, st_CURWORKDIR * pDir )
{
	st_FATDIRSEARCH ctl;
	st_FATDIRENT	ent;
	ENT_TYPE		entry;
	BOOL			bConflict 	= TRUE;
	unsigned short 	Num 		= 2;
	
	ent.sname 	= (char *)&ent.lname[0];
	ent.ext		= (char *)&ent.lname[9];
	
	FAT__getFrstDirEnt( &ctl, &ent, pDir);
	while( TRUE == bConflict )
	{
		bConflict = FALSE;
		while(1)
		{
			entry = ent.ent;
			if(entry == ENT_FREE)	break;
	
			if( (entry == ENT_DIR)||(entry == ENT_FILE) )
			{
				if( (strcmp(ent.sname, sname)==0)&&(strcmp(ent.ext, pExt)==0) )
				{
					_tailSname(sname, Num++);
					bConflict = TRUE;
					break;
				}
			}
			//  Locate next entry. 
			if(FAT__getNxtDirEnt(&ctl, &ent) == FALSE )	break;
		}
	}
}


#pragma CODE_SECTION(_tailSname, ".fat_code")
// Function checks to append ~# to sname.
static void _tailSname(char * sname, unsigned short Num )
{
	char *			pC;
	char *			pN;
	char			strNum[6];
	
	// Search current '~'
	pC = sname + 7;
	while( *pC != '~' ) pC--;

	// Create Num string.
	pN = &strNum[0];
	while(Num/10)
	{
		*pN++ 	= (Num%10) + 0x30;
		Num 	   /= 10;
	}
	*pN = (char)Num + 0x30;

	FAT_assert((pN-&strNum[0])<6, FAT__CREATEFILE3);

	while( (pC+(pN-strNum)+1) > (sname+7) ) pC--;
	
	// Fill the string.
	*pC++ = '~';
	while( pN >= strNum) *pC++ = *pN--;
}

#pragma CODE_SECTION(_createDirEnt, ".fat_code")
// Function writes the entries into cluster. 
// NOTE: pCtl is not valid after function returns. 
static BOOL _createDirEnt(	st_FATDIRSEARCH *	pCtl, 
							unsigned short * 	pEnt, 
							unsigned short 		numEnt,
							unsigned long 		nextAvlblClus)
{
	unsigned long		clus;
	st_FATDISK *		pDisk = pCtl->pDisk;
	
	while(1)
	{
		// At least write once.
		if( FAT__writeWord(	pCtl->phySec, 
							pCtl->wordOffset, 
							pEnt + (numEnt - 1)*16, 16, pDisk) == FALSE) return FALSE;

		if(--numEnt == 0) break;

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
				// Cross cluster. 
				pCtl->secOffset = 0;

				if(pCtl->curClus == 0)
				{
					// FAT12/16 support, rootclus = 0.
					if(pCtl->curEnt > pCtl->pDisk->rootEntCnt) return FALSE;
				}
				else
				{
					clus = FAT__clusEntry(pCtl->curClus, pDisk);
					if( clus >= pDisk->EOC)
					{
						// Locate next available cluster.
						if( nextAvlblClus == 0)
						{
							// Either root or disk full.
							return FALSE;
						}
	
						// update FAT. 
						FAT__updateFAT(pCtl->curClus, nextAvlblClus, 1, pDisk);
						FAT__updateFAT(nextAvlblClus, pDisk->EOC, 1, pDisk);
	
						// Only update this varialb here if pre-allocated cluster is used.
						pDisk->newStartSrchClus = nextAvlblClus + 1;
					
						// zero out the directory's new cluster before using it.
						pCtl->curClus = nextAvlblClus;
						pCtl->phySec = FAT__calcPhySecOfClus(nextAvlblClus, pDisk);
							
						_clearSec(pCtl->phySec, 0, pDisk->secPerClus, pDisk );
					}
					else 
					{ 				
						pCtl->curClus = clus;
						pCtl->phySec = FAT__calcPhySecOfClus(clus, pDisk);
					}
				}
			}	
		}
	}

	return TRUE;
}

#pragma CODE_SECTION(_genrtDirEnt, ".fat_code")
// Function creates directory entries based on file name.
static void _genrtDirEnt(	unsigned long 		clus, 
							const char * 		pName, 
							const char * 		pExt, 
							const char * 		pLname, 
							unsigned short 		attr,
							unsigned short * 	pEnt)
{		
	unsigned short			ii, jj;
	unsigned char			numLFN;
	unsigned char			chksum;
	unsigned char *			pEnd;
	unsigned char *			pC;
	const unsigned char *	pSname = (const unsigned char *)pName;
	const unsigned char * 	pExtName = (const unsigned char *)pExt;
	unsigned char			buf[13];

#ifdef SET_DATETIME
	unsigned short word;
	st_TIME t;
#endif

	// Fill sname entry. 
	for(ii=0; ii<4; ii++)
	{
		*pEnt = (*pName++)<<8;
		*pEnt++ |= *pName++;
	}

	*pEnt = (*pExt++)<<8;
	*pEnt++ |= *pExt++;

	*pEnt = (*pExt)<<8;
	*pEnt++ |= attr;

	// NTRes | CrtTimeTenth
	*pEnt++ = 0x0083;	
	*pEnt++ = 0xF051;
	*pEnt++ = 0xDB2C;
	
	// LstAccDate | FstClusHI
	*pEnt++ = 0xDB2C;

	// Use swapped Bytes to match "PC endian" 
	ii = (unsigned short)(((ULONG)clus >> 16) & 0x0000FFFF);
	*pEnt++ = ( ii<<8 )|( (ii>>8)&0x00FF );


#ifdef SET_DATETIME	
	// read date/time
	RTC_readTime( &t );

	// set time
	t.Second = RTC_BCD2INT( SECOND, t.Second );
	word = t.Second;
	
	t.Minute = RTC_BCD2INT(MINUTE, t.Minute);
	word |= (t.Minute<<5);
	
	t.Hour = RTC_BCD2INT(HOUR, t.Hour);
	word |= (t.Hour<<11);

	*pEnt = (word<<8);
	*pEnt |= ((word>>8)&0x00FF);
	pEnt++;

	// set date
	t.Day = RTC_BCD2INT( DAY, t.Day );
	word = t.Day;
	
	t.Month = RTC_BCD2INT( MONTH, t.Month );
	word |= (t.Month<<5);
	
	t.Year = RTC_BCD2INT( YEAR, t.Year );
	t.Year += 20; // year = 2000+year-1980;
	word |= (t.Year<<9);

	*pEnt = (word<<8);
	*pEnt |= ((word>>8)&0x00FF);	
	pEnt++;	
#else
	*pEnt++ = 0xF151;
	*pEnt++ = 0xDB2C;
#endif

	// FstClusLO 
	// Use swapped Bytes to match "PC endian"
	ii = (unsigned short)(clus & 0x0000FFFF);
	*pEnt++ = ( ii<<8 )|( (ii>>8)&0x00FF );
	
	// FileSize 
	*pEnt++ = 0;	
	*pEnt++ = 0;

	if(pLname == NULL) return;
	
	// Calculate sname checksum. MS algorithm. 
	chksum = 0;
	for(ii=0; ii<8; ii++)
	{	
		chksum &= 0x00FF;
		chksum = ( ((chksum & 1)? 0x80: 0) + (chksum >> 1) + pSname[ii] ) & 0x00FF;
	}
	for(ii=0; ii<3; ii++)
	{
		chksum &= 0x00FF;
		chksum = ( ((chksum & 1)? 0x80: 0) + (chksum >> 1) + pExtName[ii] ) & 0x00FF;
	}

	// Create the LFN entries. 
	// Search NULL or '/' terminator.
	pC = (unsigned char *)pLname;
	while( (*pC != 0)&&(*pC != '/') ) pC++;
	ii = pC - (unsigned char *)pLname;
	ii++; /* plus the NULL. */
	
	
	//ii = strlen(pLname);

	//if(pLname[ii - 1] == '/') ii--;

	//ii++; /* plus the NULL. */

	pEnd = (unsigned char *)pLname + ii;
	numLFN = 1;
	while(1)
	{
		if( (pEnd - (unsigned char *)pLname) <= 14 )
		{
			numLFN |= 0x40;

			// If it is exactly 13 characters, ignore the NULL.
			if( (pEnd - (unsigned char *)pLname) == 14 ) pEnd--;

			pC = (unsigned char *)buf;
			jj = pEnd-(unsigned char *)pLname;			
			for(ii=0; ii<jj; ii++) *pC++ = *pLname++;
			for(ii=jj; ii<13; ii++) *pC++ = 0xFFFF;

			if(buf[12] == '/') buf[12] = 0;			

			_fillLFN(numLFN, chksum, (const char *)buf, pEnt);
			break;
		}
		else
		{
			_fillLFN(numLFN, chksum, pLname, pEnt);

			numLFN++;
			pLname += 13;			
			pEnt += 16;
		}
	}
}

#pragma CODE_SECTION(_fillLFN, ".fat_code")
// Fill exact 13 unicode characters into LFN entry. 
static void _fillLFN(	unsigned char 	numLFN, 
			  			unsigned char 	chksum, 
			  			const char * 	pLname, 
			  			unsigned short* pEnt)
{
		unsigned short ii;

		*pEnt = numLFN << 8;		
		*pEnt++ |= ((*pLname) & 0x00FF);

		for(ii=0; ii<4; ii++)
		{
			*pEnt = (*pLname++) & 0xFF00;
			*pEnt++ |= ((*pLname) &0x00FF);
		}

		*pEnt = (*pLname++) & 0xFF00;
		*pEnt++ |= FAT_ATTR_LFN;
		
		//*pEnt = 0<<8;
		//*pEnt++ |= chksum;
		*pEnt++ = chksum;

		for(ii=0; ii<6; ii++)
		{
			*pEnt++ = (*pLname<<8)|(*pLname>>8);
			pLname++;
		}
		
		*pEnt++ = 0;

		for(ii=0; ii<2; ii++)
		{
			*pEnt++ = (*pLname<<8)|(*pLname>>8);
			pLname++;
		}
}

#pragma CODE_SECTION(_clearSec, ".fat_code")
// Function clears contiguous sectors.
static BOOL _clearSec(	unsigned long 	ulPhySec, 
						unsigned short 	val,
						unsigned short 	num,
						st_FATDISK * 	pDisk	 ) 
{
	unsigned short ii;
	unsigned short clear[256];
	unsigned short *pD = clear;

	for(ii = 0; ii < 256; ii++ ) *pD++ = val;
	
	for(ii = 0; ii < num; ii++ )
	{
		if(pDisk->writeSec(ulPhySec++, clear, FALSE) == FALSE )	return FALSE;
	}

	return TRUE;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
