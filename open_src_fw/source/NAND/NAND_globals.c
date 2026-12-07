/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module defines all NAND globals.
///
/// <B>REVISION</B>
/// @li 10/07/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "nand.h"
#include "nand_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
unsigned short 	NAND__loadTab(unsigned long, unsigned long, unsigned short);
BOOL 			NAND__mount(unsigned short);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
st_NAND	Nand;

/*-- FUNCTIONS --------------------------------------------------------------*/

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
