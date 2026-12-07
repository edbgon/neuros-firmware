/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to fetch DB key display data.
///
/// <B>REVISION</B>
/// @li 10/22/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "db.h"
#include "db_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(DB_dspData, ".db_code")
/// 
/// Function reads back the database display data and returns data length
/// in words.
/// @param id
///			DB ID.
/// @param pData
///			Display data buffer.
/// @param idx
///			Key index.
/// @return
///			Display data length in words.
///
DB_DSPDATALEN DB_dspData(DB_ID id, DB_DSPDATA pData, DB_DSPDATAIDX idx )
{
	File *			file;
	unsigned long	pName;
	unsigned short	len;

	/* Change to corresponding root DB directory. */
	if(DB__cdDBdir(DB__name(DB__rootID(id), MDB)) == FALSE) return 0;	

	/* Check to see if id points to a virtual DB. */
	if( DB_registration[id].fname == NULL ) 
	{
		/* Virtual DB, access through its parent. */
		id = DB_idtree.node[id].parent->id;
	}

	if( (file = FAT_fopen(DB__name(id, MDB), rb) ) == NULL ) return 0;


	FAT_fseek(file, DB_PNAME_OFFSET + ((long)idx << 2), SEEK_HEAD);
	FAT_fread(file, (unsigned short *)&pName, 2);
	
	FAT_fseek(file, pName, SEEK_HEAD);
	FAT_fread(file, pData, 1);
	
	len = *pData;
	FAT_fread(file, pData, len);
	
	FAT_fclose(file);
	
	return len;	
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
