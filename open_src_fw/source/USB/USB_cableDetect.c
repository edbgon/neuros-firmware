/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module detects the USB plug.
///
/// <B>REVISION</B>
/// @li 10/08/2003 M.GAO	<br>
///     Initial creation.
/// @li 04/30/2004 M.GAO	<br>
///		Force to disconnect USB if battery is too low.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../system/sys_main.h"
#include "../message/message.h"
#include "usb.h"


/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

#pragma DATA_SECTION (usbConnectStatus, ".idata_resident")
static USB_CONNECT_STATUS usbConnectStatus = USB_CS_NO_CABLE;

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION (USB_cableStatusInit, ".sram1_resident")
///
/// Function initializes the USB cable status.
///
void USB_cableStatusInit( void )
{
	usbConnectStatus = USB_CS_NO_CABLE;
}

#pragma CODE_SECTION (USB_is20active, ".sram1_resident")
///
/// Function tells if USB20 is actively connected.
///
/// @return
///			TRUE if USB20 is actively connected, otherwise FALSE.
///
BOOL USB_is20active(void)
{
	return ((usbConnectStatus == USB_CS_20CONNECTED)? TRUE:FALSE);
}

#pragma CODE_SECTION (USB_isCableRemoved, ".sram1_resident")
///
/// Function tells if USB cable is removed. 
/// NOTE: FALSE return of this function does not mean USB is active.
///
/// @return
///			TRUE if cable is removed, otherwise FALSE.
///
BOOL USB_isCableRemoved(void)
{
	return ((usbConnectStatus == USB_CS_NO_CABLE)? TRUE:FALSE);
}

#pragma CODE_SECTION (USB_cableDetect, ".saram0_3_resident")
///
/// Function checks to generate USB connection status message.
///
void USB_cableDetect( void )
{
	BOOL usbCable = USB__isCablePlugged();
	
	#ifdef USB20_SUPPORT	
	// Run 2.0 cable detection code.
	HDD_bpIsr();
	#endif
	
	switch(usbConnectStatus)
	{
		case USB_CS_NO_CABLE:
		{
			if( (TRUE == usbCable)&&(!SYS_isBatDead()) )
			{
				usbConnectStatus = USB_CS_CABLE_PLUGIN;	
			}
			else 
			#ifdef USB20_SUPPORT
			if(SYS_isUsb20Plugged()&&(!SYS_isBatDead()))
			{
				usbConnectStatus = USB_CS_20CABLE_PLUGIN;	
			}
			#endif
			break;
		}
		case USB_CS_CABLE_PLUGIN:
		{
			if( (TRUE == usbCable)&&(!SYS_isBatDead()) )
			{
				mMSG_send(sysMsgQ, SYS_MSG_ID, SUSB_PLUG, 0, SYS_FOREVER);
				usbConnectStatus = USB_CS_CONNECTED;
			}
			else usbConnectStatus = USB_CS_NO_CABLE;
			break;
		}
		case USB_CS_CONNECTED:
		{
			if( (FALSE == usbCable)||(SYS_isBatDead()) )
			{
				mMSG_send(sysMsgQ, SYS_MSG_ID, SUSB_UNPLUG, 0, SYS_FOREVER);
				usbConnectStatus = USB_CS_NO_CABLE;
			}
			break;			
		}
		#ifdef USB20_SUPPORT
		case USB_CS_20CABLE_PLUGIN:
		{
			if(SYS_isUsb20Plugged()&&(!SYS_isBatDead()))
			{
				mMSG_send(sysMsgQ, SYS_MSG_ID, SUSB_PLUG, DONTCARE, SYS_FOREVER);
				usbConnectStatus = USB_CS_20CONNECTED;
			}
			else usbConnectStatus = USB_CS_NO_CABLE;
			break;
		}
		case USB_CS_20CONNECTED:
		{
			if( (!SYS_isUsb20Plugged())||(SYS_isBatDead()) )
			{
				USB20_ATABUS_DSP();
				mMSG_send(sysMsgQ, SYS_MSG_ID, SUSB_UNPLUG, DONTCARE, SYS_FOREVER);
				usbConnectStatus = USB_CS_NO_CABLE;
			}
			break;			
		}
		#endif
	}
}

#pragma CODE_SECTION (USB_isCablePlugged, ".sram0_resident")
/// 
/// Function that detects the presence of USB cable.
///
/// @return
///			USB cable connection status.
///
BOOL USB_isCablePlugged( void ) 
{
	if( TRUE == USB__isCablePlugged() ) return TRUE;

	#ifdef USB20_SUPPORT	
		// Run 2.0 cable detection code.
		HDD_bpIsr();
		if( SYS_isUsb20Plugged() ) return TRUE;
	#endif
	
	return FALSE;
}


#pragma CODE_SECTION (USB__isCablePlugged, ".saram0_3_resident")
/// 
/// Function that detects the presence of USB 1.1 cable.
///
/// @return
///			USB cable connection status.
///
BOOL USB__isCablePlugged( void ) 
{
	unsigned int	PCR2;
	
	// Load SPSA2 with sub-address 0x0E of PCR2 register 
	SPSA2 = PCR;

	// Read PCR2 register 
	PCR2 = SPACC2;
	asm(" nop");
	asm(" nop");
	asm(" nop");
	asm(" nop");
	asm(" nop");

	// Test USBDET signal which is DR_STAT bit (bit4) of PCR register
	if ( (PCR2 & 0x0010) == 0 ) 
	{
		return TRUE;
	}
	else 
	{
		return FALSE;
	}
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
