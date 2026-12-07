/*****************************************************************************
    usb_dev.h - bobris: USB device API of the PDIUSBD12 driver
    (USB_d12drv.c) and the control endpoint (USB_ch9.c).

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.

    Buffers: word 0 is not sent; an OUT transaction stores its byte count
    there. Data starts at word 1, two bytes per word, low byte first.
 *****************************************************************************/
#ifndef USB_DEV_H
#define USB_DEV_H

#ifndef NULL
#define NULL 0
#endif

typedef unsigned short	Uint16;
typedef unsigned short	Uchar;		/* a C54x char is 16 bits anyway */

typedef enum { USB_FALSE = 0, USB_TRUE = 1 } USB_Boolean;
typedef enum { USB0 = 0 } USB_DevNum;

/* Endpoint numbers: bits 0-2 = USB endpoint, bit 3 = IN. */
typedef enum
{
	USB_OUT_EP0 = 0x00, USB_OUT_EP1 = 0x01, USB_OUT_EP2 = 0x02,
	USB_IN_EP0  = 0x08, USB_IN_EP1  = 0x09, USB_IN_EP2  = 0x0A
} USB_EpNum;

typedef enum { USB_CTRL = 0, USB_BULK = 1, USB_INTR = 2 } USB_XferType;

/* Events (USB_EVENT_MASK bits) */
#define USB_EVENT_RESET		0x0001
#define USB_EVENT_SUSPEND	0x0004
#define USB_EVENT_RESUME	0x0008
#define USB_EVENT_SETUP		0x0010		/* control OUT endpoint: setup packet */
#define USB_EVENT_EOT		0x0020		/* the posted transaction finished */

/* USB_postTransaction flags */
#define USB_IOFLAG_NONE		0x0000
#define USB_IOFLAG_NOSHORT	0x0001		/* IN: no zero-length packet after a full one */
#define USB_IOFLAG_LNK		0x0004		/* Data is a USB_DataStruct list */
#define USB_IOFLAG_CAT		0x0008		/* the list nodes form one stream */

typedef Uint16 USB_EVENT_MASK;
typedef Uint16 USB_IOFLAGS;
typedef Uint16 USB_BYTE_COUNT;

typedef struct
{
	int		New;				/* 1 = not yet read */
	Uint16	bmRequestType;
	Uint16	bRequest;
	Uint16	wValue;
	Uint16	wIndex;
	Uint16	wLength;
} USB_SetupStruct;

typedef struct USB_DataStructDef
{
	Uint16						Bytes;
	Uint16 *					pBuffer;	/* data from word 1 */
	struct USB_DataStructDef *	pNextBuffer;
} USB_DataStruct;

typedef void (*USB_EVENT_ISR)();

typedef struct
{
	USB_EpNum		EpNum;
	USB_XferType	XferType;
	Uint16			MaxPktSiz;
	Uint16			EventMask;		/* events that call Fxn */
	USB_EVENT_ISR	Fxn;			/* called from the USB task on an event */
	Uint16			EventFlag;		/* events not yet read by USB_getEvents */
} USB_EpObj, *USB_EpHandle;

/* driver (USB_d12drv.c) */
USB_Boolean		USB_init(void);
USB_Boolean		USB_initEndptObj(USB_DevNum DevNum, USB_EpHandle hEp, USB_EpNum EpNum,
								 USB_XferType XferType, Uint16 MaxPktSiz, Uint16 EvMsk,
								 USB_EVENT_ISR Fxn);
USB_Boolean		USB_setParams(USB_DevNum DevNum, USB_EpHandle hEpObj[], Uchar PSofTmrCnt);
void			USB_connectDev(USB_DevNum DevNum);
void			USB_disconnectDev(USB_DevNum DevNum);
USB_Boolean		USB_postTransaction(USB_EpHandle hEp, Uint16 ByteCnt, void *Data, USB_IOFLAGS Flags);
USB_Boolean		USB_isTransactionDone(USB_EpHandle hEp);
USB_BYTE_COUNT	USB_bytesRemaining(USB_EpHandle hEp);
USB_Boolean		USB_abortTransaction(USB_EpHandle hEp);
USB_Boolean		USB_abortAllTransaction(USB_DevNum DevNum);
USB_EVENT_MASK	USB_getEvents(USB_EpHandle hEp);
USB_EVENT_MASK	USB_peekEvents(USB_EpHandle hEp);
USB_Boolean		USB_getSetupPacket(USB_DevNum DevNum, USB_SetupStruct *USB_Setup);
void			USB_stallEndpt(USB_EpHandle hEp);
void			USB_clearEndptStall(USB_EpHandle hEp);
USB_Boolean		USB_getEndptStall(USB_EpHandle hEp);
USB_EpHandle	USB_epNumToHandle(USB_DevNum DevNum, Uchar Endpt);
void			USB_setDevAddr(USB_DevNum DevNum, Uchar addr);
void			USB_setConfiguration(USB_DevNum DevNum, Uint16 ConfVal);
void			USB_setRemoteWakeup(USB_DevNum DevNum, USB_Boolean RmtWkpStat);
USB_Boolean		USB_getRemoteWakeupStat(USB_DevNum DevNum);

/* control endpoint (USB_ch9.c) */
void			USB_ctl_config(void);
void			FXN_USB_ctl_handler(void);
void			FXN_USB_msc_handler(void);

#endif
