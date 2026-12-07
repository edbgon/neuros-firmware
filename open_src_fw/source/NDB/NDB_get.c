/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2004 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides support to extract record information.
///
/// <B>REVISION</B>
/// @li 05/25/2004 M.GAO	<br>
///     Initial creation.
///
/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_main.h"
#include "../system/sys_hardware.h"
#include "../system/sys_assert.h"
#include "../menu/tmplt.h"
#include "ndb.h"
#ifdef SP_SUPPORT

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(NDB_getTitle, ".ndb_code")
///
/// Function extracts title information.
/// 
/// @param ndbOffset
///			NDB offset.
/// @param ndbfp
///			NDB file pointer.
/// @param title
///			Title data buffer pointer.
/// @return
///			Number of words in title, including NULL terminator.
///
int NDB_getTitle(unsigned long ndbOffset, File * ndbfp, unsigned short * title)
{	
	st_NDBENTRYHEADER header;
	
	FAT_fseek(ndbfp, ndbOffset, SEEK_HEAD);
	FAT_fread(ndbfp, (unsigned short *)&header, sizeof(st_NDBENTRYHEADER));
	if(header.checksum != NDB__checksum(&header))
	{
		title[0] = 0;
		return 0;
	}
	
	return FAT_fread(ndbfp, title, header.artistOffset);
}


#pragma CODE_SECTION(NDB_getGenre, ".ndb_code")
///
/// Function extracts genre information.
/// 
/// @param ndbOffset
///			NDB offset.
/// @param ndbfp
///			NDB file pointer.
/// @param genre
///			genre data buffer pointer.
/// @return
///			Number of words in genre, including NULL terminator.
///
int NDB_getGenre(unsigned long ndbOffset, File * ndbfp, unsigned short * genre)
{	
	st_NDBENTRYHEADER header;
	
	FAT_fseek(ndbfp, ndbOffset, SEEK_HEAD);
	FAT_fread(ndbfp, (unsigned short *)&header, sizeof(st_NDBENTRYHEADER));
	if(header.checksum != NDB__checksum(&header))
	{
		genre[0] = 0;
		return 0;
	}
	FAT_fseek(ndbfp, header.genreOffset, SEEK_MID);
	return FAT_fread(ndbfp, genre, header.genreOffset-header.pathOffset);
}


#pragma CODE_SECTION(NDB__checksum, ".ndb_code")
///
/// Function creates NDB entry header checksum.
/// 
/// @param h
///			NDB entry header pointer.
/// @return
///			NDB entry header checksum.
///
unsigned int NDB__checksum(st_NDBENTRYHEADER * h)
{
	unsigned short ii, t, * pD;
	
	pD = (unsigned short *)h;
	
	t = 0;
	for(ii = 0; ii < 11; ii++)
	{
		t ^= *pD++;
	}	
	
	return t;
}

#endif
/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
