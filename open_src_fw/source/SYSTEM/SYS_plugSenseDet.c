/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides functions to detect power plug.
///
/// <B>REVISION</B>
/// @li 09/26/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "sys_hardware.h"
#include "sys_main.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(SYS_plugSenseDet, ".sram0_resident")
/// 
/// Function detects power plug.
///
void SYS_plugSenseDet( void )
{
	register volatile unsigned int *pPortSubAddr;
	register volatile unsigned int *pPortSubData; 
	long 	lTmp;
	
	// bobris: Xtra Gear > Charger = Ignore, for a plug sense line that
	// reads "plugged" with nothing connected: always run as on battery.
	if(SYS_isChargerIgnored())
	{
		SYS_powerNotPlugged();
		return;
	}
	
	switch (SYS_bkpkType())
	{
		default:

			/* Get the Sub-address register address. */
			pPortSubAddr = (unsigned int*)MCBSP_SPSA_ADDR(2);								
			/* Get the Sub-address Data register address. */
			pPortSubData = (unsigned int*)MCBSP_SPAD_ADDR(2);

			*pPortSubAddr = MCBSP_PCR_SUBADDR;
	
			/* Test PLUG_SENSE signal which is CLKRP bit (bit1) of PCR register */
			if((*pPortSubData & 0x0001))
			{
				SYS_powerPlugged();
			}
			else
			{
				SYS_powerNotPlugged();
			}
			
			break;
			
		case BKPK_HDD20:
		{
			unsigned short PSOC_Flags;
			
			// to detect plug sense, the pSoC charger flags must be read and interpreted.
			// the BATFLAGS register is read
			PSOC_Flags = RTC__spi(RTC_SPIRD, SPI_BATFLAGS + PSOCBATRD);
			//SPI_Write(RTC,RD_PTR,&lTmp, SPI_BATFLAGS + PSOCBATRD);
			//PSOC_Flags = lTmp>>16; // Data in high word.
			
			SYS_powerPlugged();
			if (PSOC_Flags & SDATAFLAGS_CHRGCOMPLETE){;}
			else if (PSOC_Flags & SDATAFLAGS_CHARGERRUNNING){;}
			else {SYS_powerNotPlugged();}
		}
	}
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
