/*****************************************************************************
 * USB_d12drv.c -- bobris: driver for the Philips PDIUSBD12, replacing the
 * TI usb54x.lib. Implements the USB_* calls the Neuros USB code uses
 * (prototypes in usb_dev.h), written from the PDIUSBD12 data sheet.
 *
 * Why: the library moved one byte per function call and took about 175 us
 * per 64-byte packet, which held USB storage to 300-450 kB/s. Here the
 * packet loops are tight, and both buffers of the D12 main endpoint are
 * used (the host can take/send the next packet while this one is handled).
 *
 * Rules:
 * - Only USB_task (the USB_isr_handler task) talks to the D12, apart from
 *   connect/disconnect. USB_postTransaction and the stall calls only change
 *   the endpoint state (with task switching disabled) and wake USB_task.
 * - Buffers as before: word 0 is not transferred (an OUT transaction stores
 *   its byte count there), data from word 1, two bytes per word, low byte
 *   first. USB_IOFLAG_LNK passes a USB_DataStruct list (each node's buffer
 *   again starts at word 1); with USB_IOFLAG_CAT the nodes form one stream.
 * - An IN transaction is done when its last packet is in the D12 (the D12
 *   sends its buffers in order); an OUT transaction when ByteCnt bytes or a
 *   short packet have arrived.
 * - Each endpoint interrupt (successful transaction status) stands for one
 *   packet, as in the TI library; the D12 interrupts again for a second one.
 *   (Adding one more for "previous status not read" over-counted: an empty
 *   buffer was read as data.)
 * - IN: packets in the D12 not yet sent are counted (+1 per packet written,
 *   -1 per interrupt); a packet is written only when fewer than the
 *   endpoint's buffers are in use and Select Endpoint says the buffer is
 *   empty. Select Endpoint alone let a packet overwrite one still waiting in
 *   the main endpoint (a 512-byte read arrived as 448 bytes + the CSW).
 * - OUT: packets waiting in the D12 are counted per interrupt; one is read
 *   only when Select Endpoint also reports the buffer full (as the TI
 *   library, which waits for that).
 * - Each D12 access is followed by the same ~0.5 us gap as the original
 *   D12_* helpers (the D12 needs 500 ns between accesses).
 *****************************************************************************/
#include <std.h>
#include <tsk.h>
#include <sem.h>
#include "../system/sys_hardware.h"
#include "usb.h"
#include "usb_assert.h"

/*-- D12 commands -----------------------------------------------------------*/
#define D12_SELECT_EP		0x00	/* + endpoint index; read: bit0 full, bit1 stalled */
#define D12_LAST_STATUS		0x40	/* + index, read: last transaction status */
#define D12_SET_EP_STATUS	0x40	/* + index, write: bit0 stall */
#define D12_SET_ADDRESS		0xD0
#define D12_SET_EP_ENABLE	0xD8
#define D12_SET_MODE		0xF3
#define D12_READ_IRQ		0xF4
#define D12_RW_BUFFER		0xF0
#define D12_ACK_SETUP		0xF1
#define D12_CLEAR_BUFFER	0xF2
#define D12_VALIDATE		0xFA

/* Set Mode configuration byte: connected = SoftConnect, clock running, no
** LazyClock (0x16); disconnected as the TI library (0x0E). Only this byte is
** written; the clock division byte keeps its power-on value (the CPLD runs
** from the D12 clock in USB mode). The TI library connected with 0x1E: bit 3
** ("interrupt mode") also interrupts on every NAK, i.e. continuously while the
** host polls an endpoint that has nothing ready. That flood kept USB_task
** busy (the library only worked with the storage task above it), so it is
** off: interrupts come only for completed transfers. */
#define D12_MODE_CONNECT	0x16
#define D12_MODE_DISCONNECT	0x0E

#define NEP		6					/* D12 endpoint indexes: 2n = OUT n, 2n+1 = IN n */

/* the gap after a command / a data byte (as D12_WR_CMD / D12_WR_DATA) */
#define CMD_GAP()	asm("\tRPT\t#65\n\tNOP")
#define DATA_GAP()	asm("\tRPT\t#60\n\tNOP")

typedef struct
{
	USB_EpHandle	hEp;			/* registered endpoint object, or NULL */
	unsigned short	active;			/* a transaction is posted and not done */
	unsigned short	stalled;
	unsigned short	pkts;			/* OUT: packets waiting in the D12 */
	unsigned short	busy;			/* IN: packets in the D12 not yet sent */
	unsigned short	flags;
	unsigned short	left;			/* bytes still to move */
	unsigned short	got;			/* OUT: bytes received */
	unsigned short	zlp;			/* IN: a zero-length packet is still to send */
	unsigned short	lastFull;		/* IN: the last packet written was full size */
	Uint16 *		start;			/* OUT: word 0 of the buffer (gets the count) */
	Uint16 *		p;				/* current word */
	unsigned short	hi;				/* 0: next byte is the low byte of *p */
	unsigned short	nodeLeft;		/* LNK: bytes left in this node */
	USB_DataStruct *node;			/* LNK: next node */
} D12_EP;

static D12_EP			d12ep[NEP];
static USB_SetupStruct	d12setup;
static USB_Boolean		d12remoteWakeup;
static unsigned short	d12configured;

/*-- low level --------------------------------------------------------------*/
#pragma CODE_SECTION(d12Cmd, ".usb_code")
static void d12Cmd(unsigned short c)
{
	CMD_port = c;
	CMD_GAP();
}

#pragma CODE_SECTION(d12Write, ".usb_code")
static void d12Write(unsigned short d)
{
	DATA_port = d;
	DATA_GAP();
}

#pragma CODE_SECTION(d12Read, ".usb_code")
static unsigned short d12Read(void)
{
	unsigned short d = DATA_port & 0xFF;
	DATA_GAP();
	return d;
}

#pragma CODE_SECTION(epIndex, ".usb_code")
#define EP_BUFS(idx)	(((idx) >> 1) == 2 ? 2 : 1)	/* main endpoint: double buffered */

static unsigned short epIndex(USB_EpHandle hEp)
{
	unsigned short n = (unsigned short)hEp->EpNum;
	return (n & 7) * 2 + ((n & 8) ? 1 : 0);
}

#pragma CODE_SECTION(d12Select, ".usb_code")
static unsigned short d12Select(unsigned short idx)
{
	d12Cmd(D12_SELECT_EP + idx);
	return d12Read();
}

/*-- packets ----------------------------------------------------------------*/
#pragma CODE_SECTION(nextNode, ".usb_code")
// LNK: move to the next node when this one is used up.
static void nextNode(D12_EP *e)
{
	while(e->nodeLeft == 0 && e->node != NULL)
	{
		e->p = e->node->pBuffer + 1;
		e->hi = 0;
		e->nodeLeft = e->node->Bytes;
		e->node = (e->flags & USB_IOFLAG_CAT) ? e->node->pNextBuffer : NULL;
	}
}

#pragma CODE_SECTION(writePacket, ".usb_code")
// IN: write the next packet of endpoint idx into the selected D12 buffer.
static void writePacket(unsigned short idx, D12_EP *e)
{
	unsigned short	max = e->hEp->MaxPktSiz;
	unsigned short	n = (e->left < max) ? e->left : max;
	unsigned short	k;

	d12Cmd(D12_RW_BUFFER);
	d12Write(0);
	d12Write(n);

	if(!(e->flags & USB_IOFLAG_LNK) && e->hi == 0)
	{
		// fast path: whole words
		Uint16 *		p = e->p;
		unsigned short	w;
		for(k = n >> 1; k; k--)
		{
			w = *p++;
			DATA_port = w & 0xFF;
			DATA_GAP();
			DATA_port = w >> 8;
			DATA_GAP();
		}
		e->p = p;
		if(n & 1)
		{
			DATA_port = *e->p & 0xFF;
			DATA_GAP();
			e->hi = 1;
		}
	}
	else
	{
		for(k = 0; k < n; k++)
		{
			if(e->flags & USB_IOFLAG_LNK)
			{
				nextNode(e);
				if(e->nodeLeft == 0) { d12Write(0); continue; }	// list too short
				e->nodeLeft--;
			}
			if(e->hi) { d12Write(*e->p >> 8); e->p++; e->hi = 0; }
			else      { d12Write(*e->p & 0xFF); e->hi = 1; }
		}
	}
	d12Cmd(D12_VALIDATE);

	e->left -= n;
	e->lastFull = (n == max);
}

#pragma CODE_SECTION(readPacket, ".usb_code")
// OUT: read the selected D12 buffer into the transaction. Returns its length.
static unsigned short readPacket(D12_EP *e)
{
	unsigned short	n, k, take, d;

	d12Cmd(D12_RW_BUFFER);
	d12Read();
	n = d12Read();
	take = (n < e->left) ? n : e->left;

	if(e->hi == 0)
	{
		Uint16 *p = e->p;
		for(k = take >> 1; k; k--)
		{
			d = DATA_port & 0xFF;
			DATA_GAP();
			*p++ = d | ((DATA_port & 0xFF) << 8);
			DATA_GAP();
		}
		e->p = p;
		if(take & 1) { *e->p = d12Read(); e->hi = 1; }
	}
	else
	{
		for(k = 0; k < take; k++)
		{
			d = d12Read();
			if(e->hi) { *e->p = (*e->p & 0xFF) | (d << 8); e->p++; e->hi = 0; }
			else      { *e->p = d; e->hi = 1; }
		}
	}
	for(k = take; k < n; k++) d12Read();	// more than posted: dropped
	d12Cmd(D12_CLEAR_BUFFER);

	e->left -= take;
	e->got += take;
	return n;
}

#pragma CODE_SECTION(signal, ".usb_code")
static void signal(USB_EpHandle hEp, unsigned short ev)
{
	if(hEp == NULL || !(hEp->EventMask & ev)) return;
	hEp->EventFlag |= ev;
	if(hEp->Fxn) hEp->Fxn();
}

#pragma CODE_SECTION(service, ".usb_code")
// Move data for all posted transactions as far as the D12 buffers allow.
// Returns the endpoints whose transaction finished (bit per index).
static unsigned short service(void)
{
	unsigned short idx, done = 0;

	for(idx = 0; idx < NEP; idx++)
	{
		D12_EP *e = &d12ep[idx];

		if(!e->active || e->stalled || e->hEp == NULL) continue;

		if(idx & 1)
		{
			// IN: fill empty buffers
			unsigned short guard;
			// single buffer: Select Endpoint is reliable, resync the count
			if(e->busy && EP_BUFS(idx) == 1 && !(d12Select(idx) & 1)) e->busy = 0;
			for(guard = 0; guard < EP_BUFS(idx); guard++)
			{
				if(e->left == 0 && !e->zlp) break;
				if(e->busy >= EP_BUFS(idx)) break;
				if(d12Select(idx) & 1) break;			// full
				if(e->left == 0)
				{
					d12Cmd(D12_RW_BUFFER); d12Write(0); d12Write(0); d12Cmd(D12_VALIDATE);
					e->zlp = 0;
				}
				else
				{
					writePacket(idx, e);
					if(e->left == 0 && e->lastFull && !(e->flags & USB_IOFLAG_NOSHORT)) e->zlp = 1;
				}
				e->busy++;
				if(e->left == 0 && !e->zlp) { e->active = 0; done |= 1 << idx; break; }
			}
		}
		else
		{
			// OUT: empty the buffers that hold packets
			if(e->pkts == 0 && (d12Select(idx) & 1)) e->pkts = 1;
			while(e->pkts)
			{
				unsigned short n, w;
				// the buffer must show full (the TI library waits for it)
				for(w = 0; w < 200; w++) if(d12Select(idx) & 1) break;
				if(w == 200) { e->pkts = 0; break; }	// nothing there after all
				n = readPacket(e);
				e->pkts--;
				if(e->left == 0 || n < e->hEp->MaxPktSiz)
				{
					*e->start = e->got;
					e->active = 0;
					done |= 1 << idx;
					break;
				}
			}
		}
	}
	return done;
}

#pragma CODE_SECTION(abortEp, ".usb_code")
static void abortEp(unsigned short idx)
{
	d12ep[idx].active = 0;
	d12ep[idx].left = 0;
	d12ep[idx].zlp = 0;
}

#pragma CODE_SECTION(readSetup, ".usb_code")
// A SETUP packet is in EP0 OUT: read it, acknowledge it on both EP0 halves.
static void readSetup(void)
{
	unsigned short b[8], n, k;

	d12Select(0);
	d12Cmd(D12_RW_BUFFER);
	d12Read();
	n = d12Read();
	for(k = 0; k < 8; k++) b[k] = (k < n) ? d12Read() : 0;
	for( ; k < n; k++) d12Read();
	d12Select(0);
	d12Cmd(D12_ACK_SETUP);
	d12Cmd(D12_CLEAR_BUFFER);
	d12Select(1);
	d12Cmd(D12_ACK_SETUP);

	// A new SETUP ends whatever EP0 was doing; EP0 is unstalled by it.
	abortEp(0); abortEp(1);
	d12ep[0].stalled = d12ep[1].stalled = 0;
	d12ep[0].pkts = d12ep[1].busy = 0;

	d12setup.bmRequestType	= b[0];
	d12setup.bRequest		= b[1];
	d12setup.wValue			= b[2] | (b[3] << 8);
	d12setup.wIndex			= b[4] | (b[5] << 8);
	d12setup.wLength		= b[6] | (b[7] << 8);
	d12setup.New			= 1;
}

/*-- the interrupt task -----------------------------------------------------*/
#pragma CODE_SECTION(USB_task, ".usb_code")
///
/// Called by USB_isr_handler for each D12 interrupt (and each post). Runs
/// until the D12 has nothing pending, so its interrupt line goes inactive
/// (the DSP interrupt is edge triggered).
///
void USB_task(void)
{
	for(;;)
	{
		unsigned short ir, done, idx;
		unsigned short setup = 0, reset = 0;

		d12Cmd(D12_READ_IRQ);
		ir = d12Read();
		ir |= d12Read() << 8;

		if(ir & 0x40)
		{
			// bus reset: everything stops
			for(idx = 0; idx < NEP; idx++)
			{
				abortEp(idx);
				d12ep[idx].stalled = 0;
				d12ep[idx].pkts = d12ep[idx].busy = 0;
			}
			reset = 1;
		}
		for(idx = 0; idx < NEP; idx++)
		{
			if(ir & (1 << idx))
			{
				D12_EP *		e = &d12ep[idx];
				unsigned short	st, n;

				d12Cmd(D12_LAST_STATUS + idx);
				st = d12Read();
				if(idx == 0 && (st & 0x20)) { setup = 1; continue; }
				// a packet was received / sent (bit 0, no error code)
				if(!(st & 0x01) || (st & 0x1E)) continue;
				n = 1;
				if(idx & 1) e->busy = (e->busy > n) ? e->busy - n : 0;
				else
				{
					e->pkts += n;
					if(e->pkts > EP_BUFS(idx)) e->pkts = EP_BUFS(idx);
				}
			}
		}
		if(setup) readSetup();

		done = service();

		// Events in endpoint order: EP0 (control task) before EP2.
		if(reset)
		{
			for(idx = 0; idx < NEP; idx++) signal(d12ep[idx].hEp, USB_EVENT_RESET);
		}
		if(setup) signal(d12ep[0].hEp, USB_EVENT_SETUP);
		for(idx = 0; idx < NEP; idx++)
			if(done & (1 << idx)) signal(d12ep[idx].hEp, USB_EVENT_EOT);

		if((ir & 0xFF) == 0 && done == 0) break;
	}
}

/*-- API --------------------------------------------------------------------*/
#pragma CODE_SECTION(USB_init, ".usb_code")
USB_Boolean USB_init(void)
{
	unsigned short idx;
	for(idx = 0; idx < NEP; idx++)
	{
		abortEp(idx);
		d12ep[idx].hEp = NULL;
		d12ep[idx].stalled = 0;
		d12ep[idx].pkts = d12ep[idx].busy = 0;
	}
	d12setup.New = 0;
	d12remoteWakeup = USB_FALSE;
	d12configured = 0;
	return USB_TRUE;
}

#pragma CODE_SECTION(USB_initEndptObj, ".usb_code")
USB_Boolean USB_initEndptObj(USB_DevNum DevNum, USB_EpHandle hEp, USB_EpNum EpNum,
							 USB_XferType XferType, Uint16 MaxPktSiz, Uint16 EvMsk,
							 USB_EVENT_ISR Fxn)
{
	unsigned short idx;

	hEp->EpNum		= EpNum;
	hEp->XferType	= XferType;
	hEp->MaxPktSiz	= MaxPktSiz;
	hEp->EventMask	= EvMsk;
	hEp->Fxn		= Fxn;
	hEp->EventFlag	= 0;
	idx = epIndex(hEp);
	if(idx >= NEP) return USB_FALSE;
	TSK_disable();
	d12ep[idx].hEp = hEp;
	abortEp(idx);
	TSK_enable();
	return USB_TRUE;
}

#pragma CODE_SECTION(USB_setParams, ".usb_code")
USB_Boolean USB_setParams(USB_DevNum DevNum, USB_EpHandle hEpObj[], Uchar PSofTmrCnt)
{
	unsigned short ii;

	TSK_disable();
	for(ii = 0; hEpObj[ii] != NULL; ii++)
	{
		unsigned short idx = epIndex(hEpObj[ii]);
		if(idx < NEP) { d12ep[idx].hEp = hEpObj[ii]; abortEp(idx); }
	}
	TSK_enable();
	return USB_TRUE;
}

#pragma CODE_SECTION(USB_connectDev, ".usb_code")
void USB_connectDev(USB_DevNum DevNum)
{
	TSK_disable();
	d12Cmd(D12_READ_IRQ);			// drop anything pending
	d12Read();
	d12Read();
	d12Cmd(D12_SET_MODE);
	d12Write(D12_MODE_CONNECT);
	TSK_enable();
}

#pragma CODE_SECTION(USB_disconnectDev, ".usb_code")
void USB_disconnectDev(USB_DevNum DevNum)
{
	TSK_disable();
	d12Cmd(D12_SET_MODE);
	d12Write(D12_MODE_DISCONNECT);
	TSK_enable();
}

#pragma CODE_SECTION(USB_postTransaction, ".usb_code")
USB_Boolean USB_postTransaction(USB_EpHandle hEp, Uint16 ByteCnt, void *Data, USB_IOFLAGS Flags)
{
	unsigned short	idx = epIndex(hEp);
	D12_EP *		e = &d12ep[idx];

	if(idx >= NEP) return USB_FALSE;

	TSK_disable();
	e->flags	= Flags;
	e->left		= ByteCnt;
	e->got		= 0;
	e->hi		= 0;
	e->lastFull	= 0;
	e->nodeLeft	= 0;
	e->node		= NULL;
	if(Flags & USB_IOFLAG_LNK)
	{
		e->node	= (USB_DataStruct *)Data;
		e->p	= NULL;
		e->start = NULL;
	}
	else
	{
		e->start = (Uint16 *)Data;
		e->p	 = (Data != NULL) ? (Uint16 *)Data + 1 : NULL;
	}
	if(e->start == NULL) e->start = &e->got;	// OUT count goes nowhere
	// IN with nothing to send: one zero-length packet.
	e->zlp		= ((idx & 1) && ByteCnt == 0) ? 1 : 0;
	e->active	= 1;
	hEp->EventFlag &= ~USB_EVENT_EOT;
	TSK_enable();

	SEM_post(SEM_usb);			// USB_task moves the data
	return USB_TRUE;
}

#pragma CODE_SECTION(USB_isTransactionDone, ".usb_code")
USB_Boolean USB_isTransactionDone(USB_EpHandle hEp)
{
	return d12ep[epIndex(hEp)].active ? USB_FALSE : USB_TRUE;
}

#pragma CODE_SECTION(USB_bytesRemaining, ".usb_code")
USB_BYTE_COUNT USB_bytesRemaining(USB_EpHandle hEp)
{
	return d12ep[epIndex(hEp)].left;
}

#pragma CODE_SECTION(USB_abortTransaction, ".usb_code")
USB_Boolean USB_abortTransaction(USB_EpHandle hEp)
{
	TSK_disable();
	abortEp(epIndex(hEp));
	TSK_enable();
	return USB_TRUE;
}

#pragma CODE_SECTION(USB_abortAllTransaction, ".usb_code")
USB_Boolean USB_abortAllTransaction(USB_DevNum DevNum)
{
	unsigned short idx;
	TSK_disable();
	for(idx = 0; idx < NEP; idx++) abortEp(idx);
	TSK_enable();
	return USB_TRUE;
}

#pragma CODE_SECTION(USB_getEvents, ".usb_code")
USB_EVENT_MASK USB_getEvents(USB_EpHandle hEp)
{
	USB_EVENT_MASK ev;
	TSK_disable();
	ev = hEp->EventFlag;
	hEp->EventFlag = 0;
	TSK_enable();
	return ev;
}

#pragma CODE_SECTION(USB_peekEvents, ".usb_code")
USB_EVENT_MASK USB_peekEvents(USB_EpHandle hEp)
{
	return hEp->EventFlag;
}

#pragma CODE_SECTION(USB_getSetupPacket, ".usb_code")
USB_Boolean USB_getSetupPacket(USB_DevNum DevNum, USB_SetupStruct *USB_Setup)
{
	TSK_disable();
	*USB_Setup = d12setup;
	d12setup.New = 0;
	TSK_enable();
	return USB_TRUE;
}

// Stall changes go to the D12 from USB_task's context only through these
// short command pairs; they are called from the control and storage tasks,
// so task switching is held off around them (USB_task must not be in the
// middle of a D12 command sequence).
#pragma CODE_SECTION(USB_stallEndpt, ".usb_code")
void USB_stallEndpt(USB_EpHandle hEp)
{
	unsigned short idx = epIndex(hEp);
	TSK_disable();
	d12ep[idx].stalled = 1;
	d12Cmd(D12_SET_EP_STATUS + idx);
	d12Write(1);
	TSK_enable();
}

#pragma CODE_SECTION(USB_clearEndptStall, ".usb_code")
void USB_clearEndptStall(USB_EpHandle hEp)
{
	unsigned short idx;
	if(hEp == NULL) return;
	idx = epIndex(hEp);
	TSK_disable();
	d12Cmd(D12_SET_EP_STATUS + idx);
	d12Write(0);
	d12ep[idx].stalled = 0;
	TSK_enable();
	SEM_post(SEM_usb);			// resume a transaction held by the stall
}

#pragma CODE_SECTION(USB_getEndptStall, ".usb_code")
USB_Boolean USB_getEndptStall(USB_EpHandle hEp)
{
	if(hEp == NULL) return USB_FALSE;
	return d12ep[epIndex(hEp)].stalled ? USB_TRUE : USB_FALSE;
}

#pragma CODE_SECTION(USB_epNumToHandle, ".usb_code")
USB_EpHandle USB_epNumToHandle(USB_DevNum DevNum, Uchar Endpt)
{
	// USB endpoint address: bit 7 = IN, bits 0-3 = number
	unsigned short idx = (Endpt & 0x0F) * 2 + ((Endpt & 0x80) ? 1 : 0);
	return (idx < NEP) ? d12ep[idx].hEp : NULL;
}

#pragma CODE_SECTION(USB_setDevAddr, ".usb_code")
void USB_setDevAddr(USB_DevNum DevNum, Uchar addr)
{
	TSK_disable();
	d12Cmd(D12_SET_ADDRESS);
	d12Write(0x80 | (addr & 0x7F));
	TSK_enable();
}

#pragma CODE_SECTION(USB_setConfiguration, ".usb_code")
void USB_setConfiguration(USB_DevNum DevNum, Uint16 ConfVal)
{
	TSK_disable();
	d12configured = ConfVal ? 1 : 0;
	d12Cmd(D12_SET_EP_ENABLE);
	d12Write(d12configured);
	TSK_enable();
}

#pragma CODE_SECTION(USB_setRemoteWakeup, ".usb_code")
void USB_setRemoteWakeup(USB_DevNum DevNum, USB_Boolean RmtWkpStat)
{
	d12remoteWakeup = RmtWkpStat;
}

#pragma CODE_SECTION(USB_getRemoteWakeupStat, ".usb_code")
USB_Boolean USB_getRemoteWakeupStat(USB_DevNum DevNum)
{
	return d12remoteWakeup;
}


// The USB task: runs USB_task whenever the D12 interrupt or a posted
// transaction wakes it.
#pragma CODE_SECTION(USB_isr_handler, ".usb_code")
void USB_isr_handler(void)
{
	for(;;)
	{
		SEM_pend(SEM_usb, SYS_FOREVER);
		USB_task();
		USB_stackassert(USB_ISR_HANDLER);
	}
}
