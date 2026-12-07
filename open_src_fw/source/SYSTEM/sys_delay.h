/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// System delay support module C header file.
///
/// <B>REVISION</B>
/// @li 09/24/2003 M.GAO	<br>
///     Initial creation.
///

#ifndef SYS_DELAY__H
#define SYS_DELAY__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "stdio.h"
#include "stdlib.h"
#include "../ctype.h"
#include "../c54regs.h"


/*-- SHARED DEFINITIONS -----------------------------------------------------*/


/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/
void SYS_delayMicrosecond( long );


/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* SYS_DELAY__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

