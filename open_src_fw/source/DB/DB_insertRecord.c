/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to insert a record to given DB.
///
/// <B>REVISION</B>
/// @li 10/23/2003 M.GAO	<br>
///     Initial creation.
/// @li 03/23/2004 M.GAO	<br>
///		Do not process children when inserting. (KNOWN PROBLEM).
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "db.h"
#include "db_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
#define DB_MAXDBNODES		8			/* Maximum children nodes per DB. */

static st_DBDINODE * _copyTree(st_DBDINODE *, const st_DBIDNODE *);
static const DB_DATA * _formDataTree(st_DBDINODE *, const DB_DATA *);
static BOOL _insert2child(st_DBDINODE *);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(DB_insertRecord, ".db_code")
/// 
/// Function inserts a record to specified root database.
///
/// @param id
///			Root DB ID.
/// @param pData 
///     	points to a depth-first node data address array.
/// @return
///			TRUE if record successfully inserted, otherwise FALSE.
///
BOOL DB_insertRecord(DB_ID id, const DB_DATA * pData)
{
	st_DBINFO		info;
	st_DBDINODE *	node;					/* DB insertion node. */
	st_DBDINODE		ditree[DB_MAXDBNODES];	/* DB insertion tree  */
	DB_ENTRY		entry;
	DB_PAIOFFSET	pai;
	DB_MDBOFFSET	mdb;
	File *			dbfile;

	/* Check DB attributes for safe. */
	if( DB__info(id, &info) == FALSE ) return FALSE;
	if( !(info.attribute & DB_ROOT) ) 
	{
		/* Insertion can only be applied to root DB. */
		return FALSE;		
	}


	/* Initialize root node. */
	ditree[0].parent =
	ditree[0].prev = NULL;
	
	/* Copy DB node tree over. */
	_copyTree(ditree, &DB_idtree.node[id]);


	/* Form DB insertion data tree. */
	_formDataTree(ditree, pData);


	/* First to check if record already exists. */
	if( DB__recordPosition(id, &entry, *(unsigned short **)pData, FALSE) == TRUE ) 
	{		
		/* Record already exists, error. */
		return FALSE;
	}


	/* Always append to the end of MDB file. Let's check MDB file size. */
	dbfile = FAT_fopen(DB__name(id, MDB), rb);
	mdb = dbfile->size;
	FAT_fclose(dbfile);


	/* Insert record to root SAI. */
	pai = 0L;

	/* Add entry to SAI file. */
	DB__addSAIentry(id, entry, mdb, pai);

	
	/* Set up parent MDB offset. */
	ditree[0].mdb = mdb;


	/* Update all related children database. */
	if( info.numOfKeys > 1) 
	{
		/* Children available, let's do it. */	
		node = ditree[0].child;
		
		while(node->next)
		{
			_insert2child(node->next);
			node = node->next;
		}
	}


	/* Finally, write root DB data. */

	dbfile = FAT_fopen(DB__name(id, MDB), ab);
	FAT_fwrite(dbfile, (unsigned short *)ditree[0].data, ditree[0].len);
	FAT_fclose(dbfile);
	
	return TRUE;	
}

#pragma CODE_SECTION(_copyTree, ".db_code") 
// Function copies tree structure over without touching the data.
static st_DBDINODE * _copyTree(st_DBDINODE * pDstTree, const st_DBIDNODE * pSrcTree)
{
	st_DBDINODE * next = pDstTree + 1;

	pDstTree->id = pSrcTree->id;

	/* Check if children present. */
	if ( pSrcTree->child ) 
	{
		pDstTree->child = next;
		next->parent = pDstTree;
		next->prev = NULL;
		next = _copyTree(next, pSrcTree->child );
	}
	else pDstTree->child = NULL;


#if 0	/* Following code will eat up memory very quickly. */

	/* Check if next node present. */
	if ( pSrcTree->next ) 
	{
		pDstTree->next = next;
		next->prev = pDstTree;
		next->parent = pDstTree->parent;
		next = _copyTree(next, pSrcTree->next );
	}
	else pDstTree->next = NULL;

#else	/* Alternative to save memory. */

	/* Check if next node present. */
	while ( pSrcTree->next ) 
	{
		pDstTree->next = next;
		next->prev = pDstTree;
		next->parent = pDstTree->parent;

		pDstTree = next;

		next++;
		pSrcTree = pSrcTree->next;

		/* Do NOT process sub-children, KNOWN PROBLEM.
		if ( pSrcTree->child ) 
		{
			pDstTree->id = pSrcTree->id;
			pDstTree->child = next;

			next->parent = pDstTree;
			next->prev = NULL;
			next = _copyTree(next, pSrcTree->child );
		}
		else
		*/
		{
			pDstTree->id = pSrcTree->id;
			pDstTree->child = NULL;			
		}
	}

	pDstTree->next = NULL;
#endif

	return(next);
}

#pragma CODE_SECTION(_formDataTree, ".db_code")
// Function constructs an insertion data tree. 
// pData points to a depth-first node data address array.
static const DB_DATA * _formDataTree(st_DBDINODE * pTree, const DB_DATA * pData)
{
	unsigned short ** p;

	p = (unsigned short **)pData;
	
	pTree->data = *p;	
	pTree->len = DB__recordLen(*p);

	p++;

	/* First check children. */
	if ( pTree->child ) 
	{
		p = (unsigned short **)_formDataTree(pTree->child->next, p);
	}
	
	/* Check siblings. */
	while( pTree->next )
	{
		pTree = pTree->next;
		pTree->data = *p;
		pTree->len = DB__recordLen(*p);

		p++;

		if(pTree->child)
		{
			p = (unsigned short **)_formDataTree(pTree->child->next, p);
		}
	}	

	return ((const DB_DATA *)p);	
}

#pragma CODE_SECTION(_insert2child, ".db_code")
// Function inserts a record to specified child database.
static BOOL _insert2child(st_DBDINODE * node)
{
	DB_MDBOFFSET	childMdb;
	DB_ENTRY		entry;
	DB_FIELDIDX		fldidx;
	st_DBDINODE *	tmpNode;
	File *			file;

	if(node->child)
	{		
		/* Parent MDB offset value shall be set here. */

		/* First to check if record already exists. */
		if( DB__recordPosition(node->id, &entry, node->data, FALSE) == TRUE ) 
		{		
			/* Record already exists. */
			file = FAT_fopen(DB__name(node->id, SAI), rb);
			FAT_fseek(file, (long)entry<<2, SEEK_HEAD);
			FAT_fread(file, (unsigned short *)&node->mdb, 2);
			FAT_fclose(file);
		}
		else
		{
			/* Record does not exist. */
			file = FAT_fopen(DB__name(node->id, MDB), rb);
			
			/* New record always gets appended to the end of file. */
			node->mdb = file->size;
			FAT_fclose(file);
		}

		tmpNode = node->child;
		
		while(tmpNode->next)
		{		
			_insert2child(tmpNode->next);
			tmpNode = tmpNode->next;
		}

		// All its children have been processed, now to process child DB itself. 
		childMdb = DB__insert2leaf(	node->id, 
									node->parent->id,
									node->parent->mdb,
									node->parent->data,
									node->data,
									node->len,
									FALSE);

		fldidx = DB__fieldIndex(node->id);

		/* Update parent field value. */
		DB__addChildIdx(node->parent->data, fldidx, childMdb);
	}
	else
	{
		/* DB does not have any children, insert it. */
		childMdb = DB__insert2leaf(	node->id, 
									node->parent->id,
									node->parent->mdb,
									node->parent->data,
									node->data,
									node->len,
									FALSE);

		fldidx = DB__fieldIndex(node->id);
		

		/* Update parent field value. */
		DB__addChildIdx(node->parent->data, fldidx, childMdb);

		/* Check to reset parent record data length. */
		node->parent->len = DB__recordLen(node->parent->data);
	}
	
	return TRUE;	
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
