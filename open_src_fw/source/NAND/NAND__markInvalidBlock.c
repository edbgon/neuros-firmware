/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to mark the invalid block.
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
#pragma CODE_SECTION(NAND__markInvalidBlock, ".nand_code")
/// 
/// Function marks the specified block to be invalid if it is already a
/// problematic one, otherwise marks it to be problematic.
///
/// @param phyBlock
///				physical block number.
/// @return
///				TRUE if block is marked to be invalid, otherwise FALSE.
///
BOOL NAND__markInvalidBlock( unsigned short phyBlock )
{
	unsigned long	phySec;
	unsigned short 	byte;
	BOOL			ret;

	NAND_assert(phyBlock < NAND_BLOCK_CNT, NAND__MARKINVALIDBLOCK);
	
	// Block status stores in the last sector.
	  
#ifdef HARD_CODED_OPTIMIZATION	
	phySec = ((unsigned long)phyBlock << 6) + 63;
#else
	phySec = ((unsigned long)Nand.pagePerBlk * phyBlock) + Nand.pagePerBlk - 1;
#endif

	NAND_assert(phySec < NAND_SEC_CNT, NAND__MARKINVALIDBLOCK2);
	
	// Check current block status.	  
	NAND__readRdnt(phySec, &byte, NAND_BLOCK_STATUS_BYTE, 1);
	
	if( byte == NAND_BLOCK_STATUS_GOOD)
	{
		ret = FALSE;		
		byte = NAND_BLOCK_STATUS_PROBLEMATIC;
	}	
	else
	{
		ret = TRUE;		
		byte = NAND_BLOCK_STATUS_BAD;
	}
		
	// Erase block to prvent partial programming.	  
	NAND__eraseBlock(phyBlock);
	
	// Mark block to proper state.	  
	NAND__writeRdnt(phySec, &byte, NAND_BLOCK_STATUS_BYTE, 1);

	return ret;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
