/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// System USB assert support module C header file.
///
/// <B>REVISION</B>
/// @li 10/09/2003 M.GAO	<br>
///     Initial creation.
///

#ifndef USB_ASSERT__H
#define USB_ASSERT__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_assert.h"
#include "usb.h"


/*-- SHARED DEFINITIONS -----------------------------------------------------*/
#define USB_assert(cond,err) SYS_assert(cond,err)
//#define USB_stackassert(err) SYS_stackassert(err)
#define USB_stackassert(err)

#define USB_CREATETASK			USB_ERR|0x020
#define USB_CREATETASK1			USB_ERR|0x021
#define USB_CREATETASK2			USB_ERR|0x022
#define USB_CREATETASK3			USB_ERR|0x023
#define USB_CTL_CONFIG			USB_ERR|0x030
#define USB_CTL_CONFIG2			USB_ERR|0x031
#define USB_CTL_HANDLER			USB_ERR|0x038
#define USB_ISR_HANDLER			USB_ERR|0x04C
#define USB_MAIN				USB_ERR|0x040
#define USB_MSC_HANDLER			USB_ERR|0x048
#define USB_TRAFFIC_HANDLER		USB_ERR|0x050

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* USB_ASSERT__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

