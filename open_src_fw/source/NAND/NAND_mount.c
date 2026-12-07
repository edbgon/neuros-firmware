/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to mount the NAND media.
///
/// <B>REVISION</B>
/// @li 10/07/2003 M.GAO	<br>
///     Initial creation.
/// @li 11/25/2003 M.GAO	<br>
///		Added code to treat read-only NAND as a mount failure.
/// @li 03/04/2004 M.GAO	<br>
///		Verify block before erasing, report error to caller.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "nand.h"
#include "nand_assert.h"
#include "../DCACHE/dcache.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
unsigned short 	NAND__loadTab(unsigned long, unsigned long, unsigned short);
BOOL 			NAND__mount(unsigned short);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
// See comment in NAND_wrRpHis.c.
extern unsigned short internpresvnum;

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(NAND_mount, ".nandinit_code")
///
/// Function initializes NAND flash interface.
///
/// @return
///				 The max address can be accessed to.
///
unsigned long NAND_mount( void )
{
	unsigned int 	i;
	unsigned int 	count;
	unsigned long 	phySec;
	unsigned short	ii;
	unsigned short	temp;
	unsigned long	pRpTab;
	unsigned short	dataBlkNum;
	unsigned short	rpBlkNum;
	unsigned short *pD1;
	unsigned short *pD2;

	// bobris: contents may change below the sector cache.
	DCACHE_invalidate(DCACHE_NAND);
	// See comment in NAND_wrRpHis.c.
	internpresvnum = 0;

	Nand.flag = 0;
	dataBlkNum = 0;
	rpBlkNum = 0;

	// Initialize the hardware interface. 
	pD1 = &Nand.dataBlkNum[0];
	pD2 = &Nand.maxRpBlkNum[0];
	for(ii = 0; ii < NAND_CHIP_NUM; ii++) 
	{
		if( NAND__mount(ii)==FALSE) return 0L;

		if (*pD1 > dataBlkNum ) 
			dataBlkNum = *pD1;

			// Search the max number of replacement blocks.
		if (*pD2 > rpBlkNum ) 
			rpBlkNum = *pD2;
		
		pD1++; pD2++;
	}	
	

	// Allocate data block map table, buffer map table upto
	// one block.
	if ( (Nand.pMapTab = GEN_malloc(dataBlkNum) ) == 0L )
	{
		// Out of memory, fatal error.
		SYS_die(NAND_MOUNT);
	}

	
	// Allocate replace block table, assuming replacement block
	// map table is always less than one block. 
	if( (Nand.pRpTab = GEN_malloc(rpBlkNum) ) == 0L)
	{
		GEN_free(Nand.pMapTab);
		// Out of memory, fatal error.
		SYS_die(NAND_MOUNT2);
	}

	// Load the replacement block table of the first chip. 
	 if(Nand.currentpipo[0])
	 	temp = Nand.rpTabPhyBlk[0];
	 else
	 	temp = Nand.rpTabBackPhyBlk[0];
	 
#ifdef HARD_CODED_OPTIMIZATION	
		phySec = (unsigned long)temp<<6;
#else
		phySec = (unsigned long)temp*Nand.pagePerBlk;
#endif	
	 	
	if( (Nand.curRpBlkNum = NAND__loadTab(phySec,Nand.pRpTab, rpBlkNum) ) == 0 ) 
	{
		// No replacement blocks, flash is read-only.
		Nand.flag |= NAND_READ_ONLY;
		
		// Current no GUI support for a read-only NAND. we'll simply return 
		// failure here.
		GEN_free(Nand.pMapTab);			
		GEN_free(Nand.pRpTab);
		return 0L;		
	}
	
	// Read the first map table block if map table covers multiple blocks,
	// otherwise read back the entire map table. 
	if( NAND__loadTab(phySec + Nand.mapTabPhySecOffset[0], Nand.pMapTab, dataBlkNum) == 0 )
	{
		GEN_free(Nand.pMapTab);			
		GEN_free(Nand.pRpTab);
		return 0L;
	}

	if(Nand.flag & NAND_ERASEALL_NEED)
	{
		if ((pRpTab = GEN_malloc(Nand.curRpBlkNum)) == 0L )
		{
			// Out of memory, fatal error.
			SYS_die(NAND_MOUNT3);
		}
		
		count=0;
		
		for(i=0;i<Nand.curRpBlkNum;i++)
		{
			GEN_rdSRAM(Nand.pRpTab + i, &temp, 1);
			
			if(temp >= NAND_BLOCK_CNT)
			{
				GEN_free(Nand.pMapTab);			
				GEN_free(Nand.pRpTab);
				GEN_free(pRpTab);
				return 0L;
			}
			
			if(NAND__isBlockValid(temp))
			{
				if( NAND__eraseBlock(temp))
				{	
					GEN_wrSRAM(pRpTab+count, &temp, 1);
					count++;
				}
				
				else
				{
				#ifdef HARD_CODED_OPTIMIZATION	
					phySec = ((unsigned long)temp << 6) + 63;
				#else
					phySec = ((unsigned long)Nand.pagePerBlk * temp) + Nand.pagePerBlk - 1;
				#endif
				
					ii = NAND_BLOCK_STATUS_BAD;
				
					NAND__writeRdnt(phySec, &ii, NAND_BLOCK_STATUS_BYTE, 1);
				}
			}
		}		
		
		GEN_free(Nand.pRpTab);		
		Nand.pRpTab = pRpTab;		
		Nand.curRpBlkNum = count;
				
		Nand.flag &= ~NAND_ERASEALL_NEED;	
	}
	
	else if(Nand.flag & NAND_ERASE_NEED)
	{
		for(ii=0;ii<NAND_PRESERVE_NUM;ii++)
		{
			GEN_rdSRAM(Nand.pRpTab + 1 + ii, &temp , 1);
		
			if(temp >= NAND_BLOCK_CNT)
			{
				GEN_free(Nand.pMapTab);			
				GEN_free(Nand.pRpTab);
				return 0L;
			}
			// do not consider the block as bad
			NAND__eraseBlock(temp);
		}
		
		Nand.flag &= ~NAND_ERASE_NEED;
	}

	// Initialize global controls. 
	Nand.actvBlkEndSec = (unsigned long)NAND_INVALID_SEC;
	Nand.actvSec = (unsigned long)NAND_INVALID_SEC;

	Nand.actvChip = 0;

	// Calculate valid flash size. 
	dataBlkNum = 0;
	pD1 = &Nand.dataBlkNum[0];
	for(ii = 0; ii < NAND_CHIP_NUM; ii++) 
	{
		dataBlkNum += *pD1;
		pD1++;
	}


#ifdef HARD_CODED_OPTIMIZATION	
	Nand.nativeMaxAddr = ( (unsigned long)dataBlkNum << 6 ) - 1;
#else
	Nand.nativeMaxAddr = ( (unsigned long)dataBlkNum * Nand.pagePerBlk ) - 1;
#endif

	return Nand.nativeMaxAddr;
}

#pragma CODE_SECTION(NAND__mount, ".nandinit_code")
///
/// Function initializes NAND flash hardware and read back the system 
/// information.
/// 
/// @param chip
///			NAND chip index.
///	@return
///			TRUE if successfully mounted, otherwise FALSE.
///
BOOL NAND__mount( unsigned short chip )
{
	unsigned short		phyBlock;
	unsigned long 		phySec;
	unsigned short		buf[256];
	unsigned short		ii;
	unsigned short		startPhyBlock[NAND_CHIP_NUM];

	Nand.flag = 0;
	
	// remove write protection, make the entire chip writable. 
	CPLD_nWP = 0;
	
	if( NAND__checkID() == FALSE )	return FALSE;

	// Physical block addresses of multiple chips might not
	// be contiguous.
	NAND__hwBlockMap(startPhyBlock);

	phyBlock = startPhyBlock[chip];
	
	// Search for the first valid block, which should 
	// contain system info sector. 
	while(NAND__isBlockGood(phyBlock) == FALSE)
	{		
		// No valid block available, volume damaged or unformatted. 
		if(++phyBlock > (Nand.totalBlkNum + startPhyBlock[chip]) ) 	
			return FALSE;
	}

#ifdef HARD_CODED_OPTIMIZATION	
	Nand.sysPhySec[chip] = (unsigned long)phyBlock<<6;
#else
	Nand.sysPhySec[chip] = phyBlock*Nand.pagePerBlk;
#endif

	NAND__readRdnt(Nand.sysPhySec[chip] + 2,&ii,NAND_BLOCK_STATUS_BYTE,1);
	if(ii != 0x00)	return FALSE;
		
	// Read back system info sector. 
	if(NAND__readSec(Nand.sysPhySec[chip], buf, FALSE) == FALSE)
	{
		/* Fatal error!, system area is unreadable. */
		return FALSE;
	}

	
	// Check manufacture ID and disk signature. 
	if( (buf[0] != NAND_MANUFACTURE_ID) || 
		(buf[255] != NAND_SIGNATURE) )	return FALSE;
	
	// Check if format control flag has been set. 
	if( (Nand.fmtCtrl = buf[1] & 0x00FF) != 0)
	{			
		// Format flag has been set, there is no replacement 
		// block left, entire flash will be read only. 
		Nand.flag |= NAND_READ_ONLY;		
	}
	
	Nand.pageSz = buf[2];

	// Page size other than 0x100 words is not supported. 
	if(Nand.pageSz != 0x100) return FALSE;

	Nand.pagePerBlk = buf[3];

	Nand.dataBlkNum[chip] = buf[4];
	
	Nand.maxRpBlkNum[chip] = buf[64];

	Nand.rpTabPhyBlk[chip] = buf[65];
	
	Nand.mapTabPhySecOffset[chip] = buf[66];
	
	// Read the map table of data block map table. 
	Nand.rpTabBackPhyBlk[chip] = buf[67];
	
#ifdef HARD_CODED_OPTIMIZATION	
		//phySec = ((unsigned long)(Nand.rpTabPhyBlk[chip]))<<6;
		phySec = ((unsigned long)buf[65])<<6;
#else
		//phySec = ((unsigned long)(Nand.rpTabPhyBlk[chip]))*((unsigned long)Nand.pagePerBlk);
		phySec = ((unsigned long)buf[65])*((unsigned long)Nand.pagePerBlk);
#endif

	NAND__readRdnt(phySec + Nand.pagePerBlk - 3, &ii, NAND_BLOCK_STATUS_BYTE, 1);

	Nand.currentpipo[chip] = (ii != 0xFF);
	if(!(Nand.currentpipo[chip]))
	// too complicate, unreadable
	//if(!(Nand.currentpipo[chip] = (ii != 0xFF)))
	{	
#ifdef HARD_CODED_OPTIMIZATION	
		//phySec = ((unsigned long)(Nand.rpTabBackPhyBlk[chip]))<<6;
		phySec = ((unsigned long)buf[67])<<6;
#else
		//phySec = ((unsigned long)(Nand.rpTabBackPhyBlk[chip]))*((unsigned long)Nand.pagePerBlk);
		phySec = ((unsigned long)buf[67])*((unsigned long)Nand.pagePerBlk);
#endif
	
	}
	phySec = phySec + Nand.pagePerBlk - 2;
	
	/*if(ii != 0xFF)
		Nand.currentpipo[chip] = TRUE;
	else
		Nand.currentpipo[chip] = FALSE;
	*/	
	
	// Read back FlushFlag. 
	//phySec = Nand.sysPhySec[chip] + Nand.pagePerBlk - 2;
	NAND__readRdnt(Nand.sysPhySec[chip] + Nand.pagePerBlk - 2, &ii, NAND_BLOCK_STATUS_BYTE, 1);
	
	if(ii != 0xFF)
	{
		NAND__readRdnt(phySec, &ii, NAND_BLOCK_STATUS_BYTE, 1);
		if(ii != 0xFF)
			Nand.flag |= NAND_ERASEALL_NEED;
		else
			Nand.flag |= NAND_ERASE_NEED;
	}
	
	return (TRUE);
}

#pragma CODE_SECTION(NAND__loadTab, ".nandinit_code")
///
/// Function loads the specified map table and returs of length of the table 
/// in words. It is the caller's responsibility to make sure that read will
/// NOT cross block boundary.
///
/// @param phyBlk
///				table starting physical block.
/// @param pTab
///				SRAM table pointer.
/// @param maxLen
///				maximum table length in words.
/// @return
///				length of table in words.
///
unsigned short NAND__loadTab(	unsigned long physec, 
								unsigned long pTab,
								unsigned short maxLen )
{
	unsigned short	count;
	unsigned short	ii;
	unsigned short	buf[256];
	unsigned short  temp;

	ii = 0;
	count = maxLen;
	while(count)
	{
		if(NAND__readSec(physec + ii, buf, FALSE) == FALSE ) return 0;
		
		if(count > Nand.pageSz)
			temp = Nand.pageSz;
		else
			temp = count;
		
		GEN_wrSRAM(pTab, buf, temp);

		pTab += temp;
		count -= temp;
		ii++;
	}
	
	while(temp--)
	{
		// if buf[temp] equal to 0xFFFF or 0xFFFE, the following will equal to zero,
		// else it doesnot
		if((~buf[temp])>>1)	break;
		count++;
	}
	
	return (maxLen - count);
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
