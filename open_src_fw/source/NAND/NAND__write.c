/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to contiguously write to block.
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
#pragma CODE_SECTION(NAND__write, ".nand_code")
/// 
/// Function writes the specified data back to specified sector(s), it is the 
/// caller's responsibility to make sure the corresponding sector(s) is/are
/// blank and cross block shall never happen.
///
/// @param phySec
///				starting physical sector.
///	@param pData
///				SRAM data pointer.
/// @param length
///				data length in words.
/// @return
///				TRUE if successfully written, otherwise FALSE.
///
BOOL NAND__write(	unsigned long 	phySec, 
					unsigned long 	pData,
				 	unsigned short 	length )
{
	unsigned short 	ii;
	unsigned short 	jj;
	unsigned short *pBuf;
	unsigned short  modlen;
	unsigned short 	buf[256];
	
	NAND_assert (phySec < NAND_SEC_CNT						   , NAND__WRITE);
	NAND_assert (pData != 0			  						   , NAND__WRITE2);
	
	ii = 0;
	while(length)
	{
		modlen = (length > Nand.pageSz)? Nand.pageSz : length;
		
	#ifdef HARD_CODED_OPTIMIZATION			
		GEN_rdSRAM((unsigned long)((unsigned long)pData + (ii<<8)), buf, modlen);
	#else
		GEN_rdSRAM((unsigned long)((unsigned long)pData + ii*Nand.pageSz), buf, modlen);
	#endif	
				
		pBuf = &buf[modlen];
		for(jj = modlen; jj < Nand.pageSz; jj++) *pBuf++ = 0xFFFF;

		if(NAND__writeSec(phySec + ii, buf, FALSE) == FALSE ) return FALSE;

		ii++;
		
		length -= modlen;	
	}
	
	return TRUE;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
