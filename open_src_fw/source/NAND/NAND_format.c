/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to format the entire NAND chip.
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
unsigned short NAND__formatChip(unsigned short);

///
/// NAND chip format retry times before reporting fatal error.
#define FORMAT_RETRY	(10)

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(NAND_format, ".nandinit_code")
///
/// Function will format the nand flash. This function is built to support
/// multiple NAND chips.
///
/// @return
///				number of data sectors.
///
unsigned long NAND_format( void )
{
	unsigned short	num = 0;
	unsigned short	ii;
	unsigned short	startPhyBlock[NAND_CHIP_NUM];

	// bobris: contents may change below the sector cache.
	DCACHE_invalidate(DCACHE_NAND);
	// Physical block addresses of multiple chips might not
	// be contiguous.
	NAND__hwBlockMap(startPhyBlock);

	for( ii = 0; ii < NAND_CHIP_NUM; ii++ ) 
	{
			// Format chips. 
			num += NAND__formatChip(startPhyBlock[ii]);
	}

	// return total available data sectors.
	DCACHE_invalidate(DCACHE_NAND);
	return( (unsigned long) num * Nand.pagePerBlk );
}


#pragma CODE_SECTION(NAND__formatChip, ".nandinit_code")
/// 
/// Function formats NAND flash and returns number of read/writable data blocks.
/// Function will do low level format of the volume and rebuild the system data
/// in the following format, starting from first valid page. (a page is valid 
/// only when it sits in a valid block. )
/// 
/// @param startPhyBlock
///				starting physical block of current NAND chip.
/// @return
///				number of data sectors.
///
 
/*
 * +-------+------+----------+------+----------+------------------------------+
 * |Logical| Page |   Byte   | Byte |  Value   |         Descriptions         |
 * | Block#|Offset|  Offset  |  #   |          |                              |
 * +-------+------+----------+------+----------+------------------------------+
 * |   0   |  0   |      0   |  2   | 0x4449   | ManufactureID. ("DI")        |
 * +-------+------+----------+------+----------+------------------------------+
 * |   0   |  0   |      2   |  1   | 0xFF     | Reserved.                    |
 * +-------+------+----------+------+----------+------------------------------+
 * |   0   |  0   |      3   |  1   | 0x00     | FormatControlFlag. (NOTE 1)  |
 * +-------+------+----------+------+----------+------------------------------+
 * |   0   |  0   |      4   |  2   | 0x????   | PageSize. (In words)         |
 * +-------+------+----------+------+----------+------------------------------+
 * |   0   |  0   |      6   |  2   | 0x????   | PagePerBlock.                |
 * +-------+------+----------+------+----------+------------------------------+
 * |   0   |  0   |      8   |  2   | 0x????   | DataBlockNum.                |
 * +-------+------+----------+------+----------+------------------------------+
 * |       | ...  |          |      | 0xFF     | Reserved.                    |
 * +-------+------+----------+------+----------+------------------------------+
 * |   0   |  0   |    128   |  2   | 0x????   | MaxReplacementBlockNum.      |
 * +-------+------+----------+------+----------+------------------------------+
 * |   0   |  0   |    130   |  2   | 0x????   | ReplaceTablePhysicalBlock.   |
 * +-------+------+----------+------+----------+------------------------------+
 * |   0   |  0   |    132   |  2   | 0xFFFF   | Reserved.    						|
 * +-------+------+----------+------+----------+------------------------------+
 * |   0   |  0   |    134   |  2   | 0x????   | MapTablePhysicalBlock. 	   |
 * +-------+------+----------+------+----------+------------------------------+
 * |   0   |  0   |   ....   |      | 0xFF     | Reserved.                    |
 * +-------+------+----------+------+----------+------------------------------+
 * |   0   |  0   |    510   |  2   | 0x4D47   | Signature.                   |
 * +-------+------+----------+------+----------+------------------------------+
 * |   0   |  1   |    517   |  1   | 0x????   | FlushFlag.         (NOTE 2)  |
 * +-------+------+----------+------+----------+------------------------------+
 * |//////////////////////////////////////////////////////////////////////////|
 * +-------+------+----------+------+----------+------------------------------+
 * |   1   |  0   |          |      |          | Replacement table  (NOTE 3)  |
 * +-------+------+----------+------+----------+------------------------------+
 * |//////////////////////////////////////////////////////////////////////////|
 * +-------+------+----------+------+----------+------------------------------+
 * |   2   |  0   |          |      |          | MapTable           (NOTE 4)  |
 * +-------+------+----------+------+----------+------------------------------+
 * |//////////////////////////////////////////////////////////////////////////|
 * +-------+------+----------+------+----------+------------------------------+
 * |   3   |  0   |          |      |          | Data Area                    |
 * +-------+------+----------+------+----------+------------------------------+
 * |       |...   |          |      |          |                              |
 * +-------+------+----------+------+----------+------------------------------+
 * |   n   |      |          |      |          | n = 2 + DataBlockNum     		|
 * +-------+------+----------+------+----------+------------------------------+
 *
 * 
 * NOTE 1:	FormatControlFlag  
 *						0x0000: 	Disk normal.
 *						0x0001: 	Disk replacement area has been used up,
 *                        	reformat of the disk if recommended, 
 *									otherwise, disk might appear to be terribly slow.
 *
 * NOTE 2:	FlushFlag
 *						0xFF:		NAND is properly flushed.
 *						nonzero:	NAND is not flushed yet. This is treated as
 *									a fatal error and will cause a low-level reformat.
 *										
 * NOTE 3:	Replacement Table
 *									the first points to a swap block.
 *
 * NOTE 4:	MapTable			mapping between logical block and physical block
 *									only for the data blocks.
 *
 *
 * Redundant data definitions ( first page of each block ):
 * +--------------+--------+--------------------------------------------------+
 * | Byte Offset  | Byte # |                    Descriptions                  |
 * +--------------+--------+--------------------------------------------------+
 * |       0      |   5    | Reserved.                                        |
 * +--------------+--------+--------------------------------------------------+
 * |					|       	| BlockStatus, 0xFF: valid block.			         |
 * |       5      |   1    |              0xFE: problematic block.            |
 * |					|			|					other:invalid block.     				|
 * +--------------+--------+--------------------------------------------------+
 * |       6      |   10   | Reserved.                                        |
 * +--------------+--------+--------------------------------------------------+
 *
 * BlockStatus: this is to comply with SAMSUNG spec.
 */
unsigned short NAND__formatChip( unsigned short startPhyBlock )
{
	// Format retry counter to recursively handle format error. 
	static	short		retry = 0;	
	
	unsigned short 		secoffset;
	unsigned short		tmp;
	unsigned short		ii;
	unsigned short		phyBlock;
	unsigned short		logBlock;
	unsigned short		maxReplaceBlockNum;
	unsigned short		dataBlockNum;
	unsigned short *	pBuf;
	
	unsigned long		pMapTab;
	unsigned long		pTab;
	unsigned long		phySec;
	BOOL 				status;
	
	// Remove write protection. 
	CPLD_nWP = 0;
	
	// Check ID to get physical parameters. 
	if( NAND__checkID() == FALSE ) return 0L;

	// Allocate map table buffer and initialize it to all 0xFFFFs, 
	if( (pMapTab = GEN_malloc(Nand.totalBlkNum) ) == 0L ) return 0L;
	
	else 
	{		
		// Initialize block map table. 
		
		// Let's speed this up if memory is available. 
		pBuf = (unsigned short *)malloc(Nand.totalBlkNum*sizeof(unsigned short));
		if(pBuf)
		{
			for(ii=0; ii<Nand.totalBlkNum; ii++) pBuf[ii] = 0xFFFF;
			GEN_wrSRAM(pMapTab, pBuf, Nand.totalBlkNum);
			free(pBuf);
		}
		
		else
		{
			tmp = 0xFFFF;
			for(ii=0; ii<Nand.totalBlkNum; ii++) GEN_wrSRAM(pMapTab + ii, &tmp, 1);
		}		
	}


	// Check to build the entire block map table for all valid blocks if any. 
	phyBlock = startPhyBlock;

	logBlock = 0;
	
	while(1)
	{
		if( NAND__isBlockValid(phyBlock) ) 
		{		
			if( NAND__eraseBlock(phyBlock) )
			{				
				GEN_wrSRAM(pMapTab + logBlock++, &phyBlock, 1);
			}
			
			else
			{
				// Mark this block to be bad.
#ifdef HARD_CODED_OPTIMIZATION	
				phySec = ((unsigned long)phyBlock << 6) + 63;
#else
				phySec = ((unsigned long)Nand.pagePerBlk * phyBlock) + Nand.pagePerBlk - 1;
#endif
				
				ii = NAND_BLOCK_STATUS_BAD;
				
				NAND__writeRdnt(phySec, &ii, NAND_BLOCK_STATUS_BYTE, 1);
			}
		}
		
		if(++phyBlock >= (startPhyBlock + Nand.totalBlkNum) ) break;

	}

	// If less than (256)??? blocks left, flash is considered 
	// permanently damaged or worn out.
	// We'll try to revive it anyway, knowing that this revival
	// will bring the NAND to an unstable state by loosing all 
	// block information. But it is better than leaving the player dead.
	if( logBlock < 256 ) 
	{
		GEN_free(pMapTab);
		NAND_revive(Nand.totalBlkNum);		
		return (NAND__formatChip(startPhyBlock));
	}
	
	// Allocate sector buffer and initialize to all 0xFFFFs. 
	if ( (pBuf = (unsigned short *) 
			malloc(Nand.pageSz * sizeof(unsigned short)) ) 
			== NULL )
	{
		GEN_free(pMapTab);
		return 0L;
	}

	else 
	{
		// Initialize buffer to all empty. 
		for(ii= 0; ii<Nand.pageSz; ii++) *pBuf++ = 0xFFFF;
		pBuf -= Nand.pageSz;
	}

	// Rebuild and write the system data block hereafter, this
	// will revive the flash if there is valid blocks left. 
	
	pBuf[0] = NAND_MANUFACTURE_ID;	
	
	// Format control flag. 
	pBuf[1] = 0xFF00;				
	
	pBuf[2] = Nand.pageSz;			
	pBuf[3] = Nand.pagePerBlk;
	
	// Reserve 3.125% (1/32) of valid blocks for replacement and 
	// storing map table, system info etc. 
	dataBlockNum = logBlock - (logBlock >> 5);
	
	// Data block num. 
	pBuf[4] = dataBlockNum;			

	// System info, replacement map table, and block map table
	// take 3 blocks. 
	maxReplaceBlockNum = logBlock - dataBlockNum - 3;
	
	// Maximum replacement block num. 
	pBuf[64] = maxReplaceBlockNum;	
	
	// Replacement table physical block. 
	GEN_rdSRAM(pMapTab + 1, &pBuf[65], 1);
	
	// Block num per block map table. 
	//pBuf[66] = blockPerMapTab;		

	//the sector offset of map table in the replacement block
#ifdef HARD_CODED_OPTIMIZATION	
	secoffset =((64 - 2)>>5) + 2;
#else
	secoffset = ((Nand.pagePerBlk - 2)>>5) + 2;	
#endif

	pBuf[66] = secoffset;
	
	// backup table of data block map table. 
	GEN_rdSRAM(pMapTab + 2, &pBuf[67], 1);
		
	pBuf[255] = NAND_SIGNATURE;		

	status = TRUE;
	pTab = pMapTab + dataBlockNum + 3;
	GEN_rdSRAM(pMapTab + 1, &tmp, 1);
	phySec = (unsigned long)tmp*Nand.pagePerBlk;

	if(status &= NAND__write(phySec, pTab, maxReplaceBlockNum))
	{
		pTab = pMapTab + 3;
		phySec = phySec + secoffset;
		
		if(status &= NAND__write(phySec, pTab, dataBlockNum))
		{
			phySec = (unsigned long)tmp*Nand.pagePerBlk + Nand.pagePerBlk - 3;//2
			tmp = 0;
			NAND__writeRdnt(phySec,&tmp,NAND_BLOCK_STATUS_BYTE,1);
			
			GEN_rdSRAM(pMapTab, &tmp, 1);
			phySec = (unsigned long)tmp*Nand.pagePerBlk;	
		
			if( status &= NAND__writeSec(phySec, pBuf, FALSE))
			{
				tmp = 0;
				phySec = phySec + 1;//1
				NAND__writeRdnt(phySec,&tmp,NAND_BLOCK_STATUS_BYTE,1);
				
				phySec += 1;//1
				NAND__writeRdnt(phySec,&tmp,NAND_BLOCK_STATUS_BYTE,1);
			}
		}
	}
	
	if(!status)
	{
		GEN_free(pMapTab);	
		free(pBuf);
				
		if(++retry < FORMAT_RETRY ) 
				return NAND__formatChip(startPhyBlock);

		else return 0;
	}
	
	// End of chip formatting, reset retry counter. 
	retry = 0;
	GEN_free(pMapTab);
	free(pBuf);

	// return available data blocks. 
	return( dataBlockNum );
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
