/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to query database.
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
static DB_HDL _query(DB_ID, DB_ENTRY, DB_DATA *, DB_HDL);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
//#pragma CODE_SECTION(DB_queryFirst, ".db_code")
#pragma CODE_SECTION(DB_queryFirst, ".sram0_resident")
/// 
/// Function queries the specified database and sets up query controls. 
///
/// @param id
///			DB ID.
/// @param fldIdx
///			Query field index.
/// @param fldEntry
///			Query field entry.
/// @param dbEntry
///			DB data entry. First long word contains record MDB offset.
/// @param pData
///			DB record data.
/// @return
///			Valid query handle if successful, otherwise DB_INVALID_HDL.
///			 Note that a valid handle return does NOT mean a valid 
///			 record has been found, the record might be empty.
///
DB_HDL DB_queryFirst(	DB_ID			id, 
					 	DB_FIELDIDX		fldIdx, 
					 	DB_ENTRY		fldEntry, 
					 	DB_ENTRY		dbEntry,
					 	DB_DATA *		pData)
{
	DB_HDL			hdl;
	DB_ID			tmpid;
	USHORT			entryNum;
	unsigned short	ii;
	st_DBQUERYCTL * pCtl;
	st_DBIDNODE *	node;
	st_DBINFO *		pInfo;
			
	/* Locate first available query control OBJ. */
	for( ii = 0; ii < DB_OPENMAX; ii++ ) 
	{		
		if( DB_qctl[ii].free == TRUE ) 	break;
	}
	if ( ii == DB_OPENMAX ) return DB_INVALID_HDL;	

	/* Valid handle found. */	
	hdl  		= ii;
	pCtl 		= &DB_qctl[hdl];
	pCtl->free 	= FALSE;
	pInfo 		= &DB_qinfo[hdl];
	
	if( DB__info(id, pInfo) == FALSE )
	{
		pCtl->free = TRUE;
		return DB_INVALID_HDL;
	}
	
	// start querying.
	node = &DB_idtree.node[id];
	
	/* Check to see if id points to a virtual DB. */
	//if( DB_registration[id].fname == NULL ) 
	if(pInfo->bVirtual == TRUE)
	{
		/* Virtual DB, access through its parent. */
		node = node->parent;		
		return( _query(node->id, dbEntry, pData, hdl) );		
	}

	/* Check to see if primary key is used to access the database. */
	//if( fldIdx == 0 )
	if( (fldIdx == 0)||(fldIdx == 0xffff) )
	{
		/* Primary key detected, query DB directly. */
		return( _query(id, dbEntry, pData, hdl) );
	}

	/* Following code to access DB using specified key. */
	/* Check to see if this is a valid key. */
	//if( DB__info(id, &info) == FALSE ) return DB_INVALID_HDL;
	//if( fldIdx >= info.numOfKeys ) return DB_INVALID_HDL;
	if( fldIdx >= pInfo->numOfKeys )
	{
		pCtl->free = TRUE;
		return DB_INVALID_HDL;
	}

	/* Fetch the access field DB ID. */
	node = node->child; 
	for(ii = 0; ii < fldIdx; ii++ ) node = node->next;

	tmpid = node->id;

	/* Locate the key. */
	hdl = _query(tmpid, fldEntry, pData, hdl);
	if(hdl == DB_INVALID_HDL) return hdl;


	//pCtl = &DB_qctl[hdl];
	/* Close current MDB file. */
	FAT_fclose(pCtl->dbfile);

	/* Close current SAI file. */
	FAT_fclose(pCtl->idxfile);


	/* Open MDB file. */
	pCtl->dbfile = FAT_fopen(DB__name(id, MDB), rb);

	/* Open PAI file. */
	pCtl->idxfile = FAT_fopen(DB__name(tmpid, PAI), rb);
	
	if( pCtl->pai == 0) 
	{
		/* Empty PAI entry. */
		pCtl->free = TRUE;

		FAT_fclose(pCtl->idxfile);
		FAT_fclose(pCtl->dbfile);
		return DB_INVALID_HDL;
	}

	/* PAI entry always takes 32 bits. */
	pCtl->step = 1;
	
	/* Locate the entry number. */
	FAT_fseek(pCtl->idxfile, pCtl->pai - 4, SEEK_HEAD);
	FAT_fread(pCtl->idxfile, &entryNum, 1);
	
	pInfo->numOfPAIent = entryNum+1;
	if(dbEntry > entryNum)
	{
		/* Empty PAI entry. */
		pCtl->free = TRUE;
		FAT_fclose(pCtl->idxfile);
		FAT_fclose(pCtl->dbfile);
		return DB_INVALID_HDL;
	}
	
	pCtl->idx = pCtl->pai;

#if 1
	/* !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	** I chose the confusing way to ease my UI application. :(
	** Any query via PAI MUST add ONE entry offset, thus the UI
	** can use the same code to query no matter it is via SAI or PAI,
	** since "dbEntry == 0" always points to the default empty entry
	** if we directly query the DB through SAI ( fldIdx == 0 ).
	** !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	*/
	pCtl->idx -= 2;	
#endif

	/* Locate the record index. */
	FAT_fseek(pCtl->idxfile, pCtl->idx + (dbEntry << 1), SEEK_HEAD);
	FAT_fread(pCtl->idxfile, (unsigned short *)&pCtl->pai, 2);
		
	/* Locate the record. */
	FAT_fseek(pCtl->dbfile, pCtl->pai, SEEK_HEAD);

	/* Fetch record. */
	if( DB__getRecord(pCtl->dbfile, pData) == FALSE ) 
	{		
		/* No record available. */
		pCtl->free = TRUE;
		FAT_fclose(pCtl->idxfile);
		FAT_fclose(pCtl->dbfile);
		return DB_INVALID_HDL;
	}

	return hdl;
}

#pragma CODE_SECTION(DB_queryNext, ".db_code")
/// 
/// Function queries database through specified database handle.
///
/// @param hdl
///			DB query handle.
/// @param entry
///			DB data entry.
/// @param pData
///			DB record data buffer. First long word contains record MDB offset.
/// @return
///			TRUE if successfully queried, otherwise FALSE.
///
BOOL DB_queryNext(DB_HDL hdl, DB_ENTRY entry, DB_DATA * pData)
{
	DB_MDBOFFSET	mdb = 0L;
	USHORT *		pD = pData;
	st_DBQUERYCTL * pCtl = &DB_qctl[hdl];
	
	FAT_fseek(pCtl->idxfile, pCtl->idx + (entry<<pCtl->step),SEEK_HEAD);
	FAT_fread(pCtl->idxfile, (unsigned short *)&mdb, 2);
					
	/* Reached top / bottom ? */
	if( mdb == 0 ) return FALSE;		
	
	/* Locate the record. */
	FAT_fseek(pCtl->dbfile, mdb, SEEK_HEAD);
	
	if(pD)
	{
		*(USHORT*)pD++ = mdb>>16;
		*(USHORT*)pD++ = mdb&0xffff;
	}
	
	return( DB__getRecord(pCtl->dbfile, pD) );	
}


#pragma CODE_SECTION(DB_queryClose, ".db_code")
/// 
/// Function closes the specified database query operation and
///	releases corresponding control data object.
///
/// @param hdl
///			DB query handle.
/// @return
///			TRUE if handle successfully closed, otherwise FALSE.
///
BOOL DB_queryClose(DB_HDL hdl)
{
	st_DBQUERYCTL * pCtl;
	
	if(hdl == DB_INVALID_HDL ) 	return FALSE;
	pCtl = &DB_qctl[hdl];
	if(pCtl->free == TRUE) 		return TRUE;
	
	FAT_fclose(pCtl->dbfile);		
	FAT_fclose(pCtl->idxfile);		

	pCtl->free = TRUE;

	return TRUE;	
}


#pragma CODE_SECTION(_query, ".db_code")
// Function queries the specified database by the primary key. It is the
// caller's responsibility to maintain the id integrity.
//
// @param id
//			DB ID.
// @param dbEntry
//			DB data entry.
// @param pData
//			DB record data buffer.
// @param hdl
//			DB query handle.
// @return
// 		Valid DB handle if successful, otherwise DB_INVALID_HDL.
//
static DB_HDL _query(DB_ID id, DB_ENTRY dbEntry, DB_DATA * pData, DB_HDL hdl)
{
	DB_MDBOFFSET	mdb;
	USHORT *		pD = (USHORT*)pData;
	unsigned short	entryNum;
	unsigned short	ii;
	unsigned long	signature;
	st_DBQUERYCTL * pCtl;
	st_DBINFO *		pInfo;

	pCtl 		= &DB_qctl[hdl];
	pInfo 		= &DB_qinfo[hdl];
		
	/* Default to SAI entry which takes 64 bits. */
	pCtl->step = 2;

	
	/* Change to corresponding root DB directory. */
	if(DB__cdDBdir(DB__name(DB__rootID(id), MDB)) == FALSE) 
	{	
		pCtl->free = TRUE;		
		return DB_INVALID_HDL;
	}

	
	/* Open SAI file. */
	pCtl->idxfile = FAT_fopen(DB__name(id, SAI), rb);

	/* Check SAI file signature for safe. */
	FAT_fread(pCtl->idxfile, (unsigned short *)&signature, 2);

	if( signature != DB_SAI_SIGNATURE ) 
	{
		/* Invalid field access. */
		pCtl->free = TRUE;
		FAT_fclose(pCtl->idxfile);
		return DB_INVALID_HDL;
	}
	

	/* Check if dbEntry is valid. */
	FAT_fseek(pCtl->idxfile, DB_SAIENTRYNUMOFFSET, SEEK_HEAD);
	FAT_fread(pCtl->idxfile, &entryNum, 1);
	pInfo->numOfSAIent = entryNum;
	if((long)entryNum <= (long)dbEntry)
	{
		/* Invalid entry. */
		pCtl->free = TRUE;
		FAT_fclose(pCtl->idxfile);
		return DB_INVALID_HDL;
	}


	/* Add signature entry offset and remember current position. */
	pCtl->idx = (long)DB_SAIFIRSTENTRY<<2;

	/* Read back the entry pointer. */
	FAT_fseek(pCtl->idxfile, (long)(dbEntry + DB_SAIFIRSTENTRY)<<2, SEEK_HEAD);
	FAT_fread(pCtl->idxfile, (unsigned short *)&mdb, 2);

	/* Read back the pai pointer. */
	FAT_fread(pCtl->idxfile, (unsigned short *)&pCtl->pai, 2);
	
	if( mdb == 0) 
	{		
		/* Empty DB. */
		pCtl->free = TRUE;
		FAT_fclose(pCtl->idxfile);
		return DB_INVALID_HDL;
	}

	/* Open MDB file. */
	pCtl->dbfile = FAT_fopen(DB__name(id, MDB), rb);
		
	/* Locate the record. */
	FAT_fseek(pCtl->dbfile, mdb, SEEK_HEAD);
	
	if(pD)
	{
		*(USHORT*)pD++ = mdb>>16;
		*(USHORT*)pD++ = mdb&0xffff;
	}
	
	/* Fetch record. */
	if( DB__getRecord(pCtl->dbfile, pD) == FALSE ) 
	{		
		/* No record available. */
		pCtl->free = TRUE;
		FAT_fclose(pCtl->idxfile);
		FAT_fclose(pCtl->dbfile);
		return DB_INVALID_HDL;
	}

	return hdl;
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
