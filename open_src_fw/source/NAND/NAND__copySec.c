/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to copy sectors between blocks.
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
#pragma CODE_SECTION(NAND__copySec, ".nand_code")
/// 
/// Function copies contiguous sector(s) from source block to destination block.
/// it is the caller's responsibility to make sure the destination block is
/// blank. It is also the caller's responsibility to make sure sector will
/// not cross block boundary.
///
/// @param srcPhyBlock
///				source physical block.
/// @param pDstPhyBlock
///				pointer to destination physical block.
/// @param secOffset
///				starting sector offset.
///	@param secNum
///				total sector number.
/// @return
///				copy error specifier.
///
NAND_COPYERR NAND__copySec(	unsigned short 	srcPhyBlock,
				   			unsigned short * pDstPhyBlock,
				   			unsigned short 	secOffset,
				   			unsigned short 	secNum) 
{
	unsigned long	srcPhySec;
	unsigned long	dstPhySec;
	unsigned short	dstPhyBlock;
	unsigned short	block;
	unsigned short	buf[256];
	unsigned short	ii;
	unsigned short  secnumber;
	
	NAND_assert (pDstPhyBlock != NULL					, NAND__COPYSEC);
	NAND_assert (srcPhyBlock < NAND_BLOCK_CNT			, NAND__COPYSEC2);
	NAND_assert (secOffset 	<= NAND_SEC_PER_BLOCK		, NAND__COPYSEC3);
	NAND_assert (secNum 	<= NAND_SEC_PER_BLOCK		, NAND__COPYSEC4);
	
	// We don't want to cross block boundaries during the copy.  
	NAND_assert (secOffset+secNum <= NAND_SEC_PER_BLOCK	, NAND__COPYSEC5);

	dstPhyBlock = *pDstPhyBlock;
	
	//optimization
	secnumber = secNum;	

#ifdef HARD_CODED_OPTIMIZATION	
		srcPhySec = ((unsigned long)srcPhyBlock << 6) + secOffset;
		dstPhySec = ((unsigned long)dstPhyBlock << 6) + secOffset;
#else
		srcPhySec = (unsigned long)srcPhyBlock * Nand.pagePerBlk + secOffset;
		dstPhySec = (unsigned long)dstPhyBlock * Nand.pagePerBlk + secOffset;
#endif

	while(1)
	{	
		for( ii = 0; ii < secnumber; ii++ ) 
		{
			if(NAND__readSec((long)(srcPhySec+ii), buf, FALSE) == FALSE)
			{					
				// Unable to read source, report error. It will be 
				// the caller's responsibility to erase the destination
				// if necessary. For example, in replace and swap
				// case we need to erase the destination to maintain 
				// a free replacement block list all the time, while
				// we do not want to erase destination if flushing data
				// block is in process. 
				//NAND__markInvalidBlock(srcPhyBlock);
				*pDstPhyBlock = dstPhyBlock;
				return CPYERR_READ;
			}

			if(NAND__writeSec(dstPhySec+ii, buf, FALSE) == FALSE )
			{					
				// Unable to write destination, try to replace it
				// before reporting error.
				break;
			}
		}
		
		//if(ii == secNum) 
		if(ii == secnumber)
		{
			// Done with the copy, update destination block pointer. 
			*pDstPhyBlock = dstPhyBlock;
			break;
		}
		
		else 
		{
			block = dstPhyBlock;

			// linda: in this place, i should record sth to be in case of forget the algorithm
			// the copysec is to do data copy and keep the status before the function was called
			// OK, two function will call this function,they are swap and flush.
			// the difference between them is where the dest_block logined.
			// if everything is OK,this structure will not executed
			// but if sth goes wrong.
			
			// swap: when this function was called ,the desti doesnot be swaped,that means it 
			// logined in replacement table.so (block == dstPhyBlock) will goes TRUE,so do notify
			// this block goes bad,do NAND__wrRpHis(0xFFFE,FALSE),then get the first valid block,
			// and every loop,you'll find this justify will go same.so when the function is over,
			// the status is the desti-block is in the replacenment table and in the first place.
			
			// flush: when this function was called, the desti was swapped already, that means it 
			// logined in the map table,so the (block == dstPhyBlock) will goes FALSE,so do notify
			// this block(donot logined in rep table)does bad,do NAND__wrRpHis(block,FALSE), and 
			// that func will do sth to deal with this block and think that the first valid block
			// is taken out by the caller,so it do find the other valid block and put it in the 
			// first place ( attention this block does not equal to dstPhyBlock. so we can get 
			// the conclusion, that from the beginning to the end, dstPhyBlock does not belongs
			// to the replacement table, OK, whatever the caller will do does not have sth to do
			// with the replacement table  
			
			// so we get the point: the status does not change
			GEN_rdSRAM(Nand.pRpTab,&dstPhyBlock,1);
			if(block == dstPhyBlock)
			{
				if(!NAND__wrRpHis(0xFFFE,FALSE)) return CPYERR_WRITE;
					
				GEN_rdSRAM(Nand.pRpTab,&dstPhyBlock,1);	
			}
			else
				if(!NAND__wrRpHis(block,FALSE))	return CPYERR_WRITE;
			
			// Recover the dst block flushed sectors if there is any. 
			// Data shall be read directly from the source block.
			
#ifdef HARD_CODED_OPTIMIZATION	
			srcPhySec = (unsigned long)srcPhyBlock << 6;
			dstPhySec = (unsigned long)dstPhyBlock << 6;
#else
			srcPhySec = (unsigned long)srcPhyBlock * Nand.pagePerBlk;
			dstPhySec = (unsigned long)dstPhyBlock * Nand.pagePerBlk;
#endif

		   secnumber = secNum + secOffset;
		}	
	}
	
	return ( CPYERR_NONE );
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
