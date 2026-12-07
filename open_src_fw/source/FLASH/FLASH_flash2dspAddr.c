/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to do flash address translation.
///
/// <B>REVISION</B>
/// @li 10/13/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "flash.h"  

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
#define SET_ADDR_PINS    0x8000
//#define CLEAR_ADDR_PIN   0x7effff

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(FLASH_flash2dspAddr, ".pflash_code")
///
/// Function converts physical address to logical addresses flash access.
///
/// @param flashAddr
///		Physical flash address.
/// @return
///		DSP logical flash address.
///
unsigned long FLASH_flash2dspAddr(unsigned long flashAddr)
{
   unsigned long ulOldFlashAddr;
   unsigned long ulSecondPartAddr;
   unsigned int unFirstPartAddr;
   
   ulOldFlashAddr = flashAddr;
   
   unFirstPartAddr  = ulOldFlashAddr & 0x1fff;
   ulSecondPartAddr = ulOldFlashAddr & 0x7ffe000;

   return((ulSecondPartAddr << 4) | (unsigned long)unFirstPartAddr | (unsigned long)SET_ADDR_PINS);
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
