/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// System LCD assert support module C header file.
///
/// <B>REVISION</B>
/// @li 10/01/2003 M.GAO	<br>
///     Initial creation.
///

#ifndef LCD_ASSERT__H
#define LCD_ASSERT__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_assert.h"
#include "lcd.h"


/*-- SHARED DEFINITIONS -----------------------------------------------------*/
#define LCD_assert(cond,err) SYS_assert(cond,err)
#define LCD_assertPoint(p,err)  LCD_assert(0<=(p).x && (p).x<=LCD_XMAX && 0<=(p).y && (p).y<=LCD_YMAX, err)
#define LCD_assertRect(r,err)  {LCD_assertPoint((r).ul,err); LCD_assertPoint((r).br,err); }
#define LCD_stackassert(err) SYS_stackassert(err)

#define LCD__CHARWIDTH		LCD_ERR|0x001
#define LCD__COPYBMP		LCD_ERR|0x008
#define LCD__COPYCHAR		LCD_ERR|0x010
#define LCD__LOADDATA		LCD_ERR|0x018
#define LCD__LOADDATA2		LCD_ERR|0x019
#define LCD__LOADGRAPH		LCD_ERR|0x01C
#define LCD__PAINTRECT 		LCD_ERR|0x020
#define LCD__WRRECT			LCD_ERR|0x030
#define LCD__WRRECT2		LCD_ERR|0x031
#define LCD_DRAWRECT		LCD_ERR|0x038
#define LCD_MAIN			LCD_ERR|0x040
#define LCD_MAIN2			LCD_ERR|0x041
#define LCD_PRINTFLD		LCD_ERR|0x048
#define LCD_PRINTFLD2		LCD_ERR|0x049
#define LCD_RDRECT			LCD_ERR|0x04C
#define LCD_REFRESH			LCD_ERR|0x050
#define LCD_REFRESH2		LCD_ERR|0x051
#define LCD_SCROLL			LCD_ERR|0x058
#define LCD_UPDATE			LCD_ERR|0x060
#define LCD_WRRECT			LCD_ERR|0x070
#define LCD_WRRECT2			LCD_ERR|0x071


/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* LCD_ASSERT__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

