/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides function to erase given block.
///
/// <B>REVISION</B>
/// @li 10/07/2003 M.GAO	<br>
///     Initial creation.
/// @li 06/07/2004 M.GAO	<br>
///		256MB chip needs a wider address space.

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "nand.h"
#include "nand_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(NAND__eraseBlock, ".nand_code")
///
/// Function erases specified physical block.
///
/// @param phyBlock
///				NAND physical block number.
/// @return
///				TRUE if block successfully erased, otherwise FALSE.
///
BOOL NAND__eraseBlock( unsigned short phyBlock )
{
	unsigned long	columnAddr;
	unsigned short 	temp;
	unsigned char 	addr_9_16;
	unsigned char 	addr_17_24;
	unsigned char 	addr_25_27;
	
	NAND_assert(phyBlock < NAND_BLOCK_CNT, NAND__ERASEBLOCK);

	NAND_WAIT4READY(temp);	

	// remove write protection
	//CPLD_nWP = 0;

	// Assert CLE: write to the port will set CLE to HIGH
	CPLD_CLE = 0;

	// NAND chip 0, write to the port will enable CE0
	CPLD_CE0 = 0;

	// Form the column address on whole blocks
	columnAddr = (unsigned long)phyBlock << 15;

	// Parse the column address
	addr_9_16 =  (unsigned char)((columnAddr >>  9) & 0xFF);
	addr_17_24 = (unsigned char)((columnAddr >> 17) & 0xFF);
	addr_25_27 = (unsigned char)((columnAddr >> 25) & 0x07);

	// send 1st byte of 'Auto Block Erase' command
	CPLD_RDWR = NAND_CMD__AUTO_BLOCK_ERASE1;

	// Deassert CLE: read from the port will reset CLE to LOW
	temp = CPLD_CLE;

	// Assert ALE, TBD by cpld code
	CPLD_ALE = 0;

	// send address to NAND chip
	CPLD_RDWR = addr_9_16;
	CPLD_RDWR = addr_17_24;
	CPLD_RDWR = addr_25_27;

	// Deassert ALE, TBD by cpld code
	temp = CPLD_ALE;

	// Assert CLE: write to the port will set CLE to HIGH
	CPLD_CLE = 0;
	
	// send 2nd byte of 'Auto Block Erase' command
	CPLD_RDWR = NAND_CMD__AUTO_BLOCK_ERASE2;

	// Deassert CLE: read from the port will reset CLE to LOW
	temp = CPLD_CLE;

	// Wait for Ready/#Busy signal (input on D0) goes to HIGH.
	NAND_WAIT4READY(temp);

	// Assert CLE: write to the port will set CLE to HIGH
	CPLD_CLE = 0;
	
	// send 'Status Read (1)' command 
	CPLD_RDWR = NAND_CMD__STATUS_READ1;

	// Deassert CLE: read from the port will reset CLE to LOW
	temp = CPLD_CLE;

	// Restore write protection 
	//temp = CPLD_nWP;

	// Read status data 
	temp = CPLD_RDWR;

	// Deassert CE, read from the port will disable CE0
	addr_9_16 = CPLD_CE0;
		
	if ( (temp & 0x0001 ) == 0 ) 
	{
		/* Erase pass. */
		return (TRUE);
	}	
	else 
	{
		/* Erase fail. */
		return (FALSE);
	}
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
