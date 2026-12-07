/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// System FAT assert support module C header file.
///
/// <B>REVISION</B>
/// @li 10/07/2003 M.GAO	<br>
///     Initial creation.
///

#ifndef FAT_ASSERT__H
#define FAT_ASSERT__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_assert.h"
#include "fat.h"


/*-- SHARED DEFINITIONS -----------------------------------------------------*/
#define FAT_assert(cond,err) SYS_assert(cond,err)

#define FAT__CALCPHYSECOFCLUS	FAT_ERR|0x010
#define FAT__CLUSENTRY			FAT_ERR|0x020
#define FAT__CREATEFILE			FAT_ERR|0x028
#define FAT__CREATEFILE2		FAT_ERR|0x029
#define FAT__CREATEFILE3		FAT_ERR|0x02A
#define FAT__FINDFIRST			FAT_ERR|0x02C
#define FAT__FREECLUSNUM		FAT_ERR|0x030
#define FAT__GETCURWORKDIR		FAT_ERR|0x034
#define FAT__READFATWORD		FAT_ERR|0x038
#define FAT__READWORD			FAT_ERR|0x040
#define FAT__STRCMP				FAT_ERR|0x042
#define FAT__UPDATECOPYOFFAT	FAT_ERR|0x044
#define FAT__WRITEFATWORD		FAT_ERR|0x048
#define FAT__WRITEFATWORD2		FAT_ERR|0x049
#define FAT__WRITEWORD			FAT_ERR|0x050
#define FAT__WRITEWORD2			FAT_ERR|0x051

#define FAT_COPYDIR				FAT_ERR|0x060
#define FAT_COPYFILE			FAT_ERR|0x070

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* FAT_ASSERT__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

