/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to read write the redundant area.
///
/// <B>REVISION</B>
/// @li 10/07/2003 M.GAO	<br>
///     Initial creation.
/// @li 06/07/2004 M.GAO	<br>
///		256MB chip needs a wider address space.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "nand.h"
#include "nand_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(NAND__readRdnt, ".nand_code")
///
/// Function reads byte(s) from redundant area. 
/// @param	phySec
///					physical sector specifier.
/// @param 	pData
///					pointer to byte array ( lower 8 bits only ).
/// @param	offset
///					start byte offset.
///	@param	len
///					number of data bytes.
/// @return
///					TRUE if successfully written, otherwise FALSE.
///
BOOL NAND__readRdnt( 	unsigned long 	phySec, 
						unsigned short* pData, 
	 					unsigned short 	offSet, 
	 					unsigned short 	len )
{
	unsigned long	columnAddr;
	unsigned long	RdntByteAddr;
	unsigned short	ii;
	unsigned short	temp0;
	unsigned char 	addr_0_7;
	unsigned char 	addr_9_16;
	unsigned char 	addr_17_24;
	unsigned char 	addr_25_27;

	NAND_assert (phySec < NAND_SEC_CNT, NAND__READRDNT);
	NAND_assert (pData != NULL, NAND__READRDNT2);
	
	NAND_WAIT4READY(temp0);

	// Assert CLE: write to the port will set CLE to HIGH  
	CPLD_CLE = 0;
	
	// Currently one single 128M chip is used.  
	// NAND chip 0, write to the port will enable CE0  
	CPLD_CE0 = 0;

	// Form the column address on whole pages  
	columnAddr = (unsigned long) (phySec << 9);

	// Form the redundant byte (column) address:
	//		columnAddr	 						(= phySec<<9) + 
	//		in-page main storage byte-offset	(= 512) +
	//		redundant byte offset				( = offSet);
	RdntByteAddr = columnAddr + (unsigned long) offSet;

	// Parse the column address  
	addr_0_7 =	(unsigned char)(RdntByteAddr & 0xFF);
	addr_9_16 = (unsigned char)(((unsigned long)RdntByteAddr >> 9) & 0xFF);
	addr_17_24 = (unsigned char)(((unsigned long)RdntByteAddr >> 17) & 0xFF);
	addr_25_27 = (unsigned char)(((unsigned long)RdntByteAddr >> 25) & 0x7);

	// send 'Read Mode (3)' command  
	CPLD_RDWR = NAND_CMD__READ3;

	// Deassert CLE: read from the port will reset CLE to LOW  
	temp0 = CPLD_CLE;

	// Assert ALE, TBD by cpld code  
	CPLD_ALE = 0;

	// send address to NAND chip  
	CPLD_RDWR = addr_0_7;
	CPLD_RDWR = addr_9_16;
	CPLD_RDWR = addr_17_24;
	CPLD_RDWR = addr_25_27;

	// Deassert ALE, TBD by cpld code  
	temp0 = CPLD_ALE;

	// Wait for Ready/#Busy signal (input on D0) goes to HIGH.  
	NAND_WAIT4READY(temp0);

	// Read byte  
	for(ii = 0; ii < len; ii++)	*pData++ = (CPLD_RDWR & 0x00FF);

	// Deassert CE, read from the port will disable CE0 
	addr_0_7 = CPLD_CE0;  

	return TRUE;
}

#pragma CODE_SECTION(NAND__writeRdnt, ".nand_code")
///
/// Function writes byte(s) to redundant area. 
/// @param	phySec
///					physical sector specifier.
/// @param 	pData
///					pointer to byte array ( lower 8 bits only ).
/// @param	offset
///					start byte offset.
///	@param	len
///					number of data bytes.
/// @return
///					TRUE if successfully written, otherwise FALSE.
////
BOOL NAND__writeRdnt( 	unsigned long 	phySec, 
						unsigned short* pData, 
	 					unsigned short 	offSet, 
	 					unsigned short 	len )
{
	unsigned short 	temp;
	unsigned short	ii;	
	unsigned long	columnAddr;
	unsigned long	RdntByteAddr;
	unsigned char 	addr_0_7;
	unsigned char 	addr_9_16;
	unsigned char 	addr_17_24;
	unsigned char 	addr_25_27;
	
	NAND_assert (phySec < NAND_SEC_CNT, NAND__WRITERDNT);
	NAND_assert (pData != NULL, NAND__WRITERDNT2);
	
	NAND_WAIT4READY(temp);

	// Remove write protection  
	//CPLD_nWP = 0;

	// Assert CLE: write to the port will set CLE to HIGH  
	CPLD_CLE = 0;

	// NAND chip 0, write to the port will enable CE0  
	CPLD_CE0 = 0;

	// Form the column address on whole pages  
	columnAddr = (unsigned long) ((unsigned long)phySec << 9);

	// Form the redundant byte (column) address:
	//		columnAddr	 						(= phySec<<9) + 
	//		in-page main storage byte-offset	(= 512) +
	//		redundant byte offset				( = offSet);
	RdntByteAddr = columnAddr + (unsigned long) offSet;

	// Parse the column address  
	addr_0_7 =	(unsigned char)(RdntByteAddr & 0xFF);
	addr_9_16 = (unsigned char)(((unsigned long)RdntByteAddr >> 9) & 0xFF);
	addr_17_24 = (unsigned char)(((unsigned long)RdntByteAddr >> 17) & 0xFF);
	addr_25_27 = (unsigned char)(((unsigned long)RdntByteAddr >> 25) & 0x7);

	// send 'Read Mode (3)' command to set pointer to region C
	// (between 512 to 527 byte address in-page) on NAND chip. 	  
	CPLD_RDWR = NAND_CMD__READ3;

	// send 'Serial Data input' command  
	CPLD_RDWR = NAND_CMD__DATAIN;

	// Deassert CLE: read from the port will reset CLE to LOW  
	temp = CPLD_CLE;

	// Assert ALE, TBD by cpld code  
	CPLD_ALE = 0;

	// send address to NAND chip  
	CPLD_RDWR = addr_0_7;
	CPLD_RDWR = addr_9_16;
	CPLD_RDWR = addr_17_24;
	CPLD_RDWR = addr_25_27;

	// Deassert ALE  
	temp = CPLD_ALE;

	// send data  
	for( ii = 0; ii < len; ii++) CPLD_RDWR = *pData++;
	
	// Assert CLE: write to the port will set CLE to HIGH  
	CPLD_CLE = 0;
	
	// send 'Auto Program (True)' command  
	CPLD_RDWR = NAND_CMD__AUTO_PROGRAM_TRUE;
	
	// Wait for Ready/#Busy signal (input on D0) goes to HIGH.  
	NAND_WAIT4READY(temp);

	// send 'Status Read (1)' command  
	CPLD_RDWR = NAND_CMD__STATUS_READ1;

	// Deassert CLE: read from the port will reset CLE to LOW  
	temp = CPLD_CLE;

	// Restore write protection  
	//addr_0_7 = CPLD_nWP;

	// Read status data  
	temp = CPLD_RDWR;

	// Deassert CE  
	addr_0_7 = CPLD_CE0;	// read from the port will disable CE0  

	if ( (temp & 0x0001 ) == 0 ) 
	{
		// programming pass  
		return (TRUE);
	}
	else 
	{
		// programming fail  
		return (FALSE);
	}
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
