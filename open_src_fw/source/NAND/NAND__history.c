/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides NAND sector history support routines.
///
/// <B>REVISION</B>
/// @li 10/07/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "nand.h"
#include "nand_assert.h"

#ifdef SECTOR_HISTORY_SUPPORT

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
BOOL NAND__replaceDataSec(unsigned long *);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
st_SECT_HISTORY sectHistory;

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(NAND__historyCheck, ".nand_code")
///
/// Function checks to manage the data sector history to yield to operating 
/// system while NAND interface is busy.
///
/// @return
///				TRUE if history successfully managed, otherwise FALSE.
////
 
BOOL NAND__historyCheck( void )
{	
	BOOL					ret = TRUE;
	unsigned long 			phySec;	
	
	if(Nand.flag & NAND_HISTORY_AVAILABLE)
	{		
		// Check to see if there was any error.
#ifdef NAND_PWR_SUPPORT		
		ret = NAND__readDataSec(sectHistory.phySec, 
										sectHistory.secBuf,
										sectHistory.swap);
										
#else		
		NAND_WAIT4READY(temp);
		
		// NAND chip 0, write to the port will enable CE0
		CPLD_CE0 = 0;

		CPLD_CLE = 0;
		
		// send 'Status Read (1)' command 
		CPLD_RDWR = NAND_CMD__STATUS_READ1;

		// Deassert CLE: read from the port will reset CLE to LOW 
		temp = CPLD_CLE;

		// Read status data
		temp = CPLD_RDWR;
		
		// Deassert CE, read from the port will disable CE0
		ret = CPLD_CE0;	

		ret = ( (temp & 0x0001 ) == 0 )? TRUE: FALSE; 
#endif	
	}
	
	if( ret == FALSE )
	{
		// Error detected, let's replace it.
		phySec = sectHistory.phySec;		
		ret = TRUE;		
		do
		{
			if( NAND__replaceDataSec(&phySec) == FALSE)
			{
			 	ret = FALSE;			 	
			 	break;
			}			
		} while(NAND__writeSec(	phySec, 
								sectHistory.secBuf, 
								sectHistory.swap) == FALSE );
	}
	
	Nand.flag &= ~NAND_HISTORY_AVAILABLE;
	return ret;
}


#pragma CODE_SECTION(NAND__historySet, ".nand_code")
///
/// Function records a new history sector.
///
/// @param pBuf
///				Sector data buffer.
/// @param swap
///				Byte swap control.
///
void NAND__historySet( unsigned short * pBuf, BOOL swap)
{
	unsigned short		ii;
	unsigned short * 	pSrc;
	unsigned short * 	pDst;
	
	NAND_assert (pBuf != NULL, NAND__HISTORYSET);	

	pSrc = pBuf;
	pDst = sectHistory.secBuf;
	for(ii = 0; ii<256; ii++) *pDst++ = *pSrc++; 
			
	sectHistory.phyBlk = Nand.actvPhyBlk;
	sectHistory.phySec = Nand.actvPhySec;
	sectHistory.secOffset = Nand.actvSecOffset;
	sectHistory.logBlk = Nand.actvBlk;
	sectHistory.swap = swap;
	
	Nand.flag |= NAND_HISTORY_AVAILABLE;
}


#pragma CODE_SECTION(NAND__replaceDataSec, ".nand_code")
///
/// Function tries to replace the defected block where phySec resides in.
/// This function assumes that any sectors prior to the defectd one ( pPhySec )
/// are still be readable.
/// 
/// @param pPhySec
///			pointer to physical sector.
/// @return
///			TRUE if defected block is successfully replaced, otherwise FALSE.
///
BOOL NAND__replaceDataSec(unsigned long * pPhySec )
{
	NAND_COPYERR	err;
	unsigned short	tmp;
	
	GEN_rdSRAM(Nand.pRpTab, &tmp, 1);
	err = NAND__copySec(sectHistory.phyBlk, 
						&tmp, 
						0, 
						Nand.actvSecOffset );
						
	if(err == CPYERR_NONE)
	{
#ifdef HARD_CODED_OPTIMIZATION
		Nand.actvPhySec =
			*pPhySec = ((long)tmp<<6) + sectHistory.secOffset;
#else				
		Nand.actvPhySec =
			*pPhySec = (long)tmp*Nand.pagePerBlk + sectHistory.secOffset;
#endif

		Nand.actvPhyBlk = tmp;
		GEN_wrSRAM(Nand.pMapTab + sectHistory.logBlk, &tmp, 1);
				
		NAND__wrRpHis(sectHistory.phyBlk,FALSE);
		return TRUE;
	}
	
	if(err == CPYERR_READ)	NAND__eraseBlock(tmp);
		
	NAND__getLastRpInsert();
	
	GEN_wrSRAM(Nand.pMapTab + sectHistory.logBlk, 
			   &Nand.actvRpPhyBlk, 
			   1);
		 
	GEN_wrSRAM(Nand.pRpTab, &(sectHistory.phyBlk), 1);
		
	NAND__wrRpHis(0xFFFE,FALSE);

	Nand.flag &=  ~NAND_FLUSH_DATA_BLOCK_PENDING;
	return FALSE;
}

#endif

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
