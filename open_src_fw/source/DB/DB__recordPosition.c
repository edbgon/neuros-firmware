/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to check record position in given DB.
///
/// <B>REVISION</B>
/// @li 10/23/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "db.h"
#include "db_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
#define DB_MAXDBNODES		8			/* Maximum children nodes per DB. */

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(DB__recordPosition, ".db_code")
/// Function checks to see if specified record exists in DB. If it does,
/// function also sets up the record position value, which is the SAI entry.
/// if it does not, function sets up the position value to where it should be.
///
/// @param id
///			DB ID.
/// @param pPosition
///			Position data pointer.
/// @param pRecord
///			DB record.
/// @param bIgnorRule
///			If TRUE, search till end.
/// @return
///			TRUE if record found, otherwise FALSE.
///
BOOL DB__recordPosition(	DB_ID				id, 
							DB_ENTRY *			pPosition, 
							const DB_DATA *		pRecord,
							BOOL				bIgnoreRule )
{
	unsigned short	field[DB_MAXFIELDLEN];
	DB_ENTRY		entry;			/* SAI entry number. */
	DB_MDBOFFSET	offset;			/* File offset in MDB file. */
	short			comp;			/* Field compare result. */
	File *			idxfile;
	File *			dbfile;

	/* Open MDB and SAI files. */
	idxfile = FAT_fopen(DB__name(id, SAI), rb);
	dbfile  = FAT_fopen(DB__name(id, MDB), rb);
	
	
	/* Points to the first valid entry. */
	entry = DB_SAIFIRSTENTRY;


	/* SAI entry takes 64bits, 4 words per entry. */
	FAT_fseek(idxfile, (long)entry << 2, SEEK_HEAD);
	FAT_fread(idxfile, (unsigned short *)&offset, 2);

	while(offset)
	{
		FAT_fseek(dbfile, offset, SEEK_HEAD);
		FAT_fread(dbfile, field, DB_MAXFIELDLEN);

		/* Only compare the primary field. */
		comp = DB__compare(field, (unsigned short *)pRecord );

		if( comp == 0)
		{
			/* Record found!. */
			FAT_fclose(idxfile);
			FAT_fclose(dbfile);

			*pPosition = entry;
			return TRUE;
		}
		else if (comp < 0)
		{
			/* ASSUMPTIION:
			** If data under this rule are not presorted, this rule must 
			** support multiple record references, which means any record
			** can possibly occur multiple times under this rule. 
			*/
			entry++;

			/* Skip PAI entry. */
			FAT_fseek(idxfile, 2, SEEK_MID);			
			FAT_fread(idxfile, (unsigned short *)&offset, 2);
		}
		else
		{
			if(bIgnoreRule == FALSE) break;
			
			else
			{
				entry++;

				/* Skip PAI entry. */
				FAT_fseek(idxfile, 2, SEEK_MID);			
				FAT_fread(idxfile, (unsigned short *)&offset, 2);
			}
		}
	}


	/* Record does not exist. */
	FAT_fclose(idxfile);
	FAT_fclose(dbfile);

	
	/* Sets up position. */
	*pPosition = entry;

	return FALSE;	
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
