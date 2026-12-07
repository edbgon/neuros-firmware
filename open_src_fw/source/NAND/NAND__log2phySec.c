/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module maps logical block to physical one.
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
#pragma CODE_SECTION(NAND__log2phySec, ".nand_code")
///
/// Function maps the logical sector number to physical sector number if it is
/// available. This function call ONLY be called from NAND_readSec and 
/// NAND_writeSec.
///
/// Return of this function shall set up the following NAND globals,
/// Nand.actvSec
/// Nand.actvSecOffset
/// Nand.actvBlk
/// Nand.actvPhyBlk
/// Nand.actvPhySec
///
/// @param logSec
///			logical sector number.
/// @return
///			mapped physical sector number.
///
unsigned long NAND__log2phySec( unsigned long logSec)
{
	unsigned long	phySec;
	
	NAND_assert (logSec < NAND_SEC_CNT, NAND__LOG2PHYSEC);
	
	// Record active sector.
	Nand.actvSec = logSec;	

	// Record active sector offset in block.
#ifdef HARD_CODED_OPTIMIZATION	
	Nand.actvSecOffset = (unsigned long)logSec & 0x003F;
#else
	Nand.actvSecOffset = (unsigned long)logSec % Nand.pagePerBlk;
#endif
	
	// Record active logical block number.
#ifdef HARD_CODED_OPTIMIZATION	
	Nand.actvBlk = (unsigned long)(logSec) >> 6;
#else
	Nand.actvBlk = (unsigned long)(logSec) / Nand.pagePerBlk;
#endif

	// Look up block map table and map logical to physical.
	GEN_rdSRAM(Nand.pMapTab + Nand.actvBlk, &Nand.actvPhyBlk, 1);

	// Calculate active physical sector.
	Nand.actvPhySec =
	phySec =

#ifdef HARD_CODED_OPTIMIZATION	
	((unsigned long)Nand.actvPhyBlk << 6) + Nand.actvSecOffset;			
#else			
	(unsigned long)Nand.actvPhyBlk * Nand.pagePerBlk + Nand.actvSecOffset;			
#endif

	return phySec;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
