/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to remove specified DB record.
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
static BOOL _removeChildIdx(DB_DATA *,DB_FIELDIDX,DB_MDBOFFSET);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(DB_removeRecord, ".db_code")
/// 
/// Function removes specified record reference from the child database.
///
/// @param childId
///			Child DB ID.
/// @param childEntry
///			child DB entry.
/// @param paiEntry
///			child DB PAI entry.
/// @return
///			TRUE if record successfully removed, otherwise FALSE.
///
BOOL DB_removeRecord(DB_ID childId, DB_ENTRY childEntry, DB_ENTRY paiEntry)
{
	unsigned short	entryNum;
	DB_MDBOFFSET	root;
	DB_MDBOFFSET	child;
	DB_PAIOFFSET	pai;
	DB_FIELDIDX		fldidx;
	DB_RECLEN		len;
	File *			idxfile;
	File *			dbfile;
	unsigned short	record[DB_MAXRECLEN];	
	
	if(DB__cdDBdir(DB__name(DB__rootID(childId), MDB)) == FALSE)   return FALSE;	
	
	fldidx = DB__fieldIndex(childId);

	/* Fetch child MDB offset. */
	idxfile = FAT_fopen(DB__name(childId, SAI), rb);
	FAT_fseek(idxfile, (long)(childEntry + DB_SAIFIRSTENTRY) << 2, SEEK_HEAD);
	FAT_fread(idxfile, (unsigned short *)&child, 2);
	FAT_fread(idxfile, (unsigned short *)&pai, 2);
	FAT_fclose(idxfile);

	/* Update root record, remove child index. */
	idxfile = FAT_fopen(DB__name(childId, PAI), rb);
	FAT_fseek(idxfile, pai+((paiEntry-1)<<1), SEEK_HEAD);
	FAT_fread(idxfile, (unsigned short *)&root, 2);
	FAT_fclose(idxfile);	

	dbfile = FAT_fopen(DB__name(DB__rootID(childId), MDB), r_b);
	FAT_fseek(dbfile, root, SEEK_HEAD);
	DB__getRecord(dbfile, record);
	
	_removeChildIdx(record, fldidx, child);

	len = DB__recordLen(record);

	FAT_fseek(dbfile, root, SEEK_HEAD);
	FAT_fwrite(dbfile, (unsigned short *)record, len);
	FAT_fclose(dbfile);


	/* Search child PAI to remove specified parent entry. */
	DB__removePAIentry(childId, root, pai, &entryNum);

	if(entryNum == 0)
	{
		/* No PAIs left for this entry, delete it. */
		DB__deleteChildRecord(childId, childEntry);
	}

	return TRUE;
}

#pragma CODE_SECTION(_removeChildIdx, ".db_code")
// Function removes specified child index value from the parent record. 
static BOOL _removeChildIdx(DB_DATA *		pRecord, 
							DB_FIELDIDX		fldidx, 
							DB_MDBOFFSET	childMdb)
{
	unsigned long		mdb;
	unsigned short *	pD;
	unsigned short *	pT;
	
	pD = (unsigned short *)DB__locateField(pRecord, fldidx);
	
	while(1)
	{
		if(*pD == DB_ESCCHAR) pD++;
  		else if( (*pD==DB_RECDLMT) ||(*pD==DB_FLDDLMT) )  break;
		
		mdb = (unsigned long)(*pD)<<16;		
		pT = pD++;
		
		if(*pD == DB_ESCCHAR) pD++;		
		else if( (*pD==DB_RECDLMT) ||(*pD==DB_FLDDLMT) )  break;
		
		mdb |= (unsigned long)(*pD);

		if( mdb	== childMdb)
		{
			*pT  = 0;
			*pD  = 0;
		}
		
		pD++;
	}
		
	return TRUE;	
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
