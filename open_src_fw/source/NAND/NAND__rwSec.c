/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides NAND read write access functions.
///
/// <B>REVISION</B>
/// @li 10/07/2003 M.GAO	<br>
///     Initial creation.
/// @li 06/07/2004 M.GAO	<br>
///		256MB chip needs a wider address space.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "nand.h"
#include "nand_assert.h"
#include "nand_ecc.h"		// bobris: own ECC, replaces SanDisk eccutil

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
static void ReadAndEncode256bytes(USHORT *, BOOL, USHORT *);
static void WriteAndEncode256bytes(USHORT *, BOOL, USHORT *);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(NAND__readSec, ".nand_code")
///
/// Function reads back the specified page/sector.
///
/// @param phySec
///				physical NAND sector number.
/// @param pBuf
///				sector data buffer pointer.
/// @param swap
///				byte swap control.
/// @return
///				TRUE if successfully read, otherwise FALSE.
///
BOOL NAND__readSec(unsigned long phySec, unsigned short * pBuf, BOOL swap )
{

	unsigned short   ii;
	unsigned long    columnAddr;

	unsigned short   temp0, temp1;
	unsigned char 	 addr_0_7;
	unsigned char 	 addr_9_16;
	unsigned char 	 addr_17_24;
	unsigned char 	 addr_25_27;

	unsigned char 	 redundant[16];
	USHORT			 ecc1[3], ecc2[3];

	unsigned short * pData = pBuf;
	
	NAND_assert (phySec < NAND_SEC_CNT, NAND__READSEC);
	NAND_assert (pBuf != NULL, NAND__READSEC2);

	NAND_WAIT4READY(temp0);

	// Assert CLE: write to the port will set CLE to HIGH.
	CPLD_CLE = 0;

	// NAND chip 0, write to the port will enable CE0
	CPLD_CE0 = 0;

	// Form the column address on whole pages  
	columnAddr = (unsigned long) (phySec << 9);

	// Parse the column address  
	//addr_0_7 =	(unsigned char)(columnAddr) & 0xFF;
	addr_0_7 =	0;
	addr_9_16 = (unsigned char)((unsigned long)columnAddr >> 9) & 0xFF;
	addr_17_24 = (unsigned char)((unsigned long)columnAddr >> 17) & 0xFF;
	addr_25_27 = (unsigned char)((unsigned long)columnAddr >> 25) & 0x7;

	// send 'Read Mode (1)' command  
	CPLD_RDWR = NAND_CMD__READ1;

	// Deassert CLE: read from the port will reset CLE to LOW  
	temp0 = CPLD_CLE;

	// Assert ALE, TBD by cpld code  
	CPLD_ALE = 0;

	// send address to NAND chip  
	CPLD_RDWR = addr_0_7;
	CPLD_RDWR = addr_9_16;
	CPLD_RDWR = addr_17_24;
	CPLD_RDWR = addr_25_27;

	// Deassert ALE, TBD by cpld code  
	temp0 = CPLD_ALE;
	
	// Wait for Ready/#Busy signal (input on D0) goes to HIGH.  	
	NAND_WAIT4READY(temp0);


	// Read sector  
	ReadAndEncode256bytes( pBuf, swap, ecc1);
	ReadAndEncode256bytes( pBuf+128, swap, ecc2);

	//Read redundant area.	  
	pBuf = (unsigned short *)redundant;
	
	for(ii = 0; ii < 16; ii++)
	{
		*pBuf++ = (CPLD_RDWR & 0x00FF);
	}
	
	if( NAND_eccCorrectSpare((USHORT *)redundant) )
	{
	    // Deassert CE, read from the port will disable CE0
	    temp1 = CPLD_CE0;

	    if( NAND_eccCorrect256(pData, swap, (USHORT *)&redundant[NAND_ECC1_1_OFFSET], ecc1) &&
	        NAND_eccCorrect256(pData + 128, swap, (USHORT *)&redundant[NAND_ECC2_1_OFFSET], ecc2) )
	    {
	        return TRUE;
	    }
	}

    // Mark the block to be invalid, the caller will then try to handle the error.
    // Well, nobody can handle the read error, the caller will eventually reformat
    // the chip.
      
#ifdef HARD_CODED_OPTIMIZATION	
	if(NAND__markInvalidBlock((unsigned long)phySec>>6) == FALSE )
	{
	    NAND__markInvalidBlock((unsigned long)phySec>>6);
	}
#else
	if(NAND__markInvalidBlock((unsigned long)(phySec) / Nand.pagePerBlk) == FALSE)
	{
	    NAND__markInvalidBlock((unsigned long)(phySec) / Nand.pagePerBlk);
	}
#endif
	
    return FALSE;

}// BOOL NAND__readSec( unsigned long phySec, unsigned short * pBuf, BOOL swap )  


#pragma CODE_SECTION(NAND__readDataSec, ".nand_code")
///
/// Function reads back to verify the specified data page/sector.
///
/// @param phySec
///				physical NAND sector number.
/// @param pBuf
///				pointer to data sent to sector.
/// @return
///				TRUE if no error found, otherwise FALSE.
///
BOOL NAND__readDataSec( unsigned long phySec, unsigned short * pBuf, BOOL swap)
{

	unsigned short  ii;
	unsigned long	columnAddr;

	unsigned short  temp0, temp1, value;
	unsigned char 	addr_0_7;
	unsigned char 	addr_9_16;
	unsigned char 	addr_17_24;
	unsigned char 	addr_25_27;
	BOOL			ret;

	NAND_assert (phySec < NAND_SEC_CNT, NAND__READDATASEC);
	NAND_assert (pBuf != NULL, NAND__READDATASEC2);
	
	NAND_WAIT4READY(temp0);
	
	// Assert CLE: write to the port will set CLE to HIGH
	CPLD_CLE = 0;	

	// NAND chip 0, write to the port will enable CE0
	CPLD_CE0 = 0;

	// Form the column address on whole pages 
	columnAddr = (unsigned long) (phySec << 9);

	// Parse the column address
	//addr_0_7 =	(unsigned char)(columnAddr) & 0xFF;
	addr_0_7 =	0;
	addr_9_16 = (unsigned char)((unsigned long)columnAddr >> 9) & 0xFF;
	addr_17_24 = (unsigned char)((unsigned long)columnAddr >> 17) & 0xFF;
	addr_25_27 = (unsigned char)((unsigned long)columnAddr >> 25) & 0x7;

	// send 'Read Mode (1)' command
	CPLD_RDWR = NAND_CMD__READ1;

	// Deassert CLE: read from the port will reset CLE to LOW
	temp0 = CPLD_CLE;

	// Assert ALE, TBD by cpld code
	CPLD_ALE = 0;

	// send address to NAND chip
	CPLD_RDWR = addr_0_7;
	CPLD_RDWR = addr_9_16;
	CPLD_RDWR = addr_17_24;
	CPLD_RDWR = addr_25_27;

	// Deassert ALE, TBD by cpld code
	temp0 = CPLD_ALE;
	
	ret = TRUE;	
	// Wait for Ready/#Busy signal (input on D0) goes to HIGH.	
	NAND_WAIT4READY(temp0);

	// Read sector to verify.
	for(ii = 0; ii < 256; ii++)
	{
		temp0 = CPLD_RDWR;
		temp1 = CPLD_RDWR;

		value = (swap == TRUE)? (temp1<<8)|(temp0 & 0x00ff):
								(temp0<<8)|(temp1 & 0x00ff);
		
		if(*pBuf != value) 
		{
			ret = FALSE;			
			break;
		}
		
		pBuf++;
	}


	// Deassert CE, read from the port will disable CE0
	temp1 = CPLD_CE0;

	return ret;
} //BOOL NAND__readDataSec( unsigned long phySec, unsigned short * pBuf, BOOL swap)

#pragma CODE_SECTION(NAND__writeSec, ".nand_code")
///
/// Function writes to the specified blank page/sector.
///
/// @param phySec
///				physical NAND sector number.
/// @param pBuf
///				sector data buffer pointer.
/// @param swap
///				byte swap control.
/// @return
///				TRUE if successfully written, otherwise FALSE.
/// 
BOOL NAND__writeSec( unsigned long phySec, unsigned short * pBuf, BOOL swap )
{
	unsigned short   ii;
	unsigned long    columnAddr;
	unsigned short   temp;
	unsigned char    addr_0_7;
	unsigned char    addr_9_16;
	unsigned char    addr_17_24;
	unsigned char    addr_25_27;
	unsigned short * pData;	
	unsigned char 	 redundant[16]; // 16 redundant bytes.

	NAND_assert (phySec < NAND_SEC_CNT, NAND__WRITESEC);
	NAND_assert (pBuf != NULL, NAND__WRITESEC2);
	
	ii = 16;
	pData = (unsigned short *)&redundant[0];
	while(ii--)*pData++ = 0x00ff;
	
	NAND_WAIT4READY(temp);

	// Remove write protection  
	//CPLD_nWP = 0;

	// Assert CLE: write to the port will set CLE to HIGH  
	CPLD_CLE = 0;

	// NAND chip 0, write to the port will enable CE0  
	CPLD_CE0 = 0;

	// Form the column address on whole pages  
	columnAddr = (unsigned long) ((unsigned long)phySec << 9);

	// Parse the column address  
	//addr_0_7 =	(unsigned char)(columnAddr) & 0xFF;
	addr_0_7 =	0;
	addr_9_16 = (unsigned char)((unsigned long)columnAddr >> 9) & 0xFF;
	addr_17_24 = (unsigned char)((unsigned long)columnAddr >> 17) & 0xFF;
	addr_25_27 = (unsigned char)((unsigned long)columnAddr >> 25) & 0x7;


	// send 'Read Mode (1)' command to set the pointer in A area on NAND chip	  
	CPLD_RDWR = NAND_CMD__READ1;

	// send 'Serial Data input' command  
	CPLD_RDWR = NAND_CMD__DATAIN;

	// Deassert CLE: read from the port will reset CLE to LOW  
	temp = CPLD_CLE;

	// Assert ALE, TBD by cpld code  
	CPLD_ALE = 0;

	// send address to NAND chip  
	CPLD_RDWR = addr_0_7;
	CPLD_RDWR = addr_9_16;
	CPLD_RDWR = addr_17_24;
	CPLD_RDWR = addr_25_27;

	// Deassert ALE, TBD by cpld code  
	temp = CPLD_ALE;

	// send data  	
	// Send and encode first 256 bytes  
	WriteAndEncode256bytes(pBuf, swap, (USHORT *)&redundant[NAND_ECC1_1_OFFSET]);

	// Send and encode second 256 bytes  
	WriteAndEncode256bytes(pBuf+128, swap, (USHORT *)&redundant[NAND_ECC2_1_OFFSET]);
	

	NAND_eccEncodeSpare((USHORT *)redundant);

	// Sending out redundant data.	   
	pData = (unsigned short *)&redundant[0];
	ii = 16;	
	while(ii--)	CPLD_RDWR = *pData++;
	

	// Assert CLE: write to the port will set CLE to HIGH  
	CPLD_CLE = 0;
	
	// send 'Auto Program (True)' command  
	CPLD_RDWR = NAND_CMD__AUTO_PROGRAM_TRUE;


	// Wait for Ready/#Busy signal (input on D0) goes to HIGH.  
	NAND_WAIT4READY(temp);

	
	// Restore write protection  
	//temp = CPLD_nWP;	
#ifdef NAND_PWR_SUPPORT
	// Check to see if there was any error.	  
	return NAND__readDataSec(phySec, pBuf, swap);
#else
	// send 'Status Read (1)' command  
	CPLD_RDWR = NAND_CMD__STATUS_READ1;

	// Deassert CLE: read from the port will reset CLE to LOW  
	temp = CPLD_CLE;

	// Restore write protection  
	//addr_0_7 = CPLD_nWP;

	// Read status data  
	temp = CPLD_RDWR;

	// Deassert CE, read from the port will disable CE0  
	addr_0_7 = CPLD_CE0;

	NAND_ClearReadWriteBusy();
	
	if ( (temp & 0x0001 ) == 0 ) 
	{
		// programming pass  
		return (TRUE);
	}	
	else 
	{
		// programming fail  
		return (FALSE);
	}
#endif
}


#pragma CODE_SECTION(NAND__writeDataSec, ".nand_code")
///
/// Function writes data to the specified blank page/sector.
///
/// @param phySec
///				physical NAND sector number.
/// @param pBuf
///				sector data buffer pointer.
/// @param swap
///				byte swap control.
/// @return
///				TRUE if successfully written, otherwise FALSE.
/// 
void NAND__writeDataSec( unsigned long phySec, unsigned short * pBuf, BOOL swap )
{
	unsigned short  ii;
	unsigned long	columnAddr;

	unsigned short  temp;
	unsigned char 	addr_0_7;
	unsigned char 	addr_9_16;
	unsigned char 	addr_17_24;
	unsigned char 	addr_25_27;
	unsigned char 	redundant[16];	// 16 redundant bytes.
	unsigned char *	pC;
	
	NAND_assert (phySec < NAND_SEC_CNT, NAND__WRITEDATASEC);
	NAND_assert (pBuf != NULL, NAND__WRITEDATASEC2);
	
	ii = 16;
	pC = &redundant[0];
	while(ii--)*pC++ = 0x00ff;
	
	// Wait till interface is ready.	 
	NAND_WAIT4READY(temp);
	
	// Remove write protection
	//CPLD_nWP = 0;

	// Assert CLE: write to the port will set CLE to HIGH
	CPLD_CLE = 0;

	// NAND chip 0, write to the port will enable CE0 
	CPLD_CE0 = 0;

	// Form the column address on whole pages 
	columnAddr = (unsigned long) ((unsigned long)phySec << 9);

	// Parse the column address 
	//addr_0_7 =	(unsigned char)(columnAddr) & 0xFF;
	addr_0_7 =	0;
	addr_9_16 = (unsigned char)((unsigned long)columnAddr >> 9) & 0xFF;
	addr_17_24 = (unsigned char)((unsigned long)columnAddr >> 17) & 0xFF;
	addr_25_27 = (unsigned char)((unsigned long)columnAddr >> 25) & 0x7;

	// send 'Read Mode (1)' command to set the pointer
	// in A area on NAND chip
	CPLD_RDWR = NAND_CMD__READ1;

	// send 'Serial Data input' command
	CPLD_RDWR = NAND_CMD__DATAIN;

	// Deassert CLE: read from the port will reset CLE to LOW
	temp = CPLD_CLE;

	// Assert ALE, TBD by cpld code
	CPLD_ALE = 0;

	// send address to NAND chip
	CPLD_RDWR = addr_0_7;
	CPLD_RDWR = addr_9_16;
	CPLD_RDWR = addr_17_24;
	CPLD_RDWR = addr_25_27;

	// Deassert ALE, TBD by cpld code 
	temp = CPLD_ALE;

	// send data
	// Send and encode first 256 bytes
	WriteAndEncode256bytes(pBuf, swap, (USHORT *)&redundant[NAND_ECC1_1_OFFSET]);

	// Send and encode second 256 bytes
	WriteAndEncode256bytes(pBuf+128, swap, (USHORT *)&redundant[NAND_ECC2_1_OFFSET]);
	
	NAND_eccEncodeSpare((USHORT *)redundant);

	// Sending out redundant data.
	pBuf = (unsigned short *)redundant;	
	for( ii = 0; ii < 16; ii++)	CPLD_RDWR = *pBuf++;
	

	// Assert CLE: write to the port will set CLE to HIGH
	CPLD_CLE = 0;
	
	// send 'Auto Program (True)' command
	CPLD_RDWR = NAND_CMD__AUTO_PROGRAM_TRUE;

	// Deassert CLE: read from the port will reset CLE to LOW
	temp = CPLD_CLE;
	temp = 0;

	// Deassert CE, read from the port will disable CE0
	addr_0_7 = CPLD_CE0;
}// void NAND__writeDataSec( unsigned long phySec, unsigned short * pBuf, BOOL swap )


/*------------------------------------------------------------------------------------*/
// bobris (ROADMAP item 4): the per-byte loop is now NAND__readData.asm.
typedef struct
{
	USHORT *	data;
	USHORT		wall;		// XOR of all 128 words
	USHORT		wk[7];		// XOR of the words whose index has bit k set
} NAND_XOR;
extern void NAND__read128(USHORT * dst);
extern void NAND__xorSums(NAND_XOR * x);
extern void NAND__write128(const USHORT * src);		// bobris
extern void NAND__write128swap(const USHORT * src);

#pragma CODE_SECTION(ReadAndEncode256bytes, ".nand_code")
// Read 256 bytes as 128 words (first byte high) and compute their ECC from
// XOR sums over the buffer (NAND__readData.asm), then swap if asked.
static void ReadAndEncode256bytes(USHORT *data, BOOL swap, USHORT *ecc)
{
	NAND_XOR	x;
	USHORT		k;

	NAND__read128(data);
	x.data = data;
	NAND__xorSums(&x);
	NAND_eccEncode256(x.wall, x.wk, FALSE, ecc);	// odd bytes = low halves

	if( swap != FALSE )
	{
		for(k = 0; k < 128; k++) data[k] = (data[k] << 8) | ((data[k] >> 8) & 0xFF);
	}
}// void ReadAndEncode256bytes


#pragma CODE_SECTION(WriteAndEncode256bytes, ".nand_code")
// bobris: send 256 bytes with an assembly loop (NAND__readData.asm), then
// take the ECC from XOR sums over the buffer. With swap the first byte sent
// is the low half of each word, so the odd bytes are the high halves.
void WriteAndEncode256bytes(USHORT *data, BOOL swap, USHORT *ecc)
{
	NAND_XOR	x;

	if( swap == FALSE ) NAND__write128(data);
	else                NAND__write128swap(data);
	x.data = data;
	NAND__xorSums(&x);
	NAND_eccEncode256(x.wall, x.wk, swap != FALSE, ecc);

} // void WriteAndEncode256bytes
