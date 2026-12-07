/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides function to set up WAV encoder data output.
///
/// <B>REVISION</B>
/// @li 12/12/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../system/sys_assert.h"
#include "../codec/codec.h"
#include "../coder/coder.h"
#include "encoder.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
extern int SRC_buf[];

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(ENCODER__wavfirst, ".wavr_code")
///
/// Function check to set up WAV encoder output bit stream.
///
/// @return
///			TRUE if valid WAV header is created, otherwise FALSE.
///
BOOL ENCODER__wavfirst( void )
{
	ASRC_setOutput(&LeftSRC, SRC_buf);
	ASRC_setOutput(&RightSRC, SRC_buf + WAV_SRC_BUFLEN/2);			
	return TRUE;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
