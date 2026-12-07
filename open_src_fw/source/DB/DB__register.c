/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to register database.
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
#define RETURN_ERROR	{FAT_fclose(file);return DB_INVALID_ID;}

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/

#pragma CODE_SECTION (DB__register, ".dbinit_code")
///
/// Function registers the specified DB to system. This is a recursive function.
///
/// @param name
///			DB header file name.
/// @param parent
///			Owner node ID.
/// @param prev
///			Previous sibling node ID.
/// @return
///			Registered ID if successful, otherwise DB_INVALID_ID.
///
DB_ID DB__register(const DB_FNAME name, st_DBIDNODE * parent, st_DBIDNODE * prev )
{
	File *				file;	
	st_DBHEADER			header;
	DB_ID				id, tmpid;
	st_DBIDNODE *		prevnode;
	char				tmpname[DB_MAXLFN];
	char *				pC;
	unsigned short		tmp;
	
#ifdef DB_REGIST2SRAM
	unsigned long		pBuf[64]; // support up to 16 children per DB.
	unsigned long *		pp;
	unsigned long		dname;
#else
	DB_FNAME			dname;
	unsigned long *		pp;	
#endif
	unsigned short		ii;
	unsigned long		signature;


	if( (file = FAT_fopen(name, rb)) == NULL ) return DB_INVALID_ID;

	/* Check header file signature. */
	if( FAT_fread(file, (unsigned short *)&header, sizeof(st_DBHEADER)) 
			!= sizeof(st_DBHEADER) ) 	RETURN_ERROR;

	/* Seek to fetch signature. */
	FAT_fseek(file, header.len - 2, SEEK_HEAD);
	FAT_fread(file, (unsigned short *)&signature, 2);
	if( signature != DB_HEADER_SIGNATURE ) RETURN_ERROR;


	/* Register database and all its children if any, build the ID tree. */
#ifdef DB_REGIST2SRAM

	/* Allocate header file name buffer. */
	ii = strlen(name);	
	dname = GEN_malloc( ii + 1 );	
	GEN_wrSRAM(dname, (unsigned short *)name, ii+1);	
	
	/* Register database ID. */
	id = DB_idtree.node[DB_idtree.counter].id = DB_idtree.counter;	
	DB_assert (id < DB_MAX_ID, DB__REGISTER);
	
	/* Register this id. */
	DB_registration[id].fname = dname;
	DB_registration[id].len = ii;

#else	
	/* Allocate header file name buffer. */
	dname = (DB_FNAME)malloc( strlen(name) + 1 );	
	strcpy((char *)dname, (char *)name);

	/* Register database ID. */
	id = DB_idtree.node[DB_idtree.counter].id = DB_idtree.counter;

	/* Register this id. */
	DB_registration[id].fname = dname;
	DB_registration[id].len = strlen(dname);
#endif

	DB_idtree.counter++;

	/* Always put the newly-registered at last. */
	DB_idtree.node[id].next = NULL;
	
	/* Only register root database here. */
	DB_idtree.node[id].parent = parent;

	/* Set up previous sibling. */
	DB_idtree.node[id].prev = prev;

	if( prev ) prev->next = &DB_idtree.node[id];

	/* Set up child default to NULL. */
	DB_idtree.node[id].child = NULL;
	
	
	/* Check to see if children available. */
	if(header.numOfKeys > 1 )
	{	
		/* First child. */
		DB_idtree.node[id].child = &DB_idtree.node[id+1];
		
		/* First child will always be a virtual DB. */
		DB_registration[id+1].fname = NULL;

		DB_registration[id+1].len = 0;

		DB_idtree.node[id+1].id = id+1;

		DB_idtree.counter++;

		/* Always put the newly-registered at last. */
		DB_idtree.node[id+1].next = NULL;
		
		/* Only register root database here. */
		DB_idtree.node[id+1].parent = &DB_idtree.node[id];

		/* Set up previous sibling. */
		DB_idtree.node[id+1].prev = NULL;

		/* Set up child default to NULL. */
		DB_idtree.node[id+1].child = NULL;				
		
		/* Points to first child. */
		prevnode = &DB_idtree.node[id+1];;
		
		/* Allocate memory to read back file name pointers. */
		ii = (header.numOfKeys+1)<<1;

#ifdef DB_REGIST2SRAM
		pp = pBuf;
#else
		if ( (pp = (unsigned long *)malloc( ii * sizeof(unsigned long))) 
				== NULL ) RETURN_ERROR;
#endif

		ii <<= 1;

		FAT_fseek(file, sizeof(st_DBHEADER), SEEK_HEAD);
		if( FAT_fread(file, (unsigned short *)pp, ii ) != ii ) RETURN_ERROR;

		/* Skip database name, database parent file name and first child. */
		pp += 5; 
		
		/* Register all its children if any. */
		for( ii = 0; ii < header.numOfKeys - 1; ii++ )
		{
			pC = tmpname;

			FAT_fseek(file, *pp, SEEK_HEAD);

			while(1)
			{
				FAT_fread(file, &tmp, 1);

				/* little endian PC data. */
				*pC++ = tmp >> 8;
				
				*pC++ = tmp & 0x00FF;
				
				if( (tmp & 0x00FF) == 0 ) break;
				
				// Error handling.
				if(pC - tmpname > DB_MAXLFN) RETURN_ERROR;
			}
			
			tmpid = DB__register(tmpname, &DB_idtree.node[id], prevnode); 

			if( tmpid == DB_INVALID_ID )
			{ 
				RETURN_ERROR;
			}
			else
			{
				prevnode = &DB_idtree.node[tmpid];
				/* Points to next key file name. */
				pp += 2;
			}
		}
	}	

	/* Close DB header file before return. */
	FAT_fclose(file);

	/* Write ID back to header file. */
#if 0
	file = FAT_fopen(name, r_b);
	FAT_fseek(file, DB_ID_OFFSET, SEEK_HEAD);
	FAT_fwrite(file, &id, 1);
	FAT_fclose(file);
#endif

	return id;
}



/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
