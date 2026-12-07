/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to unmount hard disk interface.
///
/// <B>REVISION</B>
/// @li 10/08/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "hdd.h"
#include "hdd_assert.h"
#include "../DCACHE/dcache.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(HDD_unmount, ".hddinit_code")
/// 
/// Function unmounts hard disk and releases memory allocated to hard disk.
/// 
/// @return
///			TRUE if successfully unmounted, otherwise FALSE.
///
BOOL HDD_unmount( void )
{
	// bobris: contents may change below the sector cache.
	DCACHE_invalidate(DCACHE_HDD);
	HDD__flush();	
	HDD__setPowerMode(HDD_POWEROFF, 0);
	return( TRUE );
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
