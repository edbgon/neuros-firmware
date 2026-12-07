/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to support last good status.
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
//static unsigned short internpresvnum = 0;

// Not sure what happened to this variable, but it seems necessary to 
// make sure that it gets properly intialized upon disk initialization.
// -----------------------------------------------01/05/2004. MG.
unsigned short internpresvnum;

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/

//??? NOT SURE HOW TO COMMENT THIS MODULE. ???

#pragma CODE_SECTION(NAND__wrRpHis, ".nand_code")
//lack of a status to show now the mount is just do
BOOL NAND__wrRpHis(unsigned short physec , BOOL valid)
{
	unsigned short  lastnum;
	unsigned short  temp;
	unsigned long   pRpTab;
	unsigned long 	phySec;
	unsigned short 	phyBlock;
	
	//justify whether the space to be used is not enough
	if(Nand.curRpBlkNum <= (1 + NAND_PRESERVE_NUM))
	{
		Nand.flag |= (NAND_FLUSH_SYSINFO_PENDING|NAND_READ_ONLY);
		Nand.fmtCtrl = 0x01;
		return FALSE;	
	}
	
	pRpTab = Nand.pRpTab + 1;
	
	//get last inser value
	//the case: when you flush,you find the old block cannot be read,
	//and you just lay it in the replacement table
	if(internpresvnum)
		lastnum = internpresvnum - 1;
	else
		lastnum = NAND_PRESERVE_NUM - 1;
	
	//set the status to show I have changed the replacement table
	if( !(Nand.flag & NAND_FLUSH_PENDING) )
	{	
		if(Nand.currentpipo[0])
			phyBlock = Nand.rpTabPhyBlk[Nand.actvChip];
		else
			phyBlock = Nand.rpTabBackPhyBlk[Nand.actvChip];
			
#ifdef HARD_CODED_OPTIMIZATION
		phySec = (unsigned long)phyBlock<<6;
#else
		phySec = (unsigned long)phyBlock*Nand.pagePerBlk;
#endif

		temp = 0;
		//maybe i lose it carelessly
		NAND__writeRdnt(phySec + Nand.pagePerBlk - 2,&temp, 
						NAND_BLOCK_STATUS_BYTE,1);	
										
		if(!(Nand.flag & NAND_FLUSH_SYSINFO_PENDING))
		{
			NAND__writeRdnt(Nand.sysPhySec[Nand.actvChip] + Nand.pagePerBlk - 2, 
							&temp, 
							NAND_BLOCK_STATUS_BYTE, 
							1);	
							
			Nand.flag |= NAND_FLUSH_SYSINFO_PENDING;
		}
						
		Nand.flag |= NAND_FLUSH_PENDING;
	}
	
	//this way to use the valid=false 
	// a trick. 
	// when the flush operation find the old block is bad,and cannot be read,
	// and it is loaded at the site(lastnum).so the method is : pick it out 
	// and decrease the curRpBlkNum
	// but in order to decrease the size of program. so make use of the other 
	// condition below: when you use the first blk in the replacement table,
	// if you find it is bad.pick it out and decrease the curRpBlkNum
	// you'll find the similarity between them. so now I exchange the first 
	// block and the bad.and deal with it as the second condition	
	GEN_rdSRAM(pRpTab + lastnum , &temp , 1);
	if((physec == temp) && (!valid))
	{
		GEN_rdSRAM(Nand.pRpTab , &temp, 1);
		GEN_wrSRAM(pRpTab + lastnum, &temp, 1);
			
		GEN_wrSRAM(Nand.pRpTab , &physec , 1);
		
		// the used block being inserted is drcreased by one
		internpresvnum = lastnum;
	}
	
	if (physec == 0xFFFE)
	{
		GEN_rdSRAM(Nand.pRpTab , &physec , 1);
		valid = FALSE;
	}
	
	// pick out the last valid blok in the table,and set it in the first place
	// and now the last valid place in the table is free,you can use it
	GEN_rdSRAM(Nand.pRpTab + Nand.curRpBlkNum - 1 , &temp , 1);
	GEN_wrSRAM(Nand.pRpTab , &temp , 1);
		
	/*if (physec == 0xFFFE)
	{
		// just decrease the number
		Nand.curRpBlkNum--;
		
		Nand.flag |= NAND_SYSINFO_CHANGE;
	}
	else
	{*/
		// the valid show wether the "physec" is valid
		if(!valid)
		{
			if(NAND__markInvalidBlock(physec) == TRUE)
			{
				physec = 0xFFFE;
				GEN_wrSRAM(Nand.pRpTab + Nand.curRpBlkNum - 1, &physec, 1);

				Nand.curRpBlkNum--;
				Nand.flag |= NAND_SYSINFO_CHANGE;
			}
			else
				GEN_wrSRAM(Nand.pRpTab + Nand.curRpBlkNum - 1, &physec, 1);
		}
		else
		{
			// justify whether the dirty block need a erase opration
			if(Nand.flag & NAND_ERASE_NEED)
			{
				GEN_rdSRAM(pRpTab + internpresvnum, &temp , 1);
				NAND__eraseBlock(temp);
			}
	
			// in order to load the "physec",you must make the place free
			
			// pick the block placed in the site(pRpTab + NAND_PRESERVE_NUM + count) out,
			//GEN_rdSRAM(pRpTab + NAND_PRESERVE_NUM + count, &temp , 1);
			GEN_rdSRAM(pRpTab + NAND_PRESERVE_NUM, &temp , 1);
			
			//write it into the last place of the table
			// the place is just empty 
			GEN_wrSRAM(Nand.pRpTab + Nand.curRpBlkNum - 1 , &temp , 1);
			
			// pick the old blk in the place the physec needed out,and load it 
			GEN_rdSRAM(pRpTab + internpresvnum, &temp , 1);
			//GEN_wrSRAM(pRpTab + NAND_PRESERVE_NUM + count , &temp , 1);
			GEN_wrSRAM(pRpTab + NAND_PRESERVE_NUM , &temp , 1);
	
			// load it in the table
			GEN_wrSRAM(pRpTab + internpresvnum , &physec , 1);
	
			// increase the reserved number after the last writting system information 
			internpresvnum++;
			
			// increase the number,then just to justify whether the site leads to
			// the end of the table. if itis, then reset and begin at the beginning
			//count++;
			//if(count >= Nand.curRpBlkNum - NAND_PRESERVE_NUM - 1)
				//count = 0;
			
			// if all the reserved place is loaded new dirty block after the last 
			// writting system information.then do system information flushing,and 
			// reset the counter. 
			if(internpresvnum == NAND_PRESERVE_NUM)
			{
				//write sys information
				NAND__wrSysInfo();
						
				internpresvnum=0;
				Nand.flag |= NAND_ERASE_NEED;	
			}
		}	
	//}
	
	Nand.flag |= NAND_FLUSH_REPLACE_TAB_PENDING ;
	
	/*if(Nand.curRpBlkNum <= (1 + NAND_PRESERVE_NUM))
	{
		Nand.flag |= NAND_FLUSH_SYSINFO_PENDING;

		Nand.flag |= NAND_READ_ONLY;

		Nand.fmtCtrl = 0x01;

		return FALSE;	
	}*/

	return TRUE;
	
}

#pragma CODE_SECTION(NAND__getLastRpInsert, ".nand_code")
void NAND__getLastRpInsert()
{
	unsigned short lastnum;
	unsigned short temp;
	unsigned short phyBlk;
	
	if(internpresvnum)
		lastnum = internpresvnum - 1;
	else
		lastnum = NAND_PRESERVE_NUM - 1;
	
	GEN_rdSRAM(Nand.pRpTab + 1 + lastnum , &phyBlk, 1);	
	GEN_rdSRAM(Nand.pRpTab , &temp, 1);
	GEN_wrSRAM(Nand.pRpTab + 1 + lastnum, &temp, 1);	
	GEN_wrSRAM(Nand.pRpTab , &phyBlk , 1);
	
	internpresvnum = lastnum;	
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
