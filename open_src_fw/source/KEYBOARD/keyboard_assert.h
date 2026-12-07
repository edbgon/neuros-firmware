/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2001 Digital Innovations LLC, All rights reserved.

    Digital Innovations, LLC.
    2 North Riverside Plaza, Suite 200, 
    Chicago, IL 60606 U.S.A.

******************************************************************************/

/// @file
///
/// Keyboard module C header file.
///
/// <B>REVISION</B>
/// @li 04/08/2003 M.GAO	<br>
///     Initial creation.
///

#ifndef KEYBOARD_ASSERT__H
#define KEYBOARD_ASSERT__H

#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_assert.h"
#include "keyboard.h"

/*-- SHARED DEFINITIONS -----------------------------------------------------*/

#define KBD_stackassert(err) SYS_stackassert(err)

#define KBD_MAIN			KBD_ERR|0x020

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/

/*---------------------------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

#endif /* KEYBOARD_ASSERT__H */ 

/*****************************************************************************
           Digital Innovations, INC. Confidential Proprietary
 *****************************************************************************/

