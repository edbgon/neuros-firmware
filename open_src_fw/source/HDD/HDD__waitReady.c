/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to wait for HDD ready signal.
///
/// <B>REVISION</B>
/// @li 11/01/2003 M.GAO	<br>
///     Initial creation.
/// @li 04/08/2004 M.GAO	<br>
///		Increased waiting time before error report.
/// @li 04/23/2004 M.GAO	<br>
///		Reset interface to retry before bailing.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "hdd.h"
#include "hdd_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(HDD__waitReady, ".hdd_code")
/// 
/// Function check HD device 'Alterate Status' register bit BSY and bit RDY.
/// If BSY = 0 and RDY = 1, and DRQ = 0 then the device is ready to accept new command,
/// return true.
/// 
/// @return
///			TRUE if ready, otherwise FALSE.
///
BOOL HDD__waitReady( void )
{
	int 			status;
	long			timeout = 0L;
	unsigned short 	retry = 2;
	unsigned short	spin = HDD_FAST_POLLS;	// bobris: poll quickly first
	
	while(1)
	{
		/*
		 * Wait till 
		 * 1) NOT busy,
		 * 2) Ready,
		 * 3) NOT data request.
		 * To prevent system deadlock, a counter is added here.
		 */
		while(timeout < 100000)
		{
			status = HDD__readReg( HDD_REG__STATUS );
			
			if ( 	(!(status & HDD_MASK__STATUS_BIT_BSY)) &&
					(status & HDD_MASK__STATUS_BIT_RDY) &&
					(!(status & HDD_MASK__STATUS_BIT_DRQ))
				) 	
				
				return TRUE;
			
			// bobris: a fast drive is ready within a few polls; only sleeps
			// count towards the (unchanged) 10 s limit.
			else if(spin) spin--;
			else
			{
				SYS_delayMicrosecond(100);
				timeout++;
			}
		}
		
		if (0 == retry) break;
		else 
		{
			HDD__writeReg(HDD_REG__DEVICE_CTRL, 0x0E );
			SYS_delayMicrosecond(5000);
			HDD__writeReg(HDD_REG__DEVICE_CTRL, 0x0A );
			retry--;		
		}
	}
		
	// error happens
//	HDD_assert( FALSE, HDD_WAITREADY );
	
	// Report ERROR to caller.
	return FALSE;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
