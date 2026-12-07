/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to update NAND system information.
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
BOOL NAND__flushBlock(unsigned short *);
BOOL NAND__buildSysInfo(st_NAND *);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(NAND__wrSysInfo, ".nand_code")
///
/// Function checks to write the system info area.
///
/// @return
///			TRUE if successfully written, otherwise FALSE.
///
BOOL NAND__wrSysInfo( void )
{
	unsigned short 	temp;
	unsigned short* pphyblk;

	if((Nand.flag&NAND_FLUSH_MAP_TABLE_PENDING)|(Nand.flag&NAND_FLUSH_REPLACE_TAB_PENDING))
	{
		// Uable to flush map table, replacement blocks have been used up.
		if(Nand.currentpipo[0])
		{
			pphyblk = &Nand.rpTabBackPhyBlk[0];
			//ret = NAND__flushBlock(&Nand.rpTabBackPhyBlk[Nand.actvChip]);
			temp = Nand.rpTabPhyBlk[0];
		}
		else
		{
			pphyblk = &Nand.rpTabPhyBlk[0];
			//ret = NAND__flushBlock(&Nand.rpTabPhyBlk[Nand.actvChip]);
			temp = Nand.rpTabBackPhyBlk[0];
		}
		
		if(NAND__flushBlock(pphyblk))
		{	
			NAND__eraseBlock(temp);		
			Nand.currentpipo[0] = !Nand.currentpipo[0];
		
			Nand.flag &= ~(NAND_FLUSH_MAP_TABLE_PENDING|NAND_FLUSH_REPLACE_TAB_PENDING|NAND_FLUSH_PENDING);
		}
		else
			return FALSE;
		
	}
	            
	if(Nand.flag & NAND_SYSINFO_CHANGE)
	{
		// Flush the system info. If unable to flush, volume 
		// sector 0 is corrupted, thus volume needs a low 
		// level format to revive. To make system more robust, 
		// we could reserve more than one block for the 
		// system area, and report error only when all of them
		// are defected.
		if(!NAND__buildSysInfo(&Nand))	return FALSE;
			
		Nand.flag &= ~(NAND_FLUSH_SYSINFO_PENDING|NAND_SYSINFO_CHANGE);
	}
		
	return TRUE;
}
	
#pragma CODE_SECTION(NAND__flushBlock, ".nand_code")	
///
/// Function erases block and writes specified data back. This function
/// is ONLY called to flush the block map table and the replacement map
/// table.
///
/// @param pPhyBlock
///			physical block pointer.
/// @param pData
///			block data pointer.
///	@param len
///			data length in words.
/// @return
///			TRUE if successfully flushed, otherwise FALSE.
///
BOOL NAND__flushBlock(unsigned short * pPhyBlock)
{
	unsigned long	sec;
	unsigned short 	tmp;
		
	NAND_assert (*pPhyBlock < NAND_BLOCK_CNT, NAND__FLUSHBLOCK);
	
	while(1)
	{	
		tmp = *pPhyBlock;
		
#ifdef HARD_CODED_OPTIMIZATION	
		sec = (long)tmp << 6;
#else				
		sec = (long)tmp*Nand.pagePerBlk;
#endif
		
		/* but i think we need it
		NAND__readRdnt((sec + Nand.pagePerBlk - 3),&tmp,NAND_BLOCK_STATUS_BYTE,1);
		if(tmp != 0xFF)
			NAND__eraseBlock(tmp);*/
		
			
		//write into replacement table information
		if( NAND__write(sec, Nand.pRpTab, Nand.maxRpBlkNum[Nand.actvChip])) 
		{
			if(NAND__write(sec + Nand.mapTabPhySecOffset[0], 
					Nand.pMapTab,Nand.dataBlkNum[Nand.actvChip]))
			{
				// confusion: the rdnt of the last third sector show this block is valid replace block
				sec = sec + Nand.pagePerBlk - 3;
				tmp = 0;
				NAND__writeRdnt(sec,&tmp,NAND_BLOCK_STATUS_BYTE,1);	
							
				return TRUE;
			}
		}

		//attention!!!!!!!!!!!!!!!!!
		if(Nand.flag & NAND_READ_ONLY)	return FALSE;
		
		GEN_rdSRAM(Nand.pRpTab, pPhyBlock, 1);		
		
		NAND__wrRpHis(tmp,FALSE);
		
		Nand.flag |= NAND_SYSINFO_CHANGE;			
	}
}


#pragma CODE_SECTION(NAND__buildSysInfo, ".nand_code")
///
/// Function builds and writes the system information to the active flash. 
/// There is no block replacement algorithm for this area. If error happens
/// here, it will be treated as a sector 0 failure of a volume disk and 
/// reformat is needed to revive flash.
///
/// @param pNand
/// 		NAND global data structure pointer.
/// @return
///			TRUE if system info successfully built, otherwise FALSE.
///
BOOL NAND__buildSysInfo( st_NAND * pNand )
{
	unsigned short	buf[256];
	unsigned short	ii;
	unsigned long 	phySec;
	
	// Rebuild and write the system data block.
	for(ii= 0; ii<pNand->pageSz; ii++) buf[ii] = 0xFFFF;

	// Signature.
	buf[0] = NAND_MANUFACTURE_ID;	
	
	// Format control flag.
	buf[1] = 0xFF00 | pNand->fmtCtrl;	
	
	buf[2] = pNand->pageSz;					
	buf[3] = pNand->pagePerBlk;
	
	// Data block num.
	buf[4] = pNand->dataBlkNum[pNand->actvChip];
	
	// Maximum replacement block num.
	buf[64] = pNand->curRpBlkNum;	
	
	// Replacement table physical block.
	buf[65] = pNand->rpTabPhyBlk[pNand->actvChip];
	
	buf[66] = pNand->mapTabPhySecOffset[pNand->actvChip];
	
	// Update block map table index. 
	buf[67] = pNand->rpTabBackPhyBlk[pNand->actvChip]; 

	buf[255] = NAND_SIGNATURE;

	// Erase the sysinfo block.
	if(NAND__eraseBlock(pNand->sysPhySec[pNand->actvChip] >> 6 ))
	{
		if(NAND__writeSec(pNand->sysPhySec[pNand->actvChip], buf, FALSE))
		{	
			ii = 0;
			//ensure thr downdate of new nand driver
			phySec = pNand->sysPhySec[pNand->actvChip] + 1;//
			if(NAND__writeRdnt(phySec,&ii,NAND_BLOCK_STATUS_BYTE,1))
			{
				phySec += 1;
				if(NAND__writeRdnt(phySec,&ii,NAND_BLOCK_STATUS_BYTE,1))
					return TRUE;
			}
		}
	} 
	
	return FALSE;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
