/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to unmount NAND interface.
///
/// <B>REVISION</B>
/// @li 10/07/2003 M.GAO	<br>
///     Initial creation.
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
#pragma CODE_SECTION(NAND_unmount, ".nandinit_code")
/// 
/// Function unmounts NAND flash and releases memory allocated to flash driver.
/// 
/// @return
///			TRUE if successfully unmounted, otherwise FALSE.
///
BOOL NAND_unmount( void )
{
	BOOL			ret = TRUE;
	unsigned short	ii;
	// bobris: contents may change below the sector cache.
	DCACHE_invalidate(DCACHE_NAND);
#if 0
	unsigned short 	phyblk;
	
	if( NAND__historyCheck() == FALSE)
	{
		// restore write protection 
		ii = CPLD_nWP;	
	  	return FALSE;
	}
	
	
	if(Nand.flag & NAND_FLUSH_DATA_BLOCK_PENDING)
	{
		// Flush the entire block. 
		ret = NAND__flush(FALSE);
	}

	if(Nand.flag & NAND_FLUSH_SYSINFO_PENDING)	Nand.flag |= NAND_SYSINFO_CHANGE;
	
	//erase all the occupied block
	for(ii=0;ii<NAND_PRESERVE_NUM;ii++)
	{
		GEN_rdSRAM(Nand.pRpTab + 1 + ii, &phyblk , 1);		
		//donot consider the block is bad
		NAND__eraseBlock(phyblk);		
	}
	
	Nand.flag &= ~NAND_ERASE_NEED;		
	NAND__wrSysInfo();
#else
	ret = NAND_flush();
#endif	
	// Release data objects. 
	GEN_free(Nand.pMapTab);
	GEN_free(Nand.pRpTab);

	// restore write protection
	ii = CPLD_nWP;
	return ret;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
