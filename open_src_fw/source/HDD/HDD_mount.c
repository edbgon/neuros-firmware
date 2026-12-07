/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to mount hard drive.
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
#pragma CODE_SECTION(HDD_mount, ".hddinit_code")
///
/// Function initializes the hard disk interface.
///
/// @return
///				number of data sectors.
///
unsigned long HDD_mount( void )
{
	// bobris: contents may change below the sector cache.
	DCACHE_invalidate(DCACHE_HDD);
	// Turn on the power of HDD.
	HDD__setPowerMode(HDD_POWERON, 0);
		
	// when pass in FALSE to HDD_format, it will just return a max address
	// it does NOT format hdd.
	return HDD__format( FALSE );
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
