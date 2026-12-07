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
#define RETURN_ERROR	{FAT_fclose(file);return FALSE;}

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/

#pragma CODE_SECTION(DB_info, ".db_code")
#if 1
///
/// Function returns information of specified database.
///
/// @param hdl
///			DB query handle.
/// @return
///			DB info data pointer.
///
st_DBINFO * DB_info(DB_HDL hdl)
{
	return(&DB_qinfo[hdl]);
}

#else
///
/// Function returns information of specified database.
///
/// @param id
///			DB ID.
/// @param pInfo
///			Info data buffer.
/// @return
///			TRUE if info successfully retrieved, otherwise FALSE.
///
BOOL DB_info(DB_ID id, st_DBINFO * pInfo)
{
	File * 			file;
	
	pInfo->id = id;
	
	/* Check to see if id points to a virtual DB. */
	if( DB_registration[id].fname == NULL ) 
	{
		pInfo->bVirtual = TRUE;
		
		/* Virtual DB, access through its parent. */
		id = DB_idtree.node[id].parent->id;
	}
	else pInfo->bVirtual = FALSE;
	
	
	if( DB__info(id, pInfo) == TRUE )
	{
		/* Read back SAI entry number. */
		if( (file = FAT_fopen(DB__name(id, SAI), rb) ) == NULL ) return FALSE;

		FAT_fseek(file, DB_SAIENTRYNUMOFFSET, SEEK_HEAD);	
		FAT_fread(file, &pInfo->numOfSAIent, 1);
		FAT_fclose(file);
		return TRUE;
	}
	else return FALSE;
}
#endif


#pragma CODE_SECTION(DB__info, ".db_code")
/// 
/// Function returns information of specified database, this function is 
/// only available internally to DB module.
///
/// @param id
///			DB ID.
/// @param pInfo
///			Info data buffer.
/// @return
///			TRUE if info successfully retrieved, otherwise FALSE.
///
BOOL DB__info(DB_ID id, st_DBINFO * pInfo)
{
	File *				file;
	st_DBHEADER			header;
	unsigned long		signature;		

	#if 1
	pInfo->id = id;
	
	/* Check to see if id points to a virtual DB. */
	if( DB_registration[id].fname == NULL ) 
	{
		pInfo->bVirtual = TRUE;
		
		/* Virtual DB, access through its parent. */
		id = DB_idtree.node[id].parent->id;
	}
	else pInfo->bVirtual = FALSE;
	#endif
	
	// Change to corresponding root DB directory. all files contained
	// in this directory.
	if(DB__cdDBdir(DB__name(DB__rootID(id), MDB)) == FALSE)   return FALSE;
	
	if( (file = FAT_fopen(DB__name(id, MDB), rb) ) == NULL ) return FALSE;
	
	if( FAT_fread(file, (unsigned short *)&header, sizeof(st_DBHEADER)) 
			!= sizeof(st_DBHEADER) ) RETURN_ERROR;

	FAT_fseek(file, header.len - 2, SEEK_HEAD);
	FAT_fread(file, (unsigned short *)&signature, 2);

	/* Check signature here for safe. */
	if( signature != DB_HEADER_SIGNATURE ) RETURN_ERROR;

	/* Copy information over. */
	pInfo->attribute = header.attribute;
	pInfo->numOfFields = header.numOfFields;
	pInfo->numOfKeys = header.numOfKeys;
	pInfo->status = header.status;
	pInfo->ptrXIM = ((long)header.ptrXIMhi<<16)|header.ptrXIMlo;
	
	FAT_fclose(file);	

	return TRUE;	
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
