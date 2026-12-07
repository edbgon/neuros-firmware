/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to fetch field data in DB record.
///
/// <B>REVISION</B>
/// @li 10/22/2003 M.GAO	<br>
///     Initial creation.
/// @li 07/23/2004 M.GAO	<br>
///		Change to DB directory before trying to open DB files.
///
/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "db.h"
#include "db_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(DB_getField, ".db_code")
/// 
/// Function gets interpreted data of the specified record field out of 
/// given record.
///
///	@param pInfo
///			DB info data pointer.
/// @param pRecord
///			DB record data.
/// @param fldIdx
///			DB field index.
/// @param pData
///			Field data buffer.
/// @return
///			Data length in words.
///

DB_FIELDLEN DB_getField(	const DB_DATA *	pRecord, 
						 	DB_FIELDIDX		fldIdx, 
						 	DB_DATA *		pData,
						 	st_DBINFO *		pInfo)
{
	st_DBIDNODE *		node;
	DB_ID				tmpid;
	DB_MDBOFFSET		childMdb;
	File *				file;
	unsigned short		ii;
	unsigned short		record[DB_MAXRECLEN];
	
	if(NULL == pData) return 0;
	
	ii = DB__getField(pRecord, fldIdx, pData);
	
	if( (0==fldIdx)||(0==ii)||(fldIdx >= pInfo->numOfKeys) ) return ii;
	
	//!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	// Currently only the first child MDB in field is fetched, this is 
	// definitely a hole in algorithm, since there might be more than
	// one there. I simply don't worry about it now because this
	// feature is not used anyway.
	//!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	childMdb = ((unsigned long)(*(unsigned short *)pData)<<16)|(*((unsigned short *)pData+1));
	
	// Virtual DB, no data available.
	//if(pInfo->bVirtual == TRUE) return 0;	
	
	/* Get field DB id. */
	//node = DB_idtree.node[pInfo->id].child; 
	node = DB_idtree.node[DB_rootID(pInfo->id)].child; 
	for(ii = 0; ii < fldIdx; ii++ ) node = node->next;
	
	tmpid = node->id;

	DB__cdDBdir(DB__name(DB__rootID(tmpid), MDB));
	
	/* Open child DB MDB file. */
	file = FAT_fopen(DB__name(tmpid, MDB), rb);

	/* Seek to offset. */
	FAT_fseek(file, childMdb, SEEK_HEAD);
	
	DB__getRecord(file, record);
	FAT_fclose(file);

	return( DB__getField(record, 0, pData) );
}


#pragma CODE_SECTION(DB__getField, ".db_code")
/// 
/// Function gets data of the specified record field out of given record with
/// all escape/delimiter characters stripped.
///
/// @param pRecord
///			DB record data.
/// @param fldIdx
///			DB field index.
/// @param pData
///			Field data buffer.
/// @return
///			Data length in words.
///
DB_FIELDLEN DB__getField(	const DB_DATA *	pRecord, 
						 	DB_FIELDIDX		fldIdx, 
						 	DB_DATA *		pData)
{
	const unsigned short *	pSrc;
	unsigned short *		pDst;
	
	pSrc = (const unsigned short *)DB__locateField(pRecord, fldIdx); 
	
	if( NULL == pSrc )
	{		
		/* Unable to locate the specified field. */
		return 0;
	}

	
	if( (*pSrc == DB_RECDLMT)||(*pSrc == DB_FLDDLMT) )
	{		
		/* Empty record. */
		return 0;
	}


	pDst = (unsigned short *)pData;
	/* Start to fetch field. */
	while(1) 
	{
		if( *pSrc == DB_ESCCHAR) 
		{
			pSrc++;
			*pDst++ = *pSrc++;
		}
		else{
			*pDst++ = *pSrc++;
		}

		if( (*pSrc == DB_RECDLMT)||(*pSrc == DB_FLDDLMT) ) break;
	}
	
	return (pDst - (unsigned short *)pData);
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
