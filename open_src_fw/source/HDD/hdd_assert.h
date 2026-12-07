/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// System hard disk assert support module C header file.
///
/// <B>REVISION</B>
/// @li 10/08/2003 M.GAO	<br>
///     Initial creation.
///

#ifndef HDD_ASSERT__H
#define HDD_ASSERT__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_assert.h"
#include "hdd.h"


/*-- SHARED DEFINITIONS -----------------------------------------------------*/
#define HDD_assert(cond,err) SYS_assert(cond,err)


#define HDD__FORMAT				HDD_ERR|0x060
#define HDD_WAITREADY			HDD_ERR|0x080


/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* HDD_ASSERT__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

