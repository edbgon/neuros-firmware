/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages hard disk power save mode.
///
/// <B>REVISION</B>
/// @li 10/16/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/29/2004 M.GAO	<br>
///		Adjust power on settling time.
/// @li 02/17/2004 M.GAO	<br>
///		Priority-ceiling support on disk access.
/// @li 03/05/2004 M.GAO	<br>
///		Added delayed HDD power control.
/// @li 03/22/2004 M.GAO	<br>
///		60GB HDD needs more time to stable out after power up.
///	@li 04/08/2004 M.GAO	<br>
///		Added delay after shutting down to prevent immediate powerup.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../timer/timer.h"
#include "hdd.h"
#include "hdd_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
//#pragma CODE_SECTION(HDD__setPowerMode, ".hdd_code")
#pragma CODE_SECTION(HDD__setPowerMode, ".sram0_resident")
/// 
/// Function sets the HD device to different power mode with time-out 
/// parameter in seconds. If seconds < 5 OR is NULL it will be automatically 
/// set to 109 min.
/// 
/// @param mode
///			HDD power mode.
/// @param seconds
///       	Idle time control.
///
void HDD__setPowerMode( HDD_POWERMODE mode, unsigned short seconds )
{
	int 			pri;
		
	HDD_lock(&pri, 0);
	
	if(HDD_POWERON == mode)
	{
		switch(SYS_bkpkType())
		{
			// power up USB1.0
			case BKPK_HDD10:
				GPIOSR |= (0x0008);			
				break;

			// power up USB2.0, 1.8 and 2.5
			case BKPK_HDD20:		
				HDD_REGSEL |= (HDD_MASK_POWER + HDD_MASK_ACTIVE);			
				break;
		}
		
		SYS_delayMicrosecond( 5000 );
		
		//for reset
		//HDD_REGSEL &= 0xFFEF; // negate RESET-
		//SYS_delayMicrosecond( 50 );
		//HDD_REGSEL |= 0x0010; // assert RESET- for minimum 25 usec
		//SYS_delayMicrosecond( 500 );
		
		Hdd.flag = 0;
	}
	else if(!(Hdd.flag&HF_HDDPOWEROFF))
	{
		/* Wait for HD device ready */
		if(HDD__waitReady() == TRUE)
		{
			if(HDD_SOFTRESET == mode)
			{
				HDD__writeReg(HDD_REG__DEVICE_CTRL, 0x0E );
				SYS_delayMicrosecond(10);
				HDD__writeReg(HDD_REG__DEVICE_CTRL, 0x0A );
				Hdd.flag &= ~HF_HDDSLEPT;
			}
			else if(HDD_POWEROFF == mode)
			{
				// do soft reset or standby or standby immediate or sleep
				/* LBA mode, master device */
				//HDD__writeReg( HDD_REG__DEVICE_HEAD, 0xE0 ); 
				//HDD__writeReg( HDD_REG__COMMAND, HDD_CMD__STANDBY_IMMEDIATE );
				DISCONNECT_HDD_POWER();
			}
			else
			{			
				/* LBA mode, master device */
				HDD__writeReg( HDD_REG__DEVICE_HEAD, 0xE0 ); 
				
				switch ( mode ) 
				{
					case HDD_IDLE:
						HDD__writeReg( HDD_REG__SEC_COUNT, seconds );
						HDD__writeReg( HDD_REG__COMMAND, HDD_CMD__IDLE );
						break;
			
					case HDD_IDLE_IMMEDIATE:
						HDD__writeReg( HDD_REG__COMMAND, HDD_CMD__IDLE_IMMEDIATE );
						break;
			
					case HDD_STANDBY:
						HDD__writeReg( HDD_REG__SEC_COUNT, (short) seconds );
						HDD__writeReg( HDD_REG__COMMAND, HDD_CMD__STANDBY );
						break;
			
					case HDD_STANDBY_IMMEDIATE:
						HDD__writeReg( HDD_REG__COMMAND, HDD_CMD__STANDBY_IMMEDIATE );
						break;
			
					case HDD_SLEEP:
						HDD__writeReg( HDD_REG__COMMAND, HDD_CMD__SLEEP );
						Hdd.flag |= HF_HDDSLEPT;			
						break;
					case HDD_NOT_IDLE:
					default:
						break;
				}
			}
		}
	}
		
	HDD_unlock(pri, 0);
}


//#pragma CODE_SECTION(HDD__shutdown, ".hdd_code")
#pragma CODE_SECTION(HDD__shutdown, ".sram0_resident")
///
/// Function disconnects HDD power.
///
void HDD__shutdown(void)
{
	int pri;
	HDD_lock(&pri, 0);
	
	if(Hdd.flag & HF_HDDPOWEROFF_PENDING)
	{
		// wait until the Command Complete status is returned.
		HDD__waitReady();
		HDD__writeReg( HDD_REG__DEVICE_HEAD, 0xE0 ); 
		HDD__writeReg( HDD_REG__COMMAND, HDD_CMD__STANDBY_IMMEDIATE );

		HDD__waitReady();
		HDD_POWER_OFF();
					
		Hdd.flag |= HF_HDDPOWEROFF;
		Hdd.flag &= ~HF_HDDPOWEROFF_PENDING;
	}
	
	HDD_unlock(pri, 0);
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
