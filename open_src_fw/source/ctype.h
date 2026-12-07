/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
//
// C type definition header file.
//
// <B>REVISION</B>
// @li 09/24/2003 M.GAO	<br>
//     Initial creation.

#ifndef CTYPE__H
#define CTYPE__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "stdio.h"
#include "stdlib.h"

/*-- SHARED DEFINITIONS -----------------------------------------------------*/

#define ULONG		unsigned long
#define UINT		unsigned int
#define USHORT		unsigned short
#define UCHAR		unsigned char
#define UINT16 		unsigned int
#define SINT16    	signed int
#define UINT32    	unsigned long
#define SINT32    	signed long
#define BOOL      	UCHAR

#ifndef TRUE
#define TRUE	(1)
#define FALSE	(0)
#endif

#ifndef OFF
#define OFF		(0)
#define ON		(1)
#endif

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* CTYPE__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

