/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module revives the NAND chip.
///
/// <B>REVISION</B>
/// @li 10/07/2003 M.GAO	<br>
///     Initial creation.
/// @li 05/17/2004 M.GAO	<br>
///		Added NAND test code.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "nand.h"
#include "nand_assert.h"
#include "../DCACHE/dcache.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(NAND_revive, ".nandinit_code")
///
/// Function erases entire NAND chip, all information will be lost.
///
/// @param blkNum
///       Total chip block number.
///
void NAND_revive(unsigned short blkNum )
{
	int kk;
	
	// bobris: contents may change below the sector cache.
	DCACHE_invalidate(DCACHE_NAND);
	// Ported from 2.28: remove write protection before erasing (writing the
	// port clears it, reading sets it again, as in NAND_format/NAND_unmount).
	CPLD_nWP = 0;
	for(kk = 0; kk < blkNum; kk++)
	{
		NAND__eraseBlock(kk);
	}
	kk = CPLD_nWP;
	// bobris: contents changed below the sector cache.
	DCACHE_invalidate(DCACHE_NAND);
}

#pragma CODE_SECTION(NAND__test, ".nandinit_code")
///
/// Function tests NAND interface.
///
/// @return
///			TRUE if tests pass, otherwise FALSE.
///
BOOL NAND__test( void )
{
	unsigned long maxAddr, jj, kk;
	unsigned short buf[256];
	unsigned short ii;
	unsigned short a, b, c;
	
	a = 0;
	b = 0;
	c = 0;
	kk = 0x33333;

	if(a == 0) return TRUE;
	
	if(c) NAND_format();
	
	maxAddr = NAND_mount();
	if(0 == maxAddr) return FALSE;

	{
		for(ii = 0; ii < 256; ii++) buf[ii] = ii;
		
		if(b)
		{
			for(jj = 0; jj < kk; jj++)
			{
				NAND_writeSec(jj, buf, TRUE);
			}
		}
				
		for(jj = 0; jj < kk; jj++)
		{			
			NAND_readSec(jj, buf, TRUE);
			for(ii = 0; ii < 256; ii++) 
			{
				if(buf[ii] != ii) break;
			}
		}
	}	
	NAND_unmount();
	
	return (ii == 256)? TRUE:FALSE;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
