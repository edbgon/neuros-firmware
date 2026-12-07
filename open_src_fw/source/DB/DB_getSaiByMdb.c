/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to fetch SAI entry based on MDB offset.
///
/// <B>REVISION</B>
/// @li 04/02/2004 M.GAO	<br>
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
#pragma CODE_SECTION(DB_getSaiByMdb, ".db_code")
/// 
/// Function calculates SAI entry based on MDB offset.
///
///	@param mdb
///			MDB offset.
/// @param id
///			DB ID.
/// @return
///			DB SAI entry.
///
DB_ENTRY DB_getSaiByMdb(ULONG mdb, DB_ID id)
{
	File * 			idxfile;
	unsigned long	signature;
	DB_ENTRY		entry;
	unsigned short  entryNum;
	ULONG			mdbEnt[2];
	
	/* Change to corresponding root DB directory. */
	if(DB__cdDBdir(DB__name(DB__rootID(id), MDB)) == FALSE) 
	{	
		return DB_INVALID_ENTRY;
	}

	
	/* Open SAI file. */
	idxfile = FAT_fopen(DB__name(id, SAI), rb);

	/* Check SAI file signature for safe. */
	FAT_fread(idxfile, (unsigned short *)&signature, 2);

	if( signature != DB_SAI_SIGNATURE ) 
	{
		/* Invalid field access. */
		FAT_fclose(idxfile);
		return DB_INVALID_ENTRY;
	}
	

	/* Check if dbEntry is valid. */
	FAT_fseek(idxfile, DB_SAIENTRYNUMOFFSET, SEEK_HEAD);
	FAT_fread(idxfile, &entryNum, 1);

	FAT_fseek(idxfile, (unsigned long)(DB_SAIFIRSTENTRY)<<2, SEEK_HEAD);
	entry = 0;
	while(entryNum--)
	{
		FAT_fread(idxfile, (unsigned short *)&mdbEnt, 4);
		if(mdbEnt[0] == mdb) 
		{
			FAT_fclose(idxfile);
			return entry;
		}
		entry++;
	}
	
	FAT_fclose(idxfile);
	return DB_INVALID_ENTRY;	
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
