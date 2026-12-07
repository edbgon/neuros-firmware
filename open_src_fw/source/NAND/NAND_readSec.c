/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages NAND sector reading task.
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

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(NAND_readSec, ".nand_code")
///
/// Function reads back the specified logical sector with disk I/O lock wrapper.
///
/// @param sec
///				logical NAND sector.
///	@param pBuf
///				sector data buffer pointer.
/// @param swap
///				byte swap cotrol.
///
/// @return
///				TRUE if successfully read, otherwise FALSE.
///
BOOL NAND_readSec(unsigned long sec, unsigned short * pBuf, BOOL swap )
{
	BOOL ret;
	int  pri;
	
	NAND_lock(&pri, 1);		
	// bobris: sector cache (unswapped reads only, which is what FAT uses).
	if( (!swap) && DCACHE_read(DCACHE_NAND, sec, pBuf) ) ret = TRUE;
	else
	{
		ret = NAND__rdSec(sec, pBuf, swap);
		if( ret && (!swap) ) DCACHE_fill(DCACHE_NAND, sec, pBuf);
	}
	NAND_unlock(pri, 1);
	
	return ret;
}

#pragma CODE_SECTION(NAND_readSecNC, ".nand_code")
/// bobris: read a sector without going through the sector cache. Used for
/// streamed data (the playback cache) so it does not push the database
/// sectors out of the cache. A cached copy is still used if there is one.
BOOL NAND_readSecNC(unsigned long sec, unsigned short * pBuf)
{
	BOOL ret;
	int  pri;
	
	NAND_lock(&pri, 1);		
	if( DCACHE_read(DCACHE_NAND, sec, pBuf) ) ret = TRUE;
	else ret = NAND__rdSec(sec, pBuf, FALSE);
	NAND_unlock(pri, 1);
	return ret;
}


#pragma CODE_SECTION(NAND__rdSec, ".nand_code")
///
/// Function reads back the specified logical sector, specified by the FAT file
/// system layer.
///
/// @param sec
///				logical NAND sector.
///	@param pBuf
///				sector data buffer pointer.
/// @param swap
///				byte swap cotrol.
///
/// @return
///				TRUE if successfully read, otherwise FALSE.
///
BOOL NAND__rdSec(unsigned long sec, unsigned short * pBuf, BOOL swap )
{
	unsigned long	phySec;
	USHORT 			phyBlk;
	BOOL			ret = FALSE;
	
	if( TRUE == NAND__historyCheck() )
	{
		// Always flush if flag is set before any reading. 
		if(Nand.flag & NAND_FLUSH_DATA_BLOCK_PENDING) 
		{			
			// Shall NOT flush if sector is still in current block range. 
			// directly read from the replaced block or current writing
			// block.
			if( ((unsigned long)sec >= (unsigned long)(Nand.actvBlkEndSec - 64)) && 
				((unsigned long)sec < (unsigned long)Nand.actvBlkEndSec) )
			{
				
				if( sec > Nand.writingSec )	
					// Read from replaced block. 
					phyBlk = Nand.actvRpPhyBlk;
				else 
					 phyBlk = Nand.actvPhyBlk;
					 		
					// Read from current block.
				#ifdef HARD_CODED_OPTIMIZATION			
					phySec = ((unsigned long)phyBlk<<6) + ((unsigned long)sec & 0x003F);
				#else
					phySec = (unsigned long)phyBlk * Nand.pagePerBlk + (unsigned long)sec % Nand.pagePerBlk;
				#endif
				
				// Report any error directly to upper file system layer. 
				ret = NAND__readSec(phySec, pBuf, swap);	
				
				return ret;
			}
		}
	
		// Look up block map table and map logical to physical.
		GEN_rdSRAM(Nand.pMapTab + ((unsigned long)sec>>6), &phyBlk, 1);
	
		// Calculate active physical sector.
		phySec =	((unsigned long)phyBlk << 6) + ((unsigned long)sec & 0x003F);
	
		// Report any error directly to upper file system layer. 
		ret = NAND__readSec(phySec, pBuf, swap);	
	}
	
	return ret;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
