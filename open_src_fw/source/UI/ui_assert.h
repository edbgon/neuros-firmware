/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// System UI assert support module C header file.
///
/// <B>REVISION</B>
/// @li 10/09/2003 M.GAO	<br>
///     Initial creation.
///

#ifndef UI_ASSERT__H
#define UI_ASSERT__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_assert.h"
#include "ui.h"


/*-- SHARED DEFINITIONS -----------------------------------------------------*/
#define UI_assert(cond,err) SYS_assert(cond,err)
#define UI_stackassert(err) SYS_stackassert(err)

#define UI_CHILD				UI_ERR|0x070
#define UI_CSF_MSGBOX			UI_ERR|0x078
#define UI_CSF_MSGBOX2			UI_ERR|0x079
#define UI_CSF_XIM				UI_ERR|0x07C
#define UI_INSERTAUDIORECORD	UI_ERR|0x080
#define UI_INSERTAUDIORECORD2	UI_ERR|0x081
#define UI_INSERTAUDIORECORD3	UI_ERR|0x082
#define UI_INSERTRECORD			UI_ERR|0x08E
#define UI_INSERTRECORD_CONSTRUCTRECORD	UI_ERR|0x08F
#define UI_PLAYQUEUE_INTERPRETRECORD	UI_ERR|0x098
#define UI_MAIN					UI_ERR|0x09C
#define UI_PARENT				UI_ERR|0x0A0
#define UI_PLAYQUEUE			UI_ERR|0x0A8
#define UI_PLAYQUEUE1			UI_ERR|0x0A9
#define UI_PLAYQUEUE2			UI_ERR|0x0AA
#define UI_PLAYQUEUE3			UI_ERR|0x0AB
#define UI_PSF_PLAY				UI_ERR|0x0B0
#define UI_PSF_RADIO			UI_ERR|0x0B8
#define UI_SETUPTEXTMENU		UI_ERR|0x0BC
#define UI_SETUPTEXTMENU2		UI_ERR|0x0BD
#define UI_SF_DBMENU			UI_ERR|0x0C0
#define UI_SF_DBMENU_ADD2MYMIX	UI_ERR|0x0C1
#define UI_SF_DBMENU_ADDXIM		UI_ERR|0x0C2
#define UI_SF_DBMENU_ADDXIM2	UI_ERR|0x0C3

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* UI_ASSERT__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

