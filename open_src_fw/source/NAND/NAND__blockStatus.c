/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides function to report block status.
///
/// <B>REVISION</B>
/// @li 10/07/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "nand.h"
#include "nand_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(NAND__isBlockValid, ".nand_code")
/// 
/// Function checks if specified physical block is valid. A block is 
/// considered valid if it is good or problematic. A block will be marked
/// invalid when an error is detected on a problematic one. 
///
/// @ param phyBlock
///				physical block number.
/// @ return
///				TRUE if block is valid, otherwise FALSE.
///
BOOL NAND__isBlockValid( unsigned short phyBlock )
{

	unsigned long	phySec;
	unsigned short 	byte;

	NAND_assert(phyBlock < NAND_BLOCK_CNT, NAND__ISBLOCKVALID);
	
#ifdef HARD_CODED_OPTIMIZATION	
	phySec = ((long)phyBlock<<6) + 63;
#else
	phySec = ((long)Nand.pagePerBlk * phyBlock) + Nand.pagePerBlk - 1;	
#endif	
	
	NAND__readRdnt( phySec, &byte, NAND_BLOCK_STATUS_BYTE, 1 );

	if(byte >= NAND_BLOCK_STATUS_PROBLEMATIC)	return TRUE;
	
	else return FALSE;
}

#pragma CODE_SECTION(NAND__isBlockGood, ".nand_code")
/// 
/// Function checks if specified physical block is in good status.
///
/// @ param phyBlock
///				physical block number.
/// @ return
///				TRUE if block is in good status, otherwise FALSE.
////

BOOL NAND__isBlockGood( unsigned short phyBlock )
{
	unsigned long	phySec;
	unsigned short 	byte;

	NAND_assert(phyBlock < NAND_BLOCK_CNT, NAND__ISBLOCKGOOD);
	
#ifdef HARD_CODED_OPTIMIZATION	
	phySec = ((long)phyBlock<<6) + 63;
#else
	phySec = ((long)Nand.pagePerBlk * phyBlock) + Nand.pagePerBlk - 1;	
#endif	

	NAND__readRdnt( phySec, &byte, NAND_BLOCK_STATUS_BYTE, 1 );

	if( byte == NAND_BLOCK_STATUS_GOOD ) return TRUE;
	
	else return FALSE;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
