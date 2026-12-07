/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to format the entire hard drive.
///
/// <B>REVISION</B>
/// @li 10/08/2003 M.GAO	<br>
///     Initial creation.
/// @li 03/25/2004 M.GAO	<br>
///		Reports error only when HDD low-level format failed.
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
#pragma CODE_SECTION(HDD_format, ".hddinit_code")
///
/// Function will low level format the hard disk. 
///
/// @return
///				number of data sectors.
///
unsigned long HDD_format( void )
{
	unsigned long ret;

	// bobris: contents change below the sector cache.
	DCACHE_invalidate(DCACHE_HDD);
	ret = HDD__format(TRUE);
	DCACHE_invalidate(DCACHE_HDD);
	return ret;
}


#pragma CODE_SECTION(HDD__format, ".hddinit_code")
///
/// Function initializes HDD.
/// @param lowLevel
///			if true, it will perform low level format, takes 15 minute to 
///         formate 10G. If false, it does nothing, only return the max address.
///
ULONG HDD__format( BOOL lowLevel )
{
	Hdd.flag = 0;
	
	// Disable device interrupt.
	if( HDD__waitReady() == FALSE) return 0L;
	
	HDD__writeReg(HDD_REG__DEVICE_CTRL, 0x0A );

	if( HDD__waitReady() == FALSE) return 0L;

	/* Initialize global controls. */

	if ( lowLevel == TRUE ) 
	{   // hdd low level format, takes 15 mins for 10G hard disk
	
		// must do security prepare command before format unit
		HDD__writeReg( HDD_REG__COMMAND, HDD_CMD__SECURITY_ERASE_PREPARE );

		// wait until busy signal is cleared
		while ( HDD__readReg( HDD_REG__STATUS ) & HDD_MASK__STATUS_BIT_BSY );

		/* Low-level format HDD device. It will take about 16 minutes */
		HDD__writeReg( HDD_REG__FEATURE, 0x11 );
		HDD__writeReg( HDD_REG__COMMAND, HDD_CMD__FORMAT_UNIT );

		// wait until busy signal is cleared
		while ( HDD__readReg( HDD_REG__STATUS ) & HDD_MASK__STATUS_BIT_BSY );
	
		if ( HDD__regBitTest( HDD_REG__STATUS, HDD_MASK__STATUS_BIT_ERR ) ) SYS_die(HDD__FORMAT);
	}

	HDD__writeReg( HDD_REG__DEVICE_HEAD, 0xE0 ); /* LBA mode, master device */

	// get native max address
	HDD__writeReg( HDD_REG__COMMAND, HDD_CMD__READ_NATIVE_MAX_ADDR );

	// wait until busy signal is cleared
	while ( HDD__readReg( HDD_REG__STATUS ) & HDD_MASK__STATUS_BIT_BSY );

	/* Get the native max LBA */
	Hdd.nativeMaxAddr  = ( (unsigned long)HDD__readReg( HDD_REG__SEC_NUMBER )	& 0x000000FF );
	Hdd.nativeMaxAddr |= ( (unsigned long)HDD__readReg( HDD_REG__CYLINDER_LOW )	& 0x000000FF ) <<  8;
	Hdd.nativeMaxAddr |= ( (unsigned long)HDD__readReg( HDD_REG__CYLINDER_HIGH )& 0x000000FF ) << 16;
	Hdd.nativeMaxAddr |= ( (unsigned long)HDD__readReg( HDD_REG__DEVICE_HEAD )	& 0x0000000F ) << 24;
	
	HDD__writeLBA( Hdd.nativeMaxAddr );

	// MAX address will be preserved by POR and hard reset.
	HDD__writeReg( HDD_REG__SEC_COUNT, 1 );

	HDD__writeReg( HDD_REG__COMMAND, HDD_CMD__SET_MAX_ADDR );


	// wait until busy signal is cleared
	while ( HDD__readReg( HDD_REG__STATUS ) & HDD_MASK__STATUS_BIT_BSY );

	// suppose HD's capacity is bigger than 1G
	if(Hdd.nativeMaxAddr < 0x200000) return 0L;

	return Hdd.nativeMaxAddr;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
