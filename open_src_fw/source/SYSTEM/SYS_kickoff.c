/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides system kickoff function.
///
/// <B>REVISION</B>
/// @li 09/24/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/13/2004 M.GAO	<br>
/// 	BSCR affects external memory access speed, it needs
///		to be restored when CLOCKOUT is not needed.
/// @li 01/16/2004 M.GAO	<br>
///		Break the magic launch word to prevent unwanted powerup mode.
/// @li 01/26/2004 M.GAO	<br>
///		Delay sending out HiSi message after powerup sequence is done in
///		UI_parent.c.
/// @li 07/22/2004 M.GAO	<br>
///		Immediately power system down if LOCK key is engaged upon startup.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "sys_clock.h"
#include "sys_led.h"
#include "sys_main.h"
#include "rtc_inc.h" 
#include "../feature.h"
#include "../message/message.h"
#include "../fat/fat.h"
#include "../timer/timer.h"
#include "../menu/menu.h"
#include "../basicboot/bootmode.h"
#include "../ui/ui.h"
#include "../usb/usb.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
static BOOL _cpldTest(void);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
///
/// System sofware watch dog timer. Dog will be kicked by LCD refresh
/// task and this idle loop of course.
USHORT softWdt;
USHORT swWdtEnabled;

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(SYS_kickoff, ".sram0_resident")
///
/// Function kicks off the system, function is designed to only run once.
/// 
void SYS_kickoff( void )
{	
	static BOOL sysStarted = FALSE;
	
	SYS_swWdtReset();
	SYS_swWdtEnable();
	
	if(sysStarted == TRUE)
	{
	    SYS_clearBusy();
#ifdef OS_OWN
		// bobris: no IDLE 1 under the own kernel. The sound DMA block
		// interrupt did not get the CPU out of it in time: late blocks came in
		// right after IDLE 1 or as the 5 ms timer woke a sleeping task
		// up to 5 ms late (glitches, worse the more the player idles). The
		// idle task just returns, interrupts on.
		{ extern void HWI_enable(void); HWI_enable(); }
#else
	    asm( " IDLE 1"); 	    
#endif
	    return;
	}
	
	// Test hardware compatibility.
	if(FALSE == _cpldTest()) SYS_die(0);
	
	sysStarted = TRUE;

    // Kicks off the system, run system at full speed to minimize the
    // startup time. 
    SYS_clockSetup(CLOCK_STARTUP);
	SYS_createResidentTask();
		
    // Run task to initialize message system.
    TSK_setpri(&TSK_sys, 6);
    // Run task to initialize LCD.
    TSK_setpri(TSK_lcd, 3);
    
    // Initiate UI.
    TSK_setpri(TSK_uichild, 4);
   	TSK_setpri(TSK_ui, 4);   	
   	TSK_setpri(TSK_uiparent, 4);
   	
    // Enable keyboard.
    TSK_setpri(TSK_kbd, 5);

    // Wait till system setup is done.
    TSK_disable(); 
    
    // Break the magic work auto-launch.
    *(int*) 0xFFFE = ~MW_LAUNCH;	
	
    // Diagnosis mode detection.
    if( SYS_gotoDiagnosis() == TRUE )
    {
        // Power system up to diagnosis mode. 
        SYS_diagnosisMode();
        SYS_notNormalPowerup();
        
        mMSG_send(sysMsgQ, SYS_MSG_ID, SINITSTATUSBAR, DONTCARE, SYS_FOREVER);
        UI_menuBrowse(SDIAGNOSIS, DONTCARE, MENU_DIAGNOSIS);
    } 
    else if( (KBD_isKeyDown(KLOCK) == TRUE) && (FALSE == USB_isCablePlugged())
    		 && !SYS_isLockSwitchIgnored() )   
    {
    	// Tell system to do the charge animation (bobris: not when the
    	// charger is ignored; the player then just powers off again).
		if(!SYS_isChargerIgnored()) SYS_batteryAnimation();
			
		// Power system down immediately.
    	mMSG_send(sysMsgQ, SYS_MSG_ID, SFORCEOFF, DONTCARE, SYS_FOREVER);
    }
    else
    {        
        // Power system up normally. 
        SYS_notDiagnosisMode();
        
        // bobris: Xtra Gear > Bus Speed. Holding Down at power-up puts it
        // back to the 2.23 setting.
        if( (sysParam.busSpeed != 1) && (TRUE == KBD_isKeyDown(KDOWN)) )
        {
        	sysParam.busSpeed = 1;
        	SYS_saveParams();
        }
        SYS_setBusSpeed();
        mMSG_send(sysMsgQ, SYS_MSG_ID, SINITSTATUSBAR, DONTCARE, SYS_FOREVER);
        UI_menuBrowse(SENDOFMENU, DONTCARE, MENU_MAIN);

		// Enable battery monitor.
   		//TSK_setpri(TSK_battery, 4);
   	
		// Check flag that is set by bootloader to start
		// HiSi or alarm recording.
		if(*(int *)0xFFFF == PWR_HHISI)	
		{
			SYS_hisiPowerup();
		}
		else
		{
			SYS_normalPowerup();
		}	
		
		// Power up the disk system.
		mMSG_send(uiMsgQ, SYS_MSG_ID, SPOWERUP, DONTCARE, SYS_FOREVER);	
    }	  
      
    SYS_kbdEnabled();
	TSK_enable();
	
	SYS_onOffLEDs(HISI_LED, LED_OFF);
}

#pragma CODE_SECTION(_cpldTest, ".sram0_resident")
// Function tests to see if Neuros has latest CPLD code.
static BOOL _cpldTest(void)
{
	int x, y;
	
	x = *(int *)0xfffe;
	y = *(int *)0xffff;	
	DROM_SWITCH(1);
	 *(int *)0xfffe = 0x5a5a;
	 *(int *)0xffff = 0xa5a5;
	DROM_SWITCH(0);
	 *(int *)0xfffe = x;
	 *(int *)0xffff = y;
	DROM_SWITCH(1);
	x = ((*(int *)0xfffe==0x5a5a)&&(*(int *)0xffff==0xa5a5))? TRUE:FALSE;
	DROM_SWITCH(0);
	return x;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
