/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// System menu assert support module C header file.
///
/// <B>REVISION</B>
/// @li 10/27/2003 M.GAO	<br>
///     Initial creation.
///

#ifndef MENU_ASSERT__H
#define MENU_ASSERT__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_assert.h"
#include "menu.h"


/*-- SHARED DEFINITIONS -----------------------------------------------------*/
#define MENU_assert(cond,err) SYS_assert(cond,err)
#define MENU_NOTASSERTED()    SYS_NOTASSERTED()

#define MENU__CREATE				MENU_ERR|0x020
#define MENU__CREATE2				MENU_ERR|0x021
#define MENU__CREATELISTMENU		MENU_ERR|0x030
#define MENU__CREATEPRESETMENU		MENU_ERR|0x034
#define MENU__LOADLISTMENUTMPLT    	MENU_ERR|0x038
#define MENU__LOADLISTMENUTMPLT2    MENU_ERR|0x039
#define MENU__LISTMENUACTION		MENU_ERR|0x040
#define MENU__MSGBOX				MENU_ERR|0x050
#define MENU__OVERLAP				MENU_ERR|0x060
#define MENU_CREATE					MENU_ERR|0x080
#define MENU_STATUSBAR				MENU_ERR|0x090
#define MENU_STATUSBAR2				MENU_ERR|0x091

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* MENU_ASSERT__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

