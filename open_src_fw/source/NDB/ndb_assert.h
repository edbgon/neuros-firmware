/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2004 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// System DB assert support module C header file.
///
/// <B>REVISION</B>
/// @li 05/25/2004 M.GAO	<br>
///     Initial creation.
///

#ifndef NDB_ASSERT__H
#define NDB_ASSERT__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_assert.h"
#include "ndb.h"


/*-- SHARED DEFINITIONS -----------------------------------------------------*/
#define NDB_assert(cond,err) SYS_assert(cond,err)


/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* NDB_ASSERT__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

