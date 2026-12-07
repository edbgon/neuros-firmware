/*****************************************************************************
    USB_ch9.c - bobris: USB control endpoint. Answers the standard device
    requests (USB 1.1 specification, chapter 9) and the mass storage
    bulk-only class request Get Max LUN, and holds the descriptors.

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.

    Replaces USB_control.c, USB_enum.c and USB_fxn.c. What the host sees is
    unchanged: the same descriptors and strings, the same serial number
    (made from the DSP die ID), and the same requests answered or stalled.
 *****************************************************************************/
#include <std.h>
#include <sem.h>
#include "../system/sys_hardware.h"
#include "../system/sys_main.h"
#include "usb.h"
#include "usb_assert.h"

/*-- requests ---------------------------------------------------------------*/
#define REQ_GET_STATUS			0
#define REQ_CLEAR_FEATURE		1
#define REQ_SET_FEATURE			3
#define REQ_SET_ADDRESS			5
#define REQ_GET_DESCRIPTOR		6
#define REQ_GET_CONFIGURATION	8
#define REQ_SET_CONFIGURATION	9
#define REQ_MSC_GET_MAX_LUN		0xFE		/* class request */

#define FEATURE_ENDPOINT_HALT	0
#define FEATURE_REMOTE_WAKEUP	1

#define DESC_DEVICE				1
#define DESC_CONFIGURATION		2
#define DESC_STRING				3

/* what to do after a request */
typedef enum
{
	CTL_STALL,				/* unknown or invalid: stall endpoint 0 */
	CTL_STATUS_IN,			/* no data stage: send the zero-length status */
	CTL_STATUS_OUT,			/* data was sent: take the host's zero-length status */
} CTL_NEXT;

/*-- descriptors (one byte per element) -------------------------------------*/
static const unsigned char devDesc[18] =
{
	18, DESC_DEVICE,
	0x01, 0x01,				/* bcdUSB, as Neuros reported it */
	0, 0, 0,				/* class, subclass, protocol: per interface */
	16,						/* endpoint 0 packet size */
	0x51, 0x04,				/* vendor 0451 */
	0x09, 0x54,				/* product 5409 */
	0x01, 0x00,				/* bcdDevice */
	1, 2, 3,				/* manufacturer, product, serial strings */
	1						/* configurations */
};

static const unsigned char cfgDesc[32] =
{
	/* configuration */
	9, DESC_CONFIGURATION, 32, 0,
	1,						/* interfaces */
	1,						/* configuration value */
	4,						/* string */
	0xE0,					/* self powered, remote wakeup */
	0,						/* max power */
	/* interface: mass storage, SCSI, bulk only */
	9, 4, 0, 0, 2, 0x08, 0x06, 0x50, 6,
	/* bulk OUT 2, bulk IN 2, 64 bytes */
	7, 5, 0x02, 2, 64, 0, 0,
	7, 5, 0x82, 2, 64, 0, 0
};

static const unsigned char langDesc[4] = { 4, DESC_STRING, 0x09, 0x04 };	/* English (US) */

/* Strings 1, 2, 4, 5, 6 (3 is the serial number). */
static const char * const strings[7] =
{
	NULL,
	"Digital Innovations",
	"NEUROS Digital Audio Device",
	NULL,
	"No Security Support",
	"Human Interface",
	"Mass Storage Class"
};

/*-- state ------------------------------------------------------------------*/
USB_EpObj			usb_EpObjIn0, usb_EpObjOut0;
unsigned short		bResetFlag;				/* tested and cleared by USB_msc.c */
Uint16				USB_maxLUN[2] = { 0, 0 };	/* word 1: logical units - 1 (USB_main.c) */
extern USB_EpHandle	hEpObjArray[];

static USB_SetupStruct	setup;
static Uint16			config = 0;			/* TI C does not zero globals */
static Uint16			ep0buf[2 + 126];	/* word 0 + the longest string descriptor */

/*-- helpers ----------------------------------------------------------------*/
// Send len bytes from ep0buf (already filled from word 1), at most what the
// host asked for. No zero-length packet when the host gets exactly what it
// asked for.
#pragma CODE_SECTION(sendBuf, ".usb_code")
static CTL_NEXT sendBuf(Uint16 len)
{
	if(len > setup.wLength) len = setup.wLength;
	USB_postTransaction(&usb_EpObjIn0, len, ep0buf,
						len == setup.wLength ? USB_IOFLAG_NOSHORT : USB_IOFLAG_NONE);
	return CTL_STATUS_OUT;
}

// Pack bytes into ep0buf, low byte first.
#pragma CODE_SECTION(packBytes, ".usb_code")
static void packBytes(const unsigned char * b, Uint16 n)
{
	Uint16 i;
	for(i = 0; i < n; i++)
	{
		if(i & 1) ep0buf[1 + (i >> 1)] |= (b[i] & 0xFF) << 8;
		else      ep0buf[1 + (i >> 1)]  =  b[i] & 0xFF;
	}
}

#pragma CODE_SECTION(sendBytes, ".usb_code")
static CTL_NEXT sendBytes(const unsigned char * b, Uint16 n)
{
	packBytes(b, n);
	return sendBuf(n);
}

#pragma CODE_SECTION(sendWord, ".usb_code")
static CTL_NEXT sendWord(Uint16 v, Uint16 n)
{
	ep0buf[1] = v;
	return sendBuf(n);
}

// Serial number: the four die ID words of the DSP, read through data
// address 0x2A (write the word number, read the word), as hex digits from
// word 3 down, each digit preceded by '0'. That is the serial the player
// has always reported, so device paths on the host stay the same.
#pragma CODE_SECTION(serialChars, ".usb_code")
static void serialChars(Uint16 * dst)
{
	volatile unsigned int * dieId = (volatile unsigned int *)0x2A;
	int w, d;
	Uint16 v;

	for(w = 3; w >= 0; w--)
	{
		*dieId = w;
		v = *dieId;
		for(d = 3; d >= 0; d--)
		{
			Uint16 n = (v >> (4 * d)) & 0xF;
			*dst++ = '0';
			*dst++ = n < 10 ? '0' + n : 'A' + n - 10;
		}
	}
}

// String descriptor: header, then one 16-bit unit per character.
#pragma CODE_SECTION(sendString, ".usb_code")
static CTL_NEXT sendString(Uint16 index)
{
	Uint16 n = 0;

	if(index == 3)
	{
		serialChars(&ep0buf[2]);
		n = 32;
	}
#ifdef RTSCMP_SELFTEST
	else if(index >= 230 && index <= 241)
	{	// test build: our run-time helpers against TI's (RTSCMP_test.c),
		// slice = language ID
		extern unsigned short RTSCMP_slice(unsigned short, unsigned short, unsigned short *);
		n = RTSCMP_slice(index - 230, setup.wIndex, &ep0buf[2]);
		if(n == 0) return CTL_STALL;
	}
#endif
#ifdef SRC_SELFTEST
	else if(index >= 210 && index <= 220)
	{	// test build: converter output (SRC_test.c), slice = language ID
		extern unsigned short SRC_irSlice(unsigned short, unsigned short, unsigned short *);
		n = SRC_irSlice(index - 210, setup.wIndex, &ep0buf[2]);
		if(n == 0) return CTL_STALL;
	}
#endif
#ifdef EQ_SELFTEST
	else if(index >= 200)
	{	// test build: TI EQ impulse response, configuration index - 200,
		// 30-sample slice chosen by the language ID (EQ_test.c)
		extern unsigned short EQ_irSlice(unsigned short, unsigned short, unsigned short *);
		n = EQ_irSlice(index - 200, setup.wIndex, &ep0buf[2]);
		if(n == 0) return CTL_STALL;
	}
#endif
#ifdef RTS_SELFTEST
	else if(index == 4)
	{	// test build: "RTS PASS" and the number of cases in hex
		extern unsigned long rtsTestCases;
		extern unsigned short rtsTestPassed;
		static const char head[] = "RTS PASS ";
		int d;
		while(head[n]) { ep0buf[2 + n] = head[n]; n++; }
		if(!rtsTestPassed) { ep0buf[2 + 4] = '?'; ep0buf[2 + 5] = '?'; }
		for(d = 7; d >= 0; d--)
		{
			Uint16 x = (Uint16)(rtsTestCases >> (4 * d)) & 0xF;
			ep0buf[2 + n++] = x < 10 ? '0' + x : 'A' + x - 10;
		}
	}
#endif
	else if(index < 7 && strings[index] != NULL)
	{
		const char * s = strings[index];
		while(s[n]) { ep0buf[2 + n] = s[n] & 0xFF; n++; }
	}
	else return CTL_STALL;

	ep0buf[1] = (DESC_STRING << 8) | (2 + 2 * n);
	return sendBuf(2 + 2 * n);
}

/*-- requests ---------------------------------------------------------------*/
#pragma CODE_SECTION(getDescriptor, ".usb_code")
static CTL_NEXT getDescriptor(void)
{
	switch(setup.wValue >> 8)
	{
	case DESC_DEVICE:
		// A host asking for 64 bytes first only needs the packet size:
		// give it the first 8 bytes, as the player always did.
		if(setup.wLength == 64)
		{
			packBytes(devDesc, 8);
			USB_postTransaction(&usb_EpObjIn0, 8, ep0buf, USB_IOFLAG_NOSHORT);
			return CTL_STATUS_OUT;
		}
		return sendBytes(devDesc, sizeof(devDesc));
	case DESC_CONFIGURATION:
		return sendBytes(cfgDesc, sizeof(cfgDesc));
	case DESC_STRING:
		if((setup.wValue & 0xFF) == 0) return sendBytes(langDesc, sizeof(langDesc));
		return sendString(setup.wValue & 0xFF);
	}
	return CTL_STALL;
}

#pragma CODE_SECTION(feature, ".usb_code")
static CTL_NEXT feature(USB_Boolean set)
{
	USB_EpHandle hEp;

	switch(setup.wValue)
	{
	case FEATURE_ENDPOINT_HALT:
		hEp = USB_epNumToHandle(USB0, setup.wIndex & 0xFF);
		if(hEp == NULL) return CTL_STALL;
		if(set) USB_stallEndpt(hEp);
		else    USB_clearEndptStall(hEp);
		return CTL_STATUS_IN;
	case FEATURE_REMOTE_WAKEUP:
		USB_setRemoteWakeup(USB0, set);
		return CTL_STATUS_IN;
	}
	return CTL_STALL;
}

#pragma CODE_SECTION(request, ".usb_code")
static CTL_NEXT request(void)
{
	Uint16 type = (setup.bmRequestType >> 5) & 3;		// 0 standard, 1 class
	Uint16 in = setup.bmRequestType & 0x80;
	USB_EpHandle hEp;

	if(type == 1)
	{
		if(in && setup.bRequest == REQ_MSC_GET_MAX_LUN) return sendWord(USB_maxLUN[1], 1);
		return CTL_STALL;			// including Bulk-Only Mass Storage Reset, as before
	}
	if(type != 0) return CTL_STALL;

	if(in) switch(setup.bRequest)
	{
	case REQ_GET_STATUS:
		switch(setup.bmRequestType & 0x1F)
		{
		case 0:		// device: self powered, remote wakeup
			return sendWord(((Uint16)USB_getRemoteWakeupStat(USB0) << 1) | 1, 2);
		case 1:		// interface
			return sendWord(0, 2);
		case 2:		// endpoint: halted?
			hEp = USB_epNumToHandle(USB0, setup.wIndex & 0xFF);
			return sendWord(hEp != NULL && USB_getEndptStall(hEp) ? 1 : 0, 2);
		}
		return CTL_STALL;
	case REQ_GET_DESCRIPTOR:
		return getDescriptor();
	case REQ_GET_CONFIGURATION:
		return sendWord(config, 1);
	}
	else switch(setup.bRequest)
	{
	case REQ_CLEAR_FEATURE:
		return feature(USB_FALSE);
	case REQ_SET_FEATURE:
		return feature(USB_TRUE);
	case REQ_SET_ADDRESS:
		USB_setDevAddr(USB0, setup.wValue & 0x7F);
		return CTL_STATUS_IN;
	case REQ_SET_CONFIGURATION:
		if(setup.wValue > 1) return CTL_STALL;
		config = setup.wValue;
		USB_setConfiguration(USB0, config);
		return CTL_STATUS_IN;
	}
	// Set Descriptor, Get/Set Interface, Sync Frame: not supported (as before).
	return CTL_STALL;
}

/*-- task -------------------------------------------------------------------*/
#pragma CODE_SECTION(USB_ctl_handler, ".usb_code")
void USB_ctl_handler(void)
{
	USB_EVENT_MASK ev;

	for(;;)
	{
		SEM_pend(SEM_usbCtl, SYS_FOREVER);
		ev = USB_getEvents(&usb_EpObjOut0) | USB_getEvents(&usb_EpObjIn0);

		if(ev & USB_EVENT_RESET)
		{
			bResetFlag = 1;
			USB_abortAllTransaction(USB0);
			config = 0;
			USB_setParams(USB0, hEpObjArray, 0);
		}

		if(ev & USB_EVENT_SETUP)
		{
			USB_getSetupPacket(USB0, &setup);
			switch(request())
			{
			case CTL_STALL:
				USB_stallEndpt(&usb_EpObjOut0);
				USB_stallEndpt(&usb_EpObjIn0);
				break;
			case CTL_STATUS_IN:
				USB_postTransaction(&usb_EpObjIn0, 0, NULL, USB_IOFLAG_NONE);
				break;
			case CTL_STATUS_OUT:
				USB_postTransaction(&usb_EpObjOut0, 0, NULL, USB_IOFLAG_NONE);
				break;
			}
		}
		USB_stackassert(USB_CTL_HANDLER);
	}
}

#pragma CODE_SECTION(USB_ctl_config, ".usb_code")
void USB_ctl_config(void)
{
	if(USB_initEndptObj(USB0, &usb_EpObjOut0, USB_OUT_EP0, USB_CTRL, 16,
						USB_EVENT_RESET | USB_EVENT_SETUP | USB_EVENT_SUSPEND |
						USB_EVENT_RESUME | USB_EVENT_EOT,
						(USB_EVENT_ISR)FXN_USB_ctl_handler) == USB_FALSE)
		SYS_die(USB_CTL_CONFIG);
	if(USB_initEndptObj(USB0, &usb_EpObjIn0, USB_IN_EP0, USB_CTRL, 16,
						USB_EVENT_EOT, (USB_EVENT_ISR)FXN_USB_ctl_handler) == USB_FALSE)
		SYS_die(USB_CTL_CONFIG2);
}

// Event callbacks (run in the USB task): wake the control / storage task.
#pragma CODE_SECTION(FXN_USB_ctl_handler, ".usb_code")
void FXN_USB_ctl_handler(void)
{
	SEM_post(SEM_usbCtl);
}

#pragma CODE_SECTION(FXN_USB_msc_handler, ".usb_code")
void FXN_USB_msc_handler(void)
{
	SEM_post(SEM_usbEp2);
}
