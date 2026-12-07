/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides coder cache task handle.
///
/// <B>REVISION</B>
/// @li 11/05/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../system/sys_main.h"
#include "coder.h"


/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(CODER_cache, ".coder_code")
///
/// Function serves as the encoder/decoder cache task handle. 
///
void CODER_cache(void)
{
	Coder.cacheInit();
	while(1)
	{
		SEM_pend(SEM_cache, SYS_FOREVER);
		SEM_reset(SEM_cache, 0);
		Coder.cache();
	}
}

#pragma CODE_SECTION(CODER_waitCacheIdle, ".sram0_resident")
///
/// Function waits till cache task is idle.
///
void CODER_waitCacheIdle(void)
{
	//if(SYS_isHDDpresent())
	{
		Coder.flag |= F_CODER_CACHESETIDLE;
		SEM_reset(SEM_cacheIdle, 0);
		SEM_post(SEM_cache);
		SEM_pend(SEM_cacheIdle, SYS_FOREVER);
		Coder.flag &= ~F_CODER_CACHESETIDLE;
	}
}


#pragma CODE_SECTION(CODER_cacheShutdown, ".sram0_resident")
///
/// Function waits to shut down cache task.
///
void CODER_cacheShutdown(void)
{
	//if(SYS_isHDDpresent())
	{
		Coder.flag |= F_CODER_CACHESHUTDOWN;
		SEM_reset(SEM_cacheIdle, 0);
		SEM_post(SEM_cache);
		SEM_pend(SEM_cacheIdle, SYS_FOREVER);		
	}
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
