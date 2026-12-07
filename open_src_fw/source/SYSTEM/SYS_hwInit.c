/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides system hardware initialization functions.
///
/// <B>REVISION</B>
/// @li 09/24/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/20/2004 M.GAO	<br>
///		Run HDD_bpIsr to detect 2.0 USB cable upon startup.
/// @li 01/29/2004 M.GAO	<br>
///		Added system hidden feature support.
///	@li 03/25/2004 M.GAO	<br>
///		Initializes diskDB module at power up.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "sys_hardware.h"
#include "sys_main.h"
#include "../keyboard/keyboard.h"
#include "../lcd/lcd.h"
#include "../db/db.h"
#include "../menu/menu.h"
#include "../battery/battery.h"
#include "rtc_inc.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
static void _SPIinit(void);

/*-- STATIC DATA ------------------------------------------------------------*/
BKPK_TYPE		bkpkType;
RTCTYPE			rtcType;

/*-- GLOBAL DATA ------------------------------------------------------------*/

///
/// System global status flag, access shall all be though macros defined in
/// sys_main.h.
unsigned int	sysFlag1;
unsigned int    sysFlag2;
unsigned int	sysHFswitch;

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(SYS_hwInit, ".sram0_resident")
///
/// Function initializes all system hardware modules.
/// 
void SYS_hwInit( void )
{	
	sysFlag1 = sysFlag2 = sysHFswitch = 0;
	
	// Set up backpack type.
	rtcType = RTC_SM8578BV;
	if ((HDD_ID==0xA015)||(HDD_ID==0xA016)) bkpkType = BKPK_HDD10;
	else if ((HDD_ID==0xA017)||(HDD_ID==0xA018)) 
	{
		bkpkType = BKPK_HDD20;
		rtcType  = RTC_PSOC;
		//IMR 	|= EXT0_INT;
	}
	else bkpkType = BKPK_SMALL;
	
	// Run ISR once in case interrupt has been missed.
	HDD_bpIsr();

    // Initialize McBSP2 as general purpose IO.
    SPSA2 = SPCR1;
	SPACC2 = 0x0000; /* disable Rx */
	
	SPSA2 = SPCR2;
	SPACC2 = 0x0000; /* disable Tx */
	
	SPSA2 = PCR;
	SPACC2 = 0x3000; /* enable general purpose I/O */
	
	_SPIinit();
	CODEC_init();
	RTC_init();

	// Reset random number generator.
	// use current time's second as seed
	srand(RTC__spi(RTC_SPIRD,SECOND_ADDR + RTCRD));

	GEN_memInit();
    
    SYS_loadParams();
    SYS_diskDbInit();
    
    BAT_init();
    TMR_init();
}

#pragma CODE_SECTION(_SPIinit, ".sram0_resident")
static void _SPIinit(void)
{
	int PortVar;

	asm (" ssbx XF");		// disable the EEPROM;
	PortVar = SPI_CLK;		// clear SPI clock
	PortVar = SPI_DATA;		// clear the DATA line, set to input.
	PortVar = TUNER_DAT;	// clear the DATA line on the tuner to set to input
	CODEC_EN = 0x0;			// set codec enable to disable
	
	PortVar = RTC_EN;		// clear RTC enable., RTC active high
	PortVar = TUNER_WR;		// put tuner in read mode.
	PortVar = CPLD_EN;
	PortVar = TUNER_CLK;	// make sure tuner clock is disabled.
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
