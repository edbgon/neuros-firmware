/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// Battery module C header file.
///
/// <B>REVISION</B>
/// @li 09/26/2003 M.GAO	<br>
///     Initial creation.
///

#ifndef BATTERY_ASSERT__H
#define BATTERY_ASSERT__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_assert.h"
#include "battery.h"

/*-- SHARED DEFINITIONS -----------------------------------------------------*/

#define BAT_stackassert(err) SYS_stackassert(err)
#define BAT_assert(cond,err) SYS_assert(cond,err)

#define BAT_MAIN			BAT_ERR|0x020

/*-- GLOBAL DATA OBJECT REFERENCE -------------------------------------------*/

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* BATTERY_ASSERT__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

