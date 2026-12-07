/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages NAND sector writing task.
///
/// <B>REVISION</B>
/// @li 10/07/2003 M.GAO	<br>
///     Initial creation.
/// @li 02/17/2004 M.GAO	<br>
///		Priority-ceiling support on disk access.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "nand.h"
#include "nand_assert.h"
#include "../DCACHE/dcache.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
BOOL NAND__swapSec(unsigned long *, unsigned long);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(NAND_writeSec, ".nand_code")
///
/// Function writes to the logical sector with I/O lock wrapper.
///
/// @param sec
///				logical NAND sector.
///	@param pBuf
///				sector data buffer pointer.
/// @param swap
///				byte swap cotrol.
///
/// @return
///				TRUE if successfully written, otherwise FALSE.
///
BOOL NAND_writeSec( unsigned long sec, unsigned short * pBuf, BOOL swap )
{
	BOOL ret;
	int  pri;
	
	NAND_lock(&pri, 1);
	DCACHE_forget(DCACHE_NAND, sec);	// bobris: keep the sector cache coherent
	ret = NAND__wrSec(sec, pBuf, swap);
	NAND_unlock(pri, 1);
	
	return ret;
}

#pragma CODE_SECTION(NAND__wrSec, ".nand_code")
///
/// Function writes to the logical sector, which is specified by the FAT file
/// system layer, NAND flash will always appear to be contiguous to the FAT 
/// file system on a sector level.
///
/// @param sec
///				logical NAND sector.
///	@param pBuf
///				sector data buffer pointer.
/// @param swap
///				byte swap cotrol.
///
/// @return
///				TRUE if successfully written, otherwise FALSE.
///
BOOL NAND__wrSec( unsigned long sec, unsigned short * pBuf, BOOL swap )
{
	unsigned long	phySec;
	BOOL			bBLANK = FALSE;
	BOOL			ret = FALSE;

	if(Nand.flag & NAND_READ_ONLY ) return FALSE;
	
	// Remember the writing sector. 
	Nand.writingSec = sec;

	if( TRUE == NAND__historyCheck() )
	{
		// First to check if there is any data block is pending to be flushed, 
		// which means block might have been remapped and only been partially 
		// written.
		if(Nand.flag & NAND_FLUSH_DATA_BLOCK_PENDING) 
		{
			// Check if we really need to flush.
			if( ( (unsigned long)sec != (unsigned long)(Nand.actvSec + 1) ) ||
				 ( (unsigned long)sec == Nand.actvBlkEndSec) )
			{
				// Flush only if sectors are not contiguous or sector 
				// is cross block boundary. If unable to flush, 
				// report error. 
				if( ((unsigned long)sec > (unsigned long)(Nand.actvSec + 1)) && 
					((unsigned long)sec < (unsigned long)Nand.actvBlkEndSec) )
				{
						
					// Partial flush needed.
					if(NAND__flush(TRUE) == FALSE)
					{
						return FALSE;
					}
					
					// If it is partial flush, block shall not be swapped.
					Nand.actvSec = sec;
						
					Nand.actvSecOffset = (unsigned long)sec & 0x003F;
						
					phySec = 
					Nand.actvPhySec = ((unsigned long)Nand.actvPhyBlk << 6) + Nand.actvSecOffset;	
						
					bBLANK = TRUE;				
				}
				
				// Full flush is needed.
				else if(NAND__flush(FALSE) == FALSE)
				{
					return FALSE;
				}
			}
			
			else
			{
				// Sector is contiguous, increase active sector offset. 
				Nand.actvSecOffset++;
				Nand.actvSec++;							
				Nand.actvPhySec++;				
				phySec = Nand.actvPhySec;
	
				// Sector has to be blank.
				bBLANK = TRUE;
			}
		}
	
		if(bBLANK == FALSE )
		{
			// Map to physical sector.
			phySec = NAND__log2phySec(sec);
	
			// As long as it is NOT contiguous writing, we'll swap the block
			// no matter the target sector is blank or not.
			if( NAND__swapSec(&phySec, sec) == FALSE )
			{					
				// Can not find replacement block or source is 
				// unreadable, report error. If it was due source block 
				// read error, that block gets replaced anyway if we can.
				// Note that if a static block buffer is available in RAM, 
				// this might not be the case.
				return FALSE;
			}
		}
		
		// By now, a blank physical sector has been successfully mapped 
		// to the specified logical sector.
		NAND__historySet(pBuf, swap);
	
		// Write data sector function has delayed status check, always 
		// return TRUE here.
		NAND__writeDataSec(phySec, pBuf, swap);
	
		ret = TRUE;
	}
	
	return ret;
}


#pragma CODE_SECTION(NAND__swapSec, ".nand_code")
/// 
/// Function tries to allocate a free block and swap with the one the specified
/// logSec resides in. It is the caller's responsibility to make sure there is 
/// no pending data block before this function gets called.
///
/// @param pPhySec
///			physical sector pointer.
///	@param logSec
///			logical sector number.
/// @return
///			TRUE if block successfully swapped, otherwise FALSE.
///
BOOL NAND__swapSec( unsigned long * pPhySec, unsigned long logSec )
{
	NAND_COPYERR	err;
	unsigned short 	tmp;
	
	NAND_assert (pPhySec != NULL	  			 , NAND__SWAPSEC);
	NAND_assert (logSec < NAND_SEC_CNT			 , NAND__SWAPSEC2);
	
	// If replacement block is used up, return immediately. 
	//if(Nand.curRpBlkNum == 0) return FALSE;

	// Calculate block end sector. 
#ifdef HARD_CODED_OPTIMIZATION
	Nand.actvBlkEndSec = (unsigned long)((unsigned long)logSec & 0xFFFFFFC0L)
								+ Nand.pagePerBlk;	
#else
	Nand.actvBlkEndSec = (unsigned long)((unsigned long)logSec/Nand.pagePerBlk)*Nand.pagePerBlk
								+ Nand.pagePerBlk;	
#endif	

	// Set flag to flush data block and block map table. 
	//Nand.flag |= (	NAND_FLUSH_DATA_BLOCK_PENDING |
						//NAND_FLUSH_REPLACE_TAB_PENDING |
						//NAND_FLUSH_MAP_TABLE_PENDING	);
						
	// If not marked FLUSH_PENDING already, mark it. 
	/*if( !(Nand.flag & NAND_FLUSH_PENDING) )
	{		
		Nand.flag |= NAND_FLUSH_PENDING;
		
		tmp = 0;
		
		NAND_Assert (Nand.actvChip < _N, kNandErr+431);
		
		NAND__writeRdnt(	Nand.sysPhySec[Nand.actvChip] + 1, 
								&tmp, 
								NAND_BLOCK_STATUS_BYTE, 
								1);
	}*/

	// Remember which block is swaped. 
	Nand.actvRpPhyBlk = Nand.actvPhyBlk;
	
	// Reserve the first replacement block. 
	//Nand.rsvRpBlk = 1;

	// Attempt to replace it with the first available 
	// replacement block.
	GEN_rdSRAM(Nand.pRpTab, &tmp, 1);
	
	// Copy from src to dst, function returns the dst block in tmp. 
	err = NAND__copySec(	Nand.actvPhyBlk, 
							&tmp, 
							0, 
							Nand.actvSecOffset );
						
	switch(err)
	{
		case CPYERR_WRITE:	return FALSE;

		case CPYERR_READ:
			// Error read the source block, unable to swap.
			// Erase the destination block to maintain free 
			// replacement block all the time.
			NAND__eraseBlock(tmp);
			
			// we'll go ahead and replace the bad block if
			// there is any replacement block available thus to make
			// the entire flash to be as contiguous as possible. 
			GEN_wrSRAM(Nand.pMapTab + Nand.actvBlk, &tmp, 1);
			
			NAND__wrRpHis(Nand.actvPhyBlk,FALSE);
			return FALSE;

		case CPYERR_NONE:
		default:
#ifdef HARD_CODED_OPTIMIZATION			
			Nand.actvPhySec =
			*pPhySec = ((unsigned long)tmp<<6) + Nand.actvSecOffset;
#else
			Nand.actvPhySec =
			*pPhySec = (unsigned long)tmp*Nand.pagePerBlk + Nand.actvSecOffset;
#endif
		
			//block = Nand.actvPhyBlk;

			Nand.actvPhyBlk = tmp;
			
			GEN_wrSRAM(Nand.pMapTab + Nand.actvBlk, &tmp, 1);
			
			Nand.flag |= NAND_FLUSH_DATA_BLOCK_PENDING;
			
			return NAND__wrRpHis((Nand.actvRpPhyBlk),TRUE);			
	}	
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
