/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module serves as the project entry point.
///
/// <B>REVISION</B>
/// @li 09/24/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "main.h"
#include "../../../../source/c54regs.h"
#include "../../../../source/feature.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
extern TSK_Obj TSK_idle;

// Copy of SWWSR that will be used to support external data space.
int CPY_SWWSR;

// Environment variables, have to stay in IDATA.
int ENV_xdata	= 1; ///< external stack 
int ENV_idata 	= 0; ///< internal stack.

/*-- FUNCTIONS --------------------------------------------------------------*/
///
/// Project main entry point function, this function carries out limited system 
/// initialization functionality, note that BIOS has not yet been started on
/// entry.
/// 
void main( void )
{
	// Set up SWWSR copy.
	CPY_SWWSR = SWWSR|0x0800;
	
	// Double wait state.
	SWCR = 0x01;
	
	// Clear all interrupts.
	IFR |= 0xFFFF;
	IMR = 0;  
	
	TSK_setenv(&TSK_idle, &ENV_idata);
	// From now on, BIOS gains control of the entire system.
}


#ifdef _DEBUG
// Following code is don't-care, it is only included here to fake out the 
// build tool.
//#pragma CODE_SECTION (noload, ".db_default")
//void                  noload ( void ){}
#endif

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

