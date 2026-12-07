/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// Bootloader module C header file.
///
/// <B>REVISION</B>
/// @li 12/17/2003 M.GAO	<br>
///     Initial creation.
///
#ifndef BTLDR__H
#define BTLDR__H

#ifdef __cplusplus
extern "C" {
#endif
 
/*-- HEADER FILE INCLUDES ----------------------------------------------------*/
#include "../feature.h"
#include "../fat/fat.h"

/*-- SHARED DEFINITIONS ------------------------------------------------------*/
// Controls for the flash update display.
enum
{
	UPDATE_INCREMENT,
	UPDATE_DISPLAY,
	UPDATE_ERASE
};
/******************************************************************************/

/* 
** Global data objects reference. 
*/
extern const char msgStart[];
extern const char msgUsbWait[];
extern const char msgFatalErr[];
extern const char msgUSBidle[];
extern const char msgUSBactive[];
extern const char msgUpdateErr[];
extern const char msgUpdating[];
extern const char msgTemp[];
extern const char msgFilePresent1[];
extern const char msgFilePresent2[];
extern const char msgReboot1[];
extern const char msgReboot2[];
extern const char msgIntro[];
extern const char msgMounting[];
extern const char msgErase[];
extern const char msgVersion[];

/*-- FUNCTION PROTOTYPES -----------------------------------------------------*/

BOOL BTLDR_backup(unsigned long pAddr);

/*----------------------------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

/*----------------------------------------------------------------------------*/
#endif /* BTLDR__H */


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
