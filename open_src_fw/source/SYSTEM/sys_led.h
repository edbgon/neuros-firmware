/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// LED module C header file.
///
/// <B>REVISION</B>
/// @li 04/07/2003 M.GAO	<br>
///     Initial creation.
///

#ifndef SYS_LED__H
#define SYS_LED__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "stdio.h"
#include "stdlib.h"
#include "sys_cpld.h"

/*-- SHARED DEFINITIONS -----------------------------------------------------*/

///
/// LED ID definitions.
typedef enum
{
    ///
    /// LED under HiSi button.
    HISI_LED,
    
    ///
    /// The rest of the LEDs.
    KBD_LED,
    
    ///
    /// All available LEDs.
    ALL_LED,
    
    ///
    /// Invalid LED types.
    invalid_LED
} LED_ID;


///
/// LED on off mode definitions.
typedef enum
{
    ///
    /// Turn ON LED.
    LED_ON,

    ///
    /// Turn OFF LED.
    LED_OFF

} LED_MODE;

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/
void SYS_blinkLEDs(LED_ID, int, int);
void SYS_onOffLEDs(LED_ID, LED_MODE);

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* SYS_LED__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

