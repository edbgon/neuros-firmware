/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to flush pending data block.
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
#pragma CODE_SECTION(NAND__flush, ".nand_code")
///
/// Function flushes flash data area if any pending block exists.
/// @param bPARTIAL
///			TRUE if partial flush is needed, otherwise FALSE.
/// @return
///			TRUE if successfully flushed, otherwise FALSE.
///
BOOL NAND__flush( BOOL  bPARTIAL )
{
	NAND_COPYERR	err;
	unsigned short  endsect;
	
	if(TRUE == bPARTIAL)
		endsect = Nand.writingSec - Nand.actvSec;
	else
		endsect = Nand.pagePerBlk - Nand.actvSecOffset;
		
	err = NAND__copySec(	Nand.actvRpPhyBlk, 
							&Nand.actvPhyBlk,
							(unsigned short)(Nand.actvSecOffset + 1),
							(unsigned short)(endsect - 1) );
															
	if(err == CPYERR_NONE )
	{
		GEN_wrSRAM((long)Nand.pMapTab + Nand.actvBlk,&Nand.actvPhyBlk,1);
		if(!bPARTIAL)
		{
			Nand.actvBlkEndSec = NAND_INVALID_SEC;
			Nand.actvSec = NAND_INVALID_SEC;
			Nand.flag &= ~NAND_FLUSH_DATA_BLOCK_PENDING;
		}		
		return TRUE;
	}

	if( err == CPYERR_WRITE ) 
	{
		GEN_wrSRAM(Nand.pMapTab + Nand.actvBlk, &Nand.actvRpPhyBlk, 1);
		// in case of the inside danger,now there exist two copy of 
		// actvrpphyblk in the replace and map table

		Nand.flag &= ~NAND_FLUSH_DATA_BLOCK_PENDING;
	}
	
	else if( err == CPYERR_READ ) 
	{	
		GEN_wrSRAM((long)Nand.pMapTab + Nand.actvBlk,&Nand.actvPhyBlk,1);
		
		NAND__wrRpHis(Nand.actvRpPhyBlk,FALSE);	

		Nand.flag |= NAND_FLUSH_REPLACE_TAB_PENDING;
	}

	return FALSE;	
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
