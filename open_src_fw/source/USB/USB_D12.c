/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides the D12 chip support.
///
/// <B>REVISION</B>
/// @li 10/09/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../system/sys_main.h"
#include "../message/message.h"
#include "usb.h"


/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
static unsigned short d12Cmd, d12DataIdx;

#ifdef _USBTRAFFIC_MONITOR
ULONG USB_TxCount, USB_RxCount;
#endif

/*-- FUNCTIONS --------------------------------------------------------------*/

#pragma CODE_SECTION(USB_isr, ".usb_code")
///
/// D12 interrupt handle.
///
void USB_isr( void )
{
	// workable. 4:11PM 01/07
	if(SEM_count(SEM_usb) < 0x7ff0) SEM_ipost(SEM_usb);
	
	//if(SEM_count(SEM_usb) < 4) SEM_ipost(SEM_usb);
}

#pragma CODE_SECTION(D12_WR_CMD, ".usb_code")
void D12_WR_CMD(unsigned short Word) 
{
	d12Cmd = Word & 0xFF;
	d12DataIdx = 0;
	CMD_port = Word;
	asm("\tRPT\t#65\n\tNOP");
}  

#pragma CODE_SECTION(D12_WR_DATA, ".usb_code")
void D12_WR_DATA(unsigned short Word) 
{
	// bobris: Set Mode (0xF3), configuration byte: keep the clock running
	// and CLKOUT at full speed during USB suspend. The CPLD runs from
	// CLKOUT in USB mode; when the host suspends the bus (after an eject)
	// the D12 would otherwise drop CLKOUT to its ~30 kHz LazyClock and the
	// player freezes until reset.
	if(d12Cmd == 0xF3 && d12DataIdx == 0) Word |= 0x0006;
	d12DataIdx++;
	DATA_port = Word;
	asm("\tRPT\t#60\n\tNOP");
#ifdef _USBTRAFFIC_MONITOR							
	USB_TxCount++;
#endif
}  

#pragma CODE_SECTION(D12_RD_DATA, ".usb_code")									
unsigned short D12_RD_DATA() 
{
	unsigned short  Word;

	Word = (DATA_port&0xff);
	asm("\tRPT\t#60\n\tNOP");

#ifdef _USBTRAFFIC_MONITOR							
	USB_RxCount++;
#endif
	
	return Word;
}  

#pragma CODE_SECTION(D12_RD_CMD, ".usb_code")
#if 1
// Only for satisfying TI library usb54x.lib global symbol needs.
// The original library component file usb_drv_io.obj that contains
// four D12 RD/WR functions has been deleted from TI library usb54x.lib.
unsigned short D12_RD_CMD() 
{
	unsigned short Word;

	Word = (CMD_port&0xff);
   	return(Word);
}
#endif

#pragma CODE_SECTION(D12_initClock, ".usb_code")	
void D12_initClock() 
{
	int i = CODEC_CLKSRC;	// select 12 MHz clock
	CPLD_CLKCTRL = 0x0000;
}

#pragma CODE_SECTION(D12_stopClock, ".usb_code")
void D12_stopClock()
{
	unsigned short temp;

	temp = CPLD_CLKCTRL;
	asm(" nop");
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
