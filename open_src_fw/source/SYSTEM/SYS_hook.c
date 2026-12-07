/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides various task hook functions.
///
/// <B>REVISION</B>
/// @li 10/09/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"
#include "../fat/fat.h"
#include "sys_main.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
extern void KNL_dromHack(int, int*);
/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(SYS_hookCreate, ".sram0_resident")
///
/// Task creation hook function.
///
/// @param task
///				Task created.
///
void SYS_hookCreate(TSK_Handle task)
{	
}


#pragma CODE_SECTION(SYS_hookDelete, ".sram0_resident")
///
/// Task deletion hook function.
///
/// @param task
///				Task that is going to be deleted.
///
void SYS_hookDelete(TSK_Handle task)
{
	FAT_releaseCurWorkDir(task);
}


#pragma CODE_SECTION(SYS_hookExit, ".sram0_resident")
///
/// Task exit hook function.
///
void SYS_hookExit(void)
{
	FAT_releaseCurWorkDir(TSK_self());
}


///
/// Task switch hook function.
///
#ifndef OS_OWN
void SYS_hookSwitch(TSK_Handle old, TSK_Handle new)
{
	KNL_dromHack(*(int *)TSK_getenv(new), (int*)&new->kobj.sp);
}
#endif

#if 0
///
/// Task ready hook function.
///
void SYS_hookReady(TSK_Handle task)
{
	DROM_SWITCH(*(int *)TSK_getenv(task));
}
#endif

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
