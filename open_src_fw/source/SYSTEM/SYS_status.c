/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides system busy status managment routines.
///
/// <B>REVISION</B>
/// @li 10/29/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"
#include "../fat/fat.h"
#include "../timer/timer.h"
#include "sys_main.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(SYS_setBusy, ".sram0_resident")
///
/// Function sets system to be busy.
///
///
void SYS_setBusy( void )
{
	SYS_swWdtDisable();
	TMR_delete(TMR_SYSNOTBUSY);
	TMR_create(TMR_SYSBUSY, 8, TSYSBUSY, 0, AUTO_RELOAD);
}

#pragma CODE_SECTION(SYS_clearBusy, ".sram0_resident")
///
/// Function clears system busy signal.
///
void SYS_clearBusy( void )
{
	SYS_swWdtEnable();
	if(TRUE == TMR_isActive(TMR_SYSBUSY))
	{
		TMR_delete(TMR_SYSBUSY);
		TMR_create(TMR_SYSNOTBUSY, 8, TSYSNOTBUSY, 0, NO_RELOAD);	    
	}
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
