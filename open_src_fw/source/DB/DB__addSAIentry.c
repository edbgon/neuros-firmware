/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to return info of given DB.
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
#pragma CODE_SECTION(DB__addSAIentry, ".db_code")
/// 
/// Function adds a new SAI entry.
///
/// @param id
///			DB ID.
/// @param entry
///			Entry added.
/// @param mdb
///			DB MDB offset.
/// @param pai
///			DB PAI offset.
/// @return
///			TRUE if successfully added, otherwise FALSE.
///
BOOL DB__addSAIentry(DB_ID				id, 
					 DB_ENTRY			entry,
					 DB_MDBOFFSET		mdb,
					 DB_PAIOFFSET		pai)
{

	unsigned long	offset[2];
	unsigned long	fsize;
	unsigned short	entryNum;
	File *			idxfile;

	/* Update record number. */
	idxfile = FAT_fopen(DB__name(id, SAI), r_b);
	fsize = idxfile->size;
	
	FAT_fseek(idxfile, DB_SAIENTRYNUMOFFSET, SEEK_HEAD);
	FAT_fread(idxfile, &entryNum, 1);

	entryNum++;

	FAT_fseek(idxfile, -1, SEEK_MID);
	FAT_fwrite(idxfile, &entryNum, 1);


	/* Load buffer. */
	offset[0] = mdb;
	offset[1] = pai;

	/* Check to see if there is any free entries. */
	if((long)fsize >= (long)((unsigned long)(entryNum + DB_SAIFIRSTENTRY + 1)<<2) ){

		FAT_finsert( idxfile, 
					( (unsigned long)entry << 2), 
					(unsigned short *)offset, 
					4, fsize);
	}
	else
	{
		FAT_finsert(idxfile, 
					( (unsigned long)entry << 2), 
					(unsigned short *)offset, 
					4, 0L);
	}

	FAT_fclose(idxfile);
	
	return TRUE;
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
