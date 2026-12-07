/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2004 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// M3U assert support module C header file.
///
/// <B>REVISION</B>
/// @li 04/27/2004 M.GAO	<br>
///     Initial creation.
///

#ifndef M3U_ASSERT__H
#define M3U_ASSERT__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_assert.h"
#include "m3u.h"


/*-- SHARED DEFINITIONS -----------------------------------------------------*/
#define M3U_assert(cond,err) SYS_assert(cond,err)

#define M3U_BUF_OVERFLOW						M3U_ERR|0x078
#define M3U_DEFAULTQ_CREATE_FAILED				M3U_ERR|0x080
#define M3U_DEFAULTQ_CREATE_FAILED2				M3U_ERR|0x081
#define M3U_LINE_OVERFLOW						M3U_ERR|0x088
#define M3U_LINE_OVERFLOW2						M3U_ERR|0x089
#define M3U_LINE_OVERFLOW3						M3U_ERR|0x08A

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* M3U_ASSERT__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

