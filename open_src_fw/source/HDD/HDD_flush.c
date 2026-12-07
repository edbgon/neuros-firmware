/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to flush hard disk interface.
///
/// <B>REVISION</B>
/// @li 10/16/2003 M.GAO	<br>
///     Initial creation.
/// @li 02/01/2004 M.GAO	<br>
///		Only need to flush when HDD was powered on.
/// @li 02/17/2004 M.GAO	<br>
///		Priority-ceiling support on disk access.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "hdd.h"
#include "hdd_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(HDD_flush, ".hdd_code")
/// 
/// Function flushes the hard disk and makes all change final.
/// 
/// @return
///			TRUE if successfully flushed, otherwise FALSE.
///
BOOL HDD_flush( void )
{
	BOOL ret;
	int  pri;
	
	HDD_lock(&pri, 0);
	ret= HDD__flush();
	HDD_unlock(pri, 0);
	
	return ret;
}


#pragma CODE_SECTION(HDD__flush, ".hdd_code")
///
/// Function flushes hard disk.
///
BOOL HDD__flush( void )
{
	if(Hdd.flag&HF_HDDPOWEROFF) return TRUE;
	
	if( HDD__waitReady() == FALSE) return FALSE;

	/* LBA mode, master device */
	HDD__writeReg( HDD_REG__DEVICE_HEAD, 0xE0 ); 

	/* standby immediate */
	HDD__writeReg( HDD_REG__COMMAND, HDD_CMD__STANDBY_IMMEDIATE );


	// wait until busy signal is cleared
	while ( HDD__readReg( HDD_REG__STATUS ) & HDD_MASK__STATUS_BIT_BSY );

	if ( HDD__regBitTest( HDD_REG__STATUS, HDD_MASK__STATUS_BIT_ERR ) ) return (FALSE);
	
	return TRUE;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
