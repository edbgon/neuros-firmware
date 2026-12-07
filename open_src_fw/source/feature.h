/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// Feature definition header file. This file defines all global platform or
/// feature control compiler controls.
///
/// <B>REVISION</B>
/// @li 09/24/2003 M.GAO	<br>
///     Initial creation.
/// @li 02/17/2004 M.GAO	<br>
///		Priority-ceiling support on disk access.
///

#ifndef FEATURE__H
#define FEATURE__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "stdio.h"
#include "stdlib.h"
#include "string.h"
#include "std.h"
#include "swi.h"
#include "tsk.h"
#include "mbx.h"
#include "hook.h"
#include "lck.h"
#include "sem.h"
#include "ctype.h"
#include "c54regs.h"


/*-- SHARED DEFINITIONS -----------------------------------------------------*/

///
/// TIDSP320C5416 platform.
#define TIDSPC5416

///
/// define to enable WAV format support.
#define WAV_SUPPORT

///
/// define to enable WMA format support.
#define WMA_SUPPORT

///
/// define to enable WAV format support.
#define OGG_SUPPORT

///
/// bobris: FLAC support (DECODER/DECODER__flac.c).
#define FLAC_SUPPORT

///
/// define to enable 20 USB backpack support.
#define USB20_SUPPORT

///
/// define to enable DJ feature.
#define DJ_SUPPORT

///
/// define to enable m3u feature.
#define M3U_SUPPORT

///
/// define to enable self-profiler feature.
//#define SP_SUPPORT

///
/// define to enable mixer support feature.
//#define MIXER_SUPPORT

///
/// define to enable alarm support.
//#define ALARM_SUPPORT

///
/// Media access task ceiling priority.
#define MEDIA_CEILING_PRIORITY (6)

extern int ENV_xdata;
extern int ENV_idata; 
/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* FEATURE__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

