/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides the USB traffic monitor support.
///
/// <B>REVISION</B>
/// @li 10/13/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../system/sys_main.h"
#include "../message/message.h"
#include "usb.h"
#include "usb_assert.h"
#ifdef _USBTRAFFIC_MONITOR

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
#define AVERAGE_LENGTH 10

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
extern ULONG USB_TxCount;
extern ULONG USB_RxCount;

ULONG	usbRxRate;
ULONG	usbTxRate;
/*-- FUNCTIONS --------------------------------------------------------------*/

#pragma CODE_SECTION(USB_traffic_handler, ".usb_code")
///
/// Function returns current USB average traffic in bytes per second.
///
void USB_traffic_handler( void ) 
{
	UINT 	trafficCount;
	ULONG 	rxCounts[AVERAGE_LENGTH];
	ULONG 	txCounts[AVERAGE_LENGTH];
	UINT	ii;
	
	USB_TxCount = 0;
	USB_RxCount = 0;
	trafficCount = 0;
	GEN_zeroOut((UINT *)txCounts, 2*AVERAGE_LENGTH);
	GEN_zeroOut((UINT *)rxCounts, 2*AVERAGE_LENGTH);
	
	while(1)
	{
		if( AVERAGE_LENGTH == trafficCount )
			trafficCount = 0;
		
		txCounts[trafficCount] = USB_TxCount<<1;
		USB_TxCount = 0;
		rxCounts[trafficCount] = USB_RxCount<<1;
		USB_RxCount = 0;
		
		usbRxRate = usbTxRate = 0;					
				
		for (ii = 0; ii < AVERAGE_LENGTH; ii++)
		{
			usbRxRate += rxCounts[ii];
			usbTxRate += txCounts[ii];
		}
		
		trafficCount++;
		
		USB_stackassert(USB_TRAFFIC_HANDLER);
		
		SYS_swWdtReset();
		TSK_sleep(25);
	}
}

#endif

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
