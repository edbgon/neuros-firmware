/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2004 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// Media tag module header file.
///
/// <B>REVISION</B>
/// @li 05/25/2004 M.GAO	<br>
///     Initial creation.
///

#ifndef TAG__H
#define TAG__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "stdio.h"
#include "stdlib.h"
#include "../ctype.h"
#include "../c54regs.h"
#include "../feature.h"

#include "../fat/fat.h"
#include "../ndb/ndb.h"

/*-- SHARED DEFINITIONS -----------------------------------------------------*/


/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/
BOOL TAG_get(File *, st_FATFILEINFO *, st_NDBENTRY *, int);

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* TAG__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

