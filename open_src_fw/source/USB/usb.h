/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// USB support module C header file.
///
/// <B>REVISION</B>
/// @li 10/08/2003 M.GAO	<br>
///     Initial creation.
/// @li 03/31/2004 M.GAO	<br>
///		Modified GEN_getIgbl prototype.
///

#ifndef USB__H
#define USB__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_assert.h"
#include "../generic/generic.h"
#include "../fat/fat.h"
#include "usb_dev.h"		// bobris: own driver API

/*-- SHARED DEFINITIONS -----------------------------------------------------*/
#define		USB_MAX_LUN		1

///
/// Define to enable USB traffic monitor.
#define _USBTRAFFIC_MONITOR

///
/// USB cable status.
typedef enum 
{
	USB_CS_NO_CABLE,		///< No cable plugged.
	USB_CS_CABLE_PLUGIN,	///< Cable just plugged in.
	USB_CS_CONNECTED,		///< Cable stably connected.
	USB_CS_20CABLE_PLUGIN,	///< 2.0 Cable just plugged in.
	USB_CS_20CONNECTED		///< 2.0 cable stably connected.	
} USB_CONNECT_STATUS;

///
/// Logic unit status.
typedef struct 
{
	BOOL	bMedia_installed;
	BOOL	bMedia_ready;
	BOOL	bMedia_write_enable;
} st_LU_STATUS;

///
/// Logic unit global controls.
typedef	struct 
{
	func_RWSEC *	readSec[USB_MAX_LUN];
	func_RWSEC *	writeSec[USB_MAX_LUN];
	unsigned long	totalSec[USB_MAX_LUN];
	st_LU_STATUS  	luStatus[USB_MAX_LUN];
	unsigned int	NumOfActiveLU;
	//USB_CABLE		CableStatus;
} st_LU_GLOBALS;


/*-- GLOBAL DATA OBJECT REFERENCE -------------------------------------------*/
extern	USB_EpObj 		usb_EpObjOut0;
extern	USB_EpObj 		usb_EpObjIn0;
extern	USB_EpObj 		usb_EpObjOut2;
extern	USB_EpObj 		usb_EpObjIn2;
extern	Uint16 			USB_maxLUN[2]; 
extern 	st_LU_GLOBALS	LogicUnit;
extern 	BOOL	bAllowMediaRemoval;

extern 	SEM_Handle 		SEM_usb;
extern 	SEM_Handle 		SEM_usbCtl;
extern 	SEM_Handle		SEM_usbEp2;

extern ULONG	usbRxRate;
extern ULONG	usbTxRate;

#define USB_getRxRate(x) 	(GEN_getIgbl(&usbRxRate, (void*)x, 2))
#define USB_getTxRate(x)	(GEN_getIgbl(&usbTxRate, (void*)x, 2))

#define USB_isRemoveAllowed(x) (GEN_getIgbl(&bAllowMediaRemoval, (void*)x, 1))

#define USB_isCalbePlugged()	( (TRUE==USB__isCablePlugged())||(SYS_isUsb20Plugged()) )
/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/
void			USB_cableDetect(void);
void 			USB_cableStatusInit(void);
BOOL 			USB_isCablePlugged(void);
void			USB_connect(void);
void 			USB_createTask(void);
void 			USB_ctlEp2(void);
void			USB_deleteTask(void);
void			USB_disconnect(void);
void 			USB_main(void);
void			USB_isr_handler(void);
void			USB_ctl_handler(void);
void			USB_msc_handler(void);
void			USB_traffic_handler(void);

void			D12_WR_CMD(unsigned short);
void			D12_WR_DATA(unsigned short);
unsigned short	D12_RD_DATA(void);
unsigned short	D12_RD_CMD(void);
void 			D12_initClock(void);
void 			D12_stopClock(void);

BOOL 			USB_is20active(void);
BOOL 			USB_isCableRemoved(void);

BOOL 			USB__isCablePlugged(void);

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* USB__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

