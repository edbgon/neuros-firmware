/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to find next available directory or file under current
/// workding directory.
///
/// <B>REVISION</B>
/// @li 10/13/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "fat.h"
#include "fat_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(FAT__findNext, ".fat_code")
/// 
/// Function finds next available directory or file under current workding
/// directory.
/// @param handle
///			FAT find handle.
/// @param pInfo
///			Dir/file info buffer.
/// @return
///			TRUE if dir/file found, otherwise FALSE.
///
BOOL FAT__findNext(long handle, st_FATFILEINFO * pInfo )
{
	st_FATDIRSEARCH * 	pCtl = FATfindObj[handle]._pCtl;
	st_FATDIRENT *		pEnt = FATfindObj[handle]._pEnt;
	ENT_TYPE			ent;
	
	if(handle < 0) return FALSE;

	while(1)
	{
		//  Locate next entry. 
		if(FAT__getNxtDirEnt(pCtl, pEnt) == FALSE )	break;
		
		ent = pEnt->ent;
		if(ent == ENT_FREE)	break;

		if( (ent == ENT_DIR)||(ent == ENT_FILE)||(ent== ENT_LFN) )
		{
			FAT__getFinfo(pInfo, pCtl, pEnt);
			ent = pEnt->ent;	
				
			if( (ent == ENT_FILE)||(ent == ENT_DIR) ) return TRUE;
		}		
	}
	
	return FALSE;	
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
