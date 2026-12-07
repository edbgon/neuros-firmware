/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides user interface parent sleep state handle.
///
/// <B>REVISION</B>
/// @li 10/24/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/26/2004 M.GAO	<br>
///		Power up on HPLAY too when power is plugged. Power up to HiSi no matter
///		HISI button is held or clicked.
/// @li 01/29/2004 M.GAO	<br>
///		Shut down AUTO-OFF timer to prevent auto-on.
/// @li 02/08/2004 M.GAO	<br>
///		PLAY button should be responsive on press when system is powered down.
/// @li 04/30/2004 M.GAO	<br>
///		Force shutdown if battery is too low.
/// @li 07/21/2004 M.GAO	<br>
///		Enable keyboard before finally going to sleep. Added charging screen
///		support when Neuros is turned off while power cable is connected.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "ui.h"
#include "ui_assert.h"
#include "../basicboot/bootmode.h"
#include "../system/sys_main.h"
#include "../system/sys_led.h"
#include "../system/sys_clock.h"


/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
static void _shutDown(void);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_PSF_sleep, ".sleep_code")
///
/// Function serves as the parent sleep state handle. This is where system
/// gets shutdown with the power cable plugged in. When coming here,
/// only following 4 messages can possibly wake system up,
/// 1), PLAY press; 2), HiSi press; 3), USB plug; 4), Alarm fired.
/// and 5) Unplug of power cabe will completely shut down system.
/// 
/// @param msgIN
///			Input message.
/// @return
///			Next state.
///
PARENT_STATE UI_PSF_sleep( st_MSG * msgIN )
{	
	st_MSG			msgOUT;
	MSG_ID      	id = msgIN->id;     
    MSG_DATA		d1 = msgIN->d1; 
    MSG_DATA		d2 = msgIN->d2;

	if( (SYS_MSG_ID == id)&&(SSTATE_START == d1) )
	{
		// Wait till system status is stable.
		SYS_delayMicrosecond(300000);
			
		if( (!SYS_isPowerPlugged()) || (SYS_isBatDead()) ) 
		{
			LCD_power(LCD_POWER_OFF, 0);	
			SYS_onOffLEDs(ALL_LED, LED_OFF);

			// Wait till LCD stably shuts down.
			SYS_delayMicrosecond(1000000);
			_shutDown();
		}
		else
		{
			//SYS_clockSetup(CLOCK_SLEEP);
			SYS_autoffDisable();
			
			USB_cableStatusInit();
			SYS_usbEnabled();
			
	     	// Tell system to do the charge animation.
			SYS_batteryAnimation();

			// Reenble keyboard routine here.
			SYS_kbdEnabled();
		}
	}
	else if( ((KBD_MSG_ID == id)&&((KEY_PPLAY == d1)||(KEY_PLAY == d1)))||
		((SYS_MSG_ID == id)&&((SUSB_PLUG == d1)||(SSHUT_DOWN == d1))) ) 
	{
		if(TRUE == KBD_isKeyDown(KDOWN))
		{			
			SYS_reboot(BOOT_AUTOLAUNCH1);
		}
		SYS_reboot(BOOT_MAIN);			
	}
	else if( ((SYS_MSG_ID == id)&&(SSTART2RECORD == d1))||
		((SYS_MSG_ID == id)&&(SSTART2HISI == d1)) )
	{
		SYS_reboot(BOOT_HHISI);			
	}
	else if( (SYS_MSG_ID == id)&&(SPOWER_UNPLUG == d1) )
	{
		_shutDown();
	}
	else if( (SYS_MSG_ID == id)&&(SSTATE_END == d1) )
    {
		mMSG_send(sysMsgQ, SYS_MSG_ID, SPSF_NULL, DONTCARE, SYS_FOREVER);
    	return P_SLEEP;
    }
    //else if alarm here...
	return P_SLEEP;
}


//----------------------------------------------------------------------------
#pragma CODE_SECTION(_shutDown, ".sram3_resident")
// Function completely shuts down the DSP.
static void _shutDown( void )
{
	// Disable the Watch Dog Timer.
	//if( BKPK_getID() == BP_CPLD_HDD20 )
	//{
	//	RTC_Control(RTC_OFF, 0x80, 0, TRUE);
	//}
	SHUT_DOWN = 0;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
