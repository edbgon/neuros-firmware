/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2004 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to fetch record MDB by the record data.
///
/// <B>REVISION</B>
/// @li 06/30/2003 M.GAO	<br>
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
#pragma CODE_SECTION(DB_getMdbByRecord, ".db_code")
/// Function checks return the MDB offset by record data.
///
/// @param id
///			DB ID.
/// @param pData
///			DB primary record data.
/// @return
///			MDB offset of record.
///
DB_MDBOFFSET DB_getMdbByRecord(DB_ID id, const unsigned short * pData)
{
	unsigned short	field[DB_MAXFIELDLEN];
	DB_ENTRY		entry;			/* SAI entry number. */
	DB_MDBOFFSET	offset;			/* File offset in MDB file. */
	File *			idxfile;
	File *			dbfile;

	if(DB__cdDBdir(DB__name(DB__rootID(id), MDB)) == FALSE)   return 0;
	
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
		unsigned short len;
		
		FAT_fseek(dbfile, offset, SEEK_HEAD);
		FAT_fread(dbfile, field, DB_MAXFIELDLEN);

		/* Only compare the primary field. */
		if(len = DB__getField(field, 0, field))
		{
			unsigned short * pS = (unsigned short *)field;
			unsigned short * pD = (unsigned short *)pData;
			do
			{
				if(*pS++ != *pD++) break;
		
			} while(--len);
			
			if( 0 == len )
			{
				/* Record found!. */
				FAT_fclose(idxfile);
				FAT_fclose(dbfile);
	
				return offset;
			}
		}

		entry++;

		/* Skip PAI entry. */
		FAT_fseek(idxfile, 2, SEEK_MID);			
		FAT_fread(idxfile, (unsigned short *)&offset, 2);
	}


	/* Record does not exist. */
	FAT_fclose(idxfile);
	FAT_fclose(dbfile);

	// Not found.
	return 0L;	
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
