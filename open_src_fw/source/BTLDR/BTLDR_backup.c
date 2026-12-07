/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module places a copy of the boot table for Bootloader into NAND Flash.
///
/// <B>REVISION</B>
/// @li 12/17/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "btldr.h"				
#include "../flash/flash.h"		
#include "../nand/nand.h"		

/*-- LOCAL DEFINITIONS -------------------------------------------------------*/

/*-- STATIC DATA -------------------------------------------------------------*/
#define HEADER_SIZE		256
#define HEADER1_ADDR	(unsigned long)((0x2000&0x7ffe000)<<4|(0x2000&0x1fff)|0x8000)
#define HEADER2_ADDR	(unsigned long)((0x3000&0x7ffe000)<<4|(0x3000&0x1fff)|0x8000)
#define HEADER_CRC     	127

typedef struct stParamHeader
{
	int nPhysicalAddrHigh;
	int nPhysicalAddrLow;
	int nProgLengthHigh;
	int nProgLengthLow;
	int nProgCksumHigh;
	int nProgCksumLow;
	int Description;
}PARAM_HEADER;

static unsigned int __calcParamChecksum(struct stParamHeader *);
static BOOL __copybtldrtonand(struct stParamHeader *, unsigned long);

/*-- GLOBAL DATA -------------------------------------------------------------*/
#pragma DATA_SECTION(NandBuffer,  ".pflash_global")
#pragma DATA_SECTION(NandBuffer2, ".pflash_global")
long NandBuffer[HEADER_SIZE/2];
long NandBuffer2[HEADER_SIZE/2];

/*-- FUNCTIONS ---------------------------------------------------------------*/
#pragma CODE_SECTION(BTLDR_backup, ".pflash_code")
///
/// Function backs up bootloader into NAND flash.
/// 
/// @param pAddr
///			start logical NAND sector number of reserved sectors.
/// @return
///			TRUE if successfully backed up, otherwise FALSE.
///
BOOL BTLDR_backup(unsigned long pAddr)
{
	struct stParamHeader *	pstPHeaderReader;  	
	BOOL 					bResult;
	unsigned long 			ulStartSec;
	unsigned int 			unCalcChkSum;
	unsigned long 			ulReadHeaderChksum;
	
	ulStartSec = pAddr;
			
/* The way the flash chip works, if you write to one param block
 * the data in the other is corrupt.  Therefore we must see which
 * header is valid.
 */
 
 	/* Start with #2, most of the time the valid one */
	asm(" SSBX INTM");
 	PMST |= 0x0040; 	
 	 	
 	/* Get a copy of the header in FLASH, copy to RAM */
 	GEN_rdSRAM(HEADER2_ADDR, (unsigned short *)&NandBuffer[0], HEADER_SIZE);		
	pstPHeaderReader = (struct stParamHeader *)&NandBuffer[0];
 	
 	PMST &= ~0x0040;
 	asm(" RSBX INTM");

	/* Perform Checksum on Parameter Table */
	unCalcChkSum = __calcParamChecksum(pstPHeaderReader);		
	ulReadHeaderChksum = (NandBuffer[HEADER_CRC] & 0xffff0000) >> 16;
    
	if(unCalcChkSum != ulReadHeaderChksum)
	{
	 	asm(" SSBX INTM");
	 	PMST |= 0x0040;	 	

		/* Now check other header */
		/* Get a copy of the header in FLASH, copy to RAM */
		GEN_rdSRAM(HEADER1_ADDR, (unsigned short *)&NandBuffer[0], HEADER_SIZE);		
		pstPHeaderReader = (struct stParamHeader *)&NandBuffer[0];

	 	PMST &= ~0x0040;	 	
	 	asm(" RSBX INTM");

		/* Perform Checksum on Parameter Table */
		unCalcChkSum = __calcParamChecksum(pstPHeaderReader);		
		ulReadHeaderChksum = (NandBuffer[HEADER_CRC] & 0xffff0000) >> 16;
    
		if(unCalcChkSum != ulReadHeaderChksum)
			bResult = FALSE;
		else
			bResult =  __copybtldrtonand(pstPHeaderReader, ulStartSec);			
	}
	else
		bResult =  __copybtldrtonand(pstPHeaderReader, ulStartSec);			
	    
	
	return(bResult);    
}


#pragma CODE_SECTION(__copybtldrtonand, ".pflash_code")
// This function reads the boot table informationf from the pointer
// pstPHeaderReader.  Then copies the entire boot table for Bootloader
// into NAND flash 256 bytes at a time, which is the sector size in the	NAND.
// ulStartSec: start logical NAND sector number of reserved sectors.
// Return: TRUE if successful, otherwise FALSE.
BOOL __copybtldrtonand(struct stParamHeader *pstPHeaderReader, unsigned long ulStartSec)
{
	unsigned int 	unReadLow;
	unsigned int 	unDataSize;	
	long 			k;
	unsigned long 	ulNumofBytes;
	BOOL 			bResult;
	unsigned long 	ulConvertedAddr = 0;			
	unsigned long 	ulBranchAddress;	
	
	bResult = TRUE;     
	
 	/* Now read length of program that needs to be CRCed */		
	ulNumofBytes = pstPHeaderReader->nProgLengthHigh;
	ulNumofBytes = (unsigned long)((ulNumofBytes << 16) | 
					(unsigned int)pstPHeaderReader->nProgLengthLow);			

	/* Read physical address/Checksum to jump to before writing over data array */
	ulBranchAddress = pstPHeaderReader->nPhysicalAddrHigh;
   	unReadLow = pstPHeaderReader->nPhysicalAddrLow;
   	ulBranchAddress = ((ulBranchAddress << 16) | unReadLow);
    
        asm (" nop");
      	asm (" nop");
		
	ulConvertedAddr = FLASH_flash2dspAddr(ulBranchAddress);				

	k = 0;
	while((bResult == TRUE) && (k < ulNumofBytes))
	{
		unDataSize = (k + HEADER_SIZE) > ulNumofBytes ? (ulNumofBytes - k) : HEADER_SIZE;
    	
    	/* Get a copy of the header in FLASH, copy to RAM */
    	GEN_rdSRAM(ulConvertedAddr, (unsigned short *)&NandBuffer[0], unDataSize);		

		bResult = NAND_writeSec(ulStartSec, (unsigned short *)&NandBuffer[0], 0);	  	
  		if(bResult == TRUE)
  		{
			bResult = NAND_readSec(ulStartSec, (unsigned short *)&NandBuffer2[0], 0);		
  			k += unDataSize;
  			++ulStartSec;				
  			ulBranchAddress = ulBranchAddress + unDataSize;
  			ulConvertedAddr = FLASH_flash2dspAddr(ulBranchAddress);				
		}
	}
	
	return(bResult);
}

#pragma CODE_SECTION(__calcParamChecksum, ".pflash_code")
// Function calculates the header checksum.
// Please note, this file is debugged and integrated with image.exe
//    Both programs must come up with the SAME checksum values.
static unsigned int __calcParamChecksum(struct stParamHeader *pstPHeaderReader)
{
 	unsigned int 	unCalcCheckSum = 0;
 	char *			pcReader;
 	unsigned char 	k;
 
 	pcReader = (char *)pstPHeaderReader;
 
 	for(k = 0; k < (HEADER_SIZE-2); ++k)
 	{
   		unCalcCheckSum = unCalcCheckSum + *(pcReader + k);    
 	}
 
    unCalcCheckSum = (((~unCalcCheckSum)  + 1) & 0xffff);
    
 	return(unCalcCheckSum);
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
