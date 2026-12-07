/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module checks NAND chip ID and sets up NAND physical parameters.
///
/// <B>REVISION</B>
/// @li 10/07/2003 M.GAO	<br>
///     Initial creation.
/// @li 05/28/2004 M.GAO	<br>
///		Added 256MB chip support.

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "nand.h"
#include "nand_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
#define MAKER_SANDISK 	0x98

unsigned short gNandSize = 0;	// Will be set to DEVICE_64MB or DEVICE_128MB.
								// All access outside this file thru NAND_getSize()
#define NAND_setSize(size)	{ gNandSize = size; }

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(NAND__checkID, ".nandinit_code")
///
/// Function checks NAND flash ID and set up chip parameters.
///
/// @return 
///			TRUE if successfully retrieved chip ID, otherwise FALSE.
///
BOOL NAND__checkID( void )
{
	unsigned short temp0;
	
	NAND_WAIT4READY(temp0);
	
	// Assert CLE: write to the port will set CLE to HIGH
	CPLD_CLE = 0;	

	// NAND chip 0, write to the port will enable CE0
	CPLD_CE0 = 0;

	// send 'Read ID (1)' command 
	CPLD_RDWR = NAND_CMD__ID_READ1;

	// Deassert CLE: read from the port will reset CLE to LOW 
	temp0 = CPLD_CLE;

	// Assert ALE, TBD by cpld code 
	CPLD_ALE = 0;

	// send address to NAND chip 
	CPLD_RDWR = 0;
	CPLD_RDWR = 0;
	CPLD_RDWR = 0;
	CPLD_RDWR = 0;

	// Deassert ALE, TBD by cpld code 
	temp0 = CPLD_ALE;
	
	// Wait for Ready/#Busy signal (input on D0) goes to HIGH.
	NAND_WAIT4READY(temp0);

	// Read maker code. 
	temp0 = CPLD_RDWR & 0x00FF;

	// Disable Sandisk Maker ID check here.
	//if(temp0 != MAKER_SANDISK) NAND_Die(kNandErr+978);
	
	// Read device code. 
	temp0 = CPLD_RDWR & 0x00FF;
	
	// Save the nand size to help calculate various assert limits.
	NAND_setSize(temp0);

	//ii = (temp0 == DEVICE_128MB)? 0 : 1;
	// Setup total physical block number.
	switch( temp0 )
	{
	case DEVICE_128MB:	/* 128MB */
			Nand.totalBlkNum = 0x1000;	break;
	case DEVICE_256MB:	/* 256MB */
			Nand.totalBlkNum = 0x2000;	break;
    default:            /* 64MB */
    		Nand.totalBlkNum = 0x800;	break;
	}
	
	// Deassert CE, read from the port will disable CE0
	temp0 = CPLD_CE0;

	// Nand parameters are hard-coded here.
	Nand.pageSz = 0x100;	// in words
	Nand.pageRednt = 0x08;
	Nand.pagePerBlk = 64;
	Nand.blkSz = Nand.pagePerBlk * Nand.pageSz;

	return ( TRUE );
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
