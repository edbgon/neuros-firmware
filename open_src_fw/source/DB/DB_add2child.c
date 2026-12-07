/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to add a root record reference to child DB.
///
/// <B>REVISION</B>
/// @li 10/22/2003 M.GAO	<br>
///     Initial creation.
/// @li 04/06/2004 M.GAO	<br>
///		Assert does not support long value.

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "db.h"
#include "db_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
static BOOL _replacePAI(DB_ID,DB_MDBOFFSET,DB_MDBOFFSET);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(DB_add2child, ".db_code")
///
/// Function adds specified record to given child DB.
///
/// @param rootMdb
///			Root record MDB offset.
/// @param childID
///			Child DB ID.
/// @param childRecord
///			Child record.
/// @return
///			TRUE if successful, otherwise FALSE.
///
BOOL DB_add2child( 	DB_MDBOFFSET	rootMdb,
				  	DB_ID			childID, 
				  	const DB_DATA *	childRecord)
{
	DB_ID				rootID;
	st_DBIDNODE *		node;
	DB_FIELDIDX			fldidx;
	DB_MDBOFFSET		childMdb;
	DB_MDBOFFSET		newOffset;
	DB_MDBOFFSET		tmpMdb;
	DB_RECLEN			originalLen;
	DB_RECLEN			childLen;
	DB_RECLEN			newLen;
	unsigned short		flag;
	File *				dbfile;
	File *				idxfile;
	unsigned short		record[DB_MAXRECLEN];
	//unsigned short	childRecord[DB_MAXRECLEN];

	/* Fetch root MDB entry. */
	rootID = DB__rootID(childID);

	if(DB__cdDBdir(DB__name(rootID, MDB)) == FALSE)   return FALSE;	
	
	//idxfile = FAT_fopen(DB__name(rootID, SAI), rb);
	//FAT_fseek(idxfile, (unsigned long)(rootEntry+DB_SAIFIRSTENTRY) << 2, SEEK_HEAD);
	//FAT_fread(idxfile, (unsigned short *)&mdb, 2);
	//FAT_fclose(idxfile);

	/* Fetch root record. */
	dbfile = FAT_fopen(DB__name(rootID, MDB), rb);
	FAT_fseek(dbfile, rootMdb, SEEK_HEAD);
	DB__getRecord(dbfile, record);
	FAT_fclose(dbfile);


	/* Fetch child MDB entry. */
	//idxfile = FAT_fopen(DB__name(childID, SAI), rb);
	//FAT_fseek(idxfile, (unsigned long)(childEntry+DB_SAIFIRSTENTRY) << 2, SEEK_HEAD);
	//FAT_fread(idxfile, (unsigned short *)&newOffset, 2);
	//FAT_fclose(idxfile);

	/* Fetch child record. */
	//dbfile = FAT_fopen(DB__name(childID, MDB), rb);
	//FAT_fseek(dbfile, newOffset, SEEK_HEAD);
	//DB__getRecord(dbfile, childRecord);
	//FAT_fclose(dbfile);
	
	/* ID to field index. */
	fldidx = DB__fieldIndex(childID);

	originalLen = DB__recordLen(record);
	childLen = DB__recordLen(childRecord);
	
	/* Insert to child. */
	childMdb = DB__insert2leaf(	childID, 
								rootID, 
								rootMdb,
								record, 
								childRecord, 
								childLen, 
								TRUE);
							
	/* Update root DB field value. */
	DB__addChildIdx(record, fldidx, childMdb);
	
	newLen = DB__recordLen(record);
		
	/* If newLen == originalLen, the original is able to hold the new
	** index without extending record length, we'll just write back the 
	** new record.
	*/
	if(newLen == originalLen) 
	{		
		dbfile = FAT_fopen(DB__name(rootID, MDB), r_b);
		FAT_fseek(dbfile, rootMdb, SEEK_HEAD);
		FAT_fwrite(dbfile, (unsigned short *)record, newLen);
		FAT_fclose(dbfile);
	
		return TRUE;	
	}
	
	else
	{
		/* Mark the original as deleted. */
		dbfile = FAT_fopen(DB__name(rootID, MDB), r_b);

		newOffset = dbfile->size;

		FAT_fseek(dbfile, rootMdb, SEEK_HEAD);
		FAT_fread(dbfile, (unsigned short *)&flag, 1);
		
		flag |= RECORD_DELETED;

		FAT_fseek(dbfile, -1, SEEK_MID);
		FAT_fwrite(dbfile, (unsigned short *)&flag, 1);

		/* Append new to the end of file. */
		FAT_fseek(dbfile, newOffset, SEEK_HEAD);
		FAT_fwrite(dbfile, (unsigned short *)record, newLen);
		FAT_fclose(dbfile);

		/* Search and replace SAI entry. */
		idxfile = FAT_fopen(DB__name(rootID, SAI), r_b);
		FAT_fseek(idxfile,(unsigned long)(DB_SAIFIRSTENTRY) << 2,SEEK_HEAD);
		while(1)
		{
			FAT_fread(idxfile, (unsigned short*)&tmpMdb, 2);
			DB_assert(tmpMdb != 0, DB_ADD2CHILD);
			
			if(tmpMdb == rootMdb)
			{
				FAT_fseek(idxfile,-2,SEEK_MID);
				FAT_fwrite(idxfile, (unsigned short *)&newOffset, 2);
				break;
			}				
			// Skip PAI entry.
			FAT_fread(idxfile, (unsigned short*)&tmpMdb, 2);
		}		
		FAT_fclose(idxfile);

		/* Search and replace all children PAIs. */
		node = &DB_idtree.node[rootID];
		node = node->child;

		while(node->next)
		{
			_replacePAI(node->next->id, rootMdb, newOffset);
			
			node = node->next;
		}
	}
	return TRUE;
}

#pragma CODE_SECTION(_replacePAI, ".db_code") 
// Function replaces PAI entry of the given child DB.
static BOOL _replacePAI(	DB_ID			id, 
							DB_MDBOFFSET	oldOffset,  
							DB_MDBOFFSET	newOffset) 
{
	DB_MDBOFFSET		mdb;	
	DB_PAIOFFSET		offset;
	st_DBPAICTL			control;
	File *				idxfile;

	idxfile = FAT_fopen(DB__name(id, PAI), r_b);

	offset = DB_PAIHEADERLEN;

	while(1)
	{
		FAT_fseek(idxfile, offset, SEEK_HEAD);

		if( FAT_fread(idxfile, (unsigned short *)&control, sizeof(st_DBPAICTL)) == 0 ) break;

		
		while(control.entryNum--)
		{
			FAT_fread(idxfile, (unsigned short *)&mdb, 2);

			if(oldOffset == mdb)
			{
				FAT_fseek(idxfile, -2, SEEK_MID);
				FAT_fwrite(idxfile, (unsigned short *)&newOffset, 2);
			}
		}

		offset += control.dlen;
	}

	FAT_fclose(idxfile);

	return TRUE;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
