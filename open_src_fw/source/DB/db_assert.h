/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// System DB assert support module C header file.
///
/// <B>REVISION</B>
/// @li 10/22/2003 M.GAO	<br>
///     Initial creation.
///

#ifndef DB_ASSERT__H
#define DB_ASSERT__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_assert.h"
#include "db.h"


/*-- SHARED DEFINITIONS -----------------------------------------------------*/
#define DB_assert(cond,err) SYS_assert(cond,err)

#define DB__DELETECHILDRECORD	DB_ERR|0x030
#define DB__GETRECORD			DB_ERR|0x038
#define DB__REGISTER			DB_ERR|0x040
#define DB_ADD2CHILD			DB_ERR|0x050
#define DB_CREATOR				DB_ERR|0x060
#define DB_DELETERECORD			DB_ERR|0x068
#define DB_DELETERECORD2		DB_ERR|0x069

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* DB_ASSERT__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

