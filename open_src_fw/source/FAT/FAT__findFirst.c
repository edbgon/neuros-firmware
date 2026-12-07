/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to find the first entry under current directory.
///
/// <B>REVISION</B>
/// @li 10/14/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "fat.h"
#include "fat_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
extern st_FATFIND 		FATfindObj[];
extern st_FATDIRENT 	FATentryObj[];
extern st_FATDIRSEARCH 	FATcontrolObj[];

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(FAT__findFirst, ".fat_code")
///
/// Function finds the first valid dir/file under given directory. 
///
/// @param pName
///			name of dir/file to be found, if NULL, find all.
/// @param pInfo
///			dir/file info buffer.
/// @parem pDir
///			working directory.
/// @return
///			find handle that can be used by findnext(...), -1 otherwise.
///
long FAT__findFirst(const char * pName, st_FATFILEINFO * pInfo, st_CURWORKDIR * pDir)
{
	long				handle = 0;
	st_FATDIRSEARCH	*	pCtl;
	st_FATDIRENT	* 	pEnt;
	ENT_TYPE			ent;
	
	while(handle < MAX_CONCURRENT_FIND)
	{
		if( FATfindObj[handle]._pCtl == NULL) break;		
		handle++;
	}
	if(handle >= MAX_CONCURRENT_FIND) SYS_die(FAT__FINDFIRST);
	
	pCtl =
	FATfindObj[handle]._pCtl = &FATcontrolObj[handle];
	pEnt =
	FATfindObj[handle]._pEnt = &FATentryObj[handle];
	
	pEnt->sname = (char *)pEnt->lname;
	pEnt->ext 	= (char *)pEnt->lname+9;
	
	FAT__getFrstDirEnt( pCtl, pEnt, pDir );
					
	// By now, first valid entry found. 
	if(pName == NULL)
	{
		// Act as wildcard '*.*', return whatever was found. 			
		// Search till the valid file info found.
		while(1)
		{
			ent = pEnt->ent;
			if(ent == ENT_FREE)	break;

			if( (ent == ENT_DIR)||(ent == ENT_FILE)||(ent== ENT_LFN) )
			{
				FAT__getFinfo(pInfo, pCtl, pEnt);
				ent = pEnt->ent;	
				
				if( (ent == ENT_FILE)||(ent == ENT_DIR) ) return handle;
			}

			//  Locate next entry. 
			if(FAT__getNxtDirEnt(pCtl, pEnt) == FALSE )	break;
		}
	}

	else
	{
		// Search till the valid file info found.
		while(1)
		{
			ent = pEnt->ent;
			if(ent == ENT_FREE)	break;

			if( (ent == ENT_DIR)||(ent == ENT_FILE)||(ent== ENT_LFN) )
			{
				FAT__getFinfo(pInfo, pCtl, pEnt);
				ent = pEnt->ent;	
				
				if( (ent == ENT_FILE)||(ent == ENT_DIR) ) 
				{
					if(FAT__strcmp(pName, (const char*)pInfo->lname) == 0) return handle;
				}
			}

			//  Locate next entry. 
			if(FAT__getNxtDirEnt(pCtl, pEnt) == FALSE )	break;
		}
	}

	FAT__findClose(handle);	
	return -1L;
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
