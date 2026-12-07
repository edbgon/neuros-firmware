/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to flush NAND interface.
///
/// <B>REVISION</B>
/// @li 10/16/2003 M.GAO	<br>
///     Initial creation.
/// @li 02/17/2004 M.GAO	<br>
///		Priority-ceiling support on disk access.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "nand.h"
#include "nand_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(NAND_flush, ".nand_code")
/// 
/// Function flushes the NAND flash and makes all change final.
/// 
/// @return
///			TRUE if successfully flushed, otherwise FALSE.
///
BOOL NAND_flush( void )
{
	BOOL			ret = TRUE;
	unsigned short 	phyblk;
	unsigned short	ii;
	int             pri;
	
	NAND_lock(&pri, 1);	
	
	if( NAND__historyCheck() == TRUE )
	{
	
		if(Nand.flag & NAND_FLUSH_DATA_BLOCK_PENDING)
		{
			// Flush the entire block. 
			if( NAND__flush(FALSE) == FALSE) ret = FALSE;
		}
	
		if( TRUE == ret )
		{
			if(Nand.flag & NAND_FLUSH_SYSINFO_PENDING)	Nand.flag |= NAND_SYSINFO_CHANGE;
			
			//erase all the occupied block
			for(ii=0;ii<NAND_PRESERVE_NUM;ii++)
			{
				GEN_rdSRAM(Nand.pRpTab + 1 + ii, &phyblk , 1);		
				//donot consider the block is bad
				NAND__eraseBlock(phyblk);		
			}
			
			Nand.flag &= ~NAND_ERASE_NEED;		
		
			ret = NAND__wrSysInfo();
		}
	}	
	
	NAND_unlock(pri, 1);
	return ret;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
