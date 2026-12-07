/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module defines all menu module globals.
///
/// <B>REVISION</B>
/// @li 10/27/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "menu.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
USHORT				MENU_id[MENU_MAXMENU+1];
st_MENU_REGIST		MENU_regist[MENU_MAXMENU];
st_BLINK_REGIST		BLINK_regist[MENU_MAXBLINK];
st_SBAR_REGIST		SBAR_regist[MENU_MAXSBAR];
st_VBAR_REGIST		VBAR_regist[MENU_MAXVBAR];
st_MENU				Menu;

///
/// Menu setup data buffer, which is used to pass menu template data. 
/// First cell always contains the display pattern definition. Note that 
/// this is a scratch buffer.
unsigned int		MENU_buf[MENU_MAXSETUPDATANUM];	
MSGBX_ID			g_curMSGBX;

/*-- FUNCTIONS --------------------------------------------------------------*/

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
