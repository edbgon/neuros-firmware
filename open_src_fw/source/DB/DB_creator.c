/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to create the default empty DB files.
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
static BOOL _genFile		( ULONG, const char *);
static BOOL _createDB		( ULONG, const char *, BOOL);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
extern void AUDIO_MDB_INIT_TABLE	( void );
extern void PCAUDIO_MDB_INIT_TABLE	( void );
extern void UNIDHISI_MDB_INIT_TABLE	( void );
extern void IDEDHISI_MDB_INIT_TABLE	( void );
extern void FAILHISI_MDB_INIT_TABLE	( void );

/*-- FUNCTIONS --------------------------------------------------------------*/

#pragma CODE_SECTION (DB_creator, ".dbinit_code")
///
/// Function checks to create all default device database. 
/// 
/// @param force2create
///				TRUE to force to create all DB files, FALSE to only create as 
///				needed.
/// @return
///				TRUE if successfully created, otherwise FALSE. 				
////

BOOL DB_creator( BOOL force2create )
{
	BOOL 	ret = TRUE;
	
	FAT_cd(strDISKD);
	if( FAT_cd(strDBDIR) == FALSE )
	{		
		if( FAT_mkdir(strDBDIR) == FALSE) 	return FALSE;
		if( FAT_cd(strDBDIR) == FALSE ) 	return FALSE;
	}
	
	/* Check to create audio DB. */
	ret = _createDB((ULONG)AUDIO_MDB_INIT_TABLE, strAUDIO, force2create);
	
	/* Check to create PC audio DB. */
	if( ret == TRUE )
	{		
		ret = _createDB((ULONG)PCAUDIO_MDB_INIT_TABLE, strPCAUDIO, force2create);
	}

	/* bobris (as in 2.28): the HiSi databases are not created any more. */

	return ret;
}


#pragma CODE_SECTION (_createDB, ".dbinit_code")
// Function creates the default database.
static BOOL _createDB( 	ULONG 			dptr,
						const char * 	name,
						BOOL			force2create  ) 
{
	ULONG		addr;
	int 		ii;
	int 		numOfDB;
	char  		dir[22]; // hard-coded to save stack.
	char 		fname[22];
	char *		pC;
	File * 		file;
	
	/* Form DB directory. */
	ii = strlen(name) - 4; // strip out the extension.
	memcpy(dir, name, ii);
	dir[ii] = 0;
	
	if( FAT_cd(dir) == FALSE )
	{
		if( FAT_mkdir(dir) == FALSE) return FALSE;		
		if( FAT_cd(dir) == FALSE ) return FALSE;
	}

	file = FAT_fopen(name, rb);
	if( (file == NULL) || ( force2create == TRUE ) ) 
	{	
		if(file) FAT_fclose(file);
		
		/* Skip reserved data. */
		dptr++; 
		
		GEN_rdSRAM(dptr++, (USHORT*)&numOfDB, 1);
		while(numOfDB--)
		{		
			/* Fetch file name. */
			GEN_readXdata(dptr, (USHORT *)&addr, 2);
			dptr += 2;
			
			/* Packed file name length is hardcoded to 10. !!! */
			GEN_readXdata(addr, (USHORT *)fname, 10);		
			
			/* unpack string. */
			GEN_strUnpack((UINT16 *)fname, 10);
		
			/* Generate mdb file. */
			if(_genFile(dptr, fname) == FALSE) return FALSE;
			
			dptr += 4;			
			
			/* Generate sai file. */
			ii = strlen(fname);
			pC = fname+ii-1;
			*pC-- = 'i';
			*pC-- = 'a';
			*pC   = 's';
			
			if(_genFile(dptr, fname) == FALSE) return FALSE;			
			dptr += 4;			
			
			/* Generate pai file. */
			*pC   = 'p';
			
			if(_genFile(dptr, fname) == FALSE) return FALSE;			
			dptr += 4;			
		}
	}
	
	if(file) FAT_fclose(file);
	
	/* Restore to DB directory. */
	FAT_cd(strDOTDOT);
	
	return TRUE;
}


#pragma CODE_SECTION (_genFile, ".dbinit_code")
// Function creates file and loads data from program space.
static BOOL _genFile( ULONG dptr, const char * name)
{
	BOOL			ret = TRUE;
	File *			file;
	unsigned short	buf[360];
	ULONG			addr;
	int				len;

	/* Get data address. */
	GEN_readXdata(dptr, (USHORT *)&addr, 2);	
	if(addr == 0) return TRUE;
		
	dptr += 3;
		
	/* Get data length. */
	GEN_readXdata(dptr, (USHORT *)&len, 1);
	
	DB_assert(len<360, DB_CREATOR);
			
	file = FAT_fopen(name, wb);
	if(file == NULL) return FALSE;
	
	GEN_readXdata(addr, buf, len);
	if( FAT_fwrite(file, buf, len) != len ) ret = FALSE;
	
	FAT_fclose(file);
	return ret;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
