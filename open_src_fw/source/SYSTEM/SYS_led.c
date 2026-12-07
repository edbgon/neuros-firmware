/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides the LED control support functions.
///
/// <B>REVISION</B>
/// @li 09/24/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "sys_led.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(SYS_blinkLEDs, ".sram0_resident")
///
/// Function blinks specified LED in given mode.
/// 
/// @param ledID
///        LED ID specifier.
/// @param iPeriod
///        blink period in mili-seconds.
/// @param iCounter
///        number of blink times, if -1, blinks for ever.
///
void SYS_blinkLEDs(LED_ID ledID, int iPeriod, int iCounter)
{	
	unsigned long delay = iPeriod*1000; // Convert to micro seconds.  
	
	if(iCounter == -1) 
	{
	    while(1)
	    {
	        SYS_onOffLEDs(ledID, LED_ON);
	        
	        SYS_delayMicrosecond(delay);
	        
	        SYS_onOffLEDs(ledID, LED_OFF);
	        
	        SYS_delayMicrosecond(delay);	    
	    }
	}
    
    while(iCounter--)
    {
        SYS_onOffLEDs(ledID, LED_ON);
    
        SYS_delayMicrosecond(delay);
	        
        SYS_onOffLEDs(ledID, LED_OFF);
	        
        SYS_delayMicrosecond(delay);	    
    }
}


#pragma CODE_SECTION(SYS_onOffLEDs, ".sram0_resident")
///
/// Funtion is to turn on or off the specified LED, write to port to turn 
/// on LED, read from port to turn off LED.
///
/// @param ledID
///        LED ID specifier.
/// @param onOff
///        LED on/off mode.
///
void SYS_onOffLEDs(LED_ID ledID, LED_MODE onOff)
{
    int tmp;

    switch(ledID)
    {
	    case HISI_LED: // HiSi LED.  

	        if(onOff == LED_ON) LED_KBD_HISI = 0;
	        else                tmp = LED_KBD_HISI;	        
	        
	        break;

	    case KBD_LED: // The rest of the LEDs.  
	        
	        if(onOff == LED_ON) LED_KBD_ALL = 0;
	        else                tmp = LED_KBD_ALL;
    
	        break;

	    case ALL_LED: // All LEDs.  
	    default:
	        
	        if(onOff == LED_ON)  
	        {                    
	            LED_KBD_ALL = 0;
	            LED_KBD_HISI = 0;
	        }
	        
	        else
	        {
	            tmp = LED_KBD_ALL;
	            tmp = LED_KBD_HISI;	        
	        }
	        	        
	        break;
	}
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
