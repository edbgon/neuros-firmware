/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides various EEPROM functions.
///
/// <B>REVISION</B>
/// @li 12/17/2003 M.GAO	<br>
///     Initial creation.
/// @li 12/24/2003 M.GAO	<br>
///		Changed the write logic to prevent deadlock, check status
///		before next write.

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "generic.h"
#include "eeprom.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
#define EEPROM_ENABLE()  asm (" rsbx XF")
#define EEPROM_DISABLE() asm (" ssbx XF")

#define 		TIME_OUT (0x7fff)
	
///
/// EEPROM command enumerations.
typedef enum
{
	EE_WRITE,
	EE_READ,
	EE_UNPROTECT,
	EE_PROTECT,
	EE_READSTATUS
} EEPROM_CMD;

static void EEPROM__spi(EEPROM_CMD, unsigned long *);
/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(GEN_eepromFormat, ".sram0_resident")
///
/// Function checks to format the EEPROM. 
/// 
/// @param Force
///			If parameter is non-zero, EEPROM is formatted unconditionally.  
///			If EEPROM is not formatted (determined by looking at magic word), 
///		then it is formatted, all but the serial number.  
///
/// @return
///			0 if successful, otherwise -1.
int GEN_eepromFormat(int Force)
{
	int 			Data;
	int 			i;
	unsigned long 	timeout = TIME_OUT;
	unsigned long 	lData;

	GEN_eepromRead(0, 2, &Data);	
	if( ( Data != 0xdead ) || (Force != 0) )
	{
		lData = (ULONG)EEPROM_WREN<<16;
		EEPROM__spi(EE_UNPROTECT, &lData);
		do
		{
			timeout--;
			
			lData = (ULONG)EEPROM_RDSR<<16;
			EEPROM__spi(EE_READSTATUS, &lData);
			while (!(lData &0x80000000L));		// wait until valid data
			
			// wait here until write enabled.
			// keep doing this until we time out or ready bit is set.
		} while ( (!(lData&0x2))&&(timeout) );	
	
		if(0 == timeout) return -1;
		
		Data = 0;
		for (i = EEPROM_FORMAT_BEGIN; i < EEPROM_FORMAT_END; i++)
		{
			GEN_eepromWrite(i, 1, &Data);
		}

		Data = 0xdead;
		GEN_eepromWrite(0, 2, &Data);
	}
	return(0);
}


#pragma CODE_SECTION(GEN_eepromRead, ".sram0_resident")
///
/// Function reads the specified number of bytes from EEPROM.
/// bytes are big-endian aligned in a word buffer.
///
/// @param Address
/// 		Byte address.
/// @param Length
///			Lenght in bytes.
/// @param ptr
///			Byte data pointer.
/// @return
///			0 if successfully read, otherwise -1.
/*
		word			1           2
		bit		15   8 7   0 15  8 7   0
				+-----+-----+-----+-----+----+
				|byte0|byte1|byte2|byte3|....|
				+-----------+-----+-----+----+		
*/
int GEN_eepromRead(int Address, int Length, int *ptr)
{
	unsigned long lData;
	int  		  hiByte = 0;
	
	while (Length--)
	{
		lData = ((unsigned long)EEPROM_READ<<16);
		lData |= (((unsigned long)Address & 0xff)<<8);
		lData |= (((unsigned long)Address & 0x100)<<3);
		
		EEPROM__spi(EE_READ, &lData);
		while(!(lData&0x80000000L));

		hiByte ^= 1;
		
		if(hiByte) *ptr = (unsigned int)(lData << 8) & 0xFF00;
		else *ptr++ |= (unsigned int)(lData & 0x00FF);
		
		Address++;
	}

	return(0);
}


#pragma CODE_SECTION(GEN_eepromWrite, ".sram0_resident")
///
/// Function reads the specified number of bytes from EEPROM.
/// bytes are big-endian aligned in a word buffer.
///
/// @param Address
/// 		Byte address.
/// @param Length
///			Lenght in bytes.
/// @param ptr
///			Byte data pointer.
/// @return
///			0 if successfully written, otherwise -1.
int GEN_eepromWrite(int Address, int Length, int *ptr)
{
	int             byte;
	int           	hiByte = 0;
	unsigned long 	lData;
	unsigned long 	timeout = TIME_OUT;

	// read the status register and see if it's ok to write
	// for reads from EEPROM, the MSBit of the word indicates valid data.
	// only the D0-D7 is valid, however when D15 goes high
	while (Length--)
	{
		lData = (ULONG)EEPROM_WREN<<16;
		EEPROM__spi(EE_UNPROTECT, &lData);
		// Wait till busy is cleared.
		do
		{
			timeout--;
				
			lData = (ULONG)EEPROM_RDSR<<16;
			EEPROM__spi(EE_READSTATUS, &lData);
			while (!(lData &0x80000000L));		// wait until valid data
			// wait here until write enabled.
			// keep doing this until we time out or ready bit is set.
		} while ( ((lData&0x01)||(!(lData&0x2)))&&(timeout) );	

		if(0 == timeout) return -1;
		timeout = TIME_OUT;
		
		hiByte ^= 1;
		
		byte = (hiByte == 1)? (*ptr) >> 8 : *ptr++ ;

		lData = ((unsigned long)EEPROM_WRITE<<16);
		lData |= ((unsigned long)Address&0xff)<<8;
		lData |= ((unsigned long)Address &0x100)<<3;
		
		lData |= (byte&0x0FF);

		EEPROM__spi(EE_WRITE, &lData);
		Address++;
		
		do
		{
			timeout--;
			
			lData = (ULONG)EEPROM_RDSR<<16;
			EEPROM__spi(EE_READSTATUS, &lData);
			while (!(lData &0x80000000L));		// wait until valid data
			
			// wait here until write enabled.
			// keep doing this until we time out or ready bit is set.
		//} while ( ((lData&0x01)||(!(lData&0x2)))&&(timeout) );	
		} while ( (lData&0x01)&&(timeout) );	
		
		if(0 == timeout) return -1;
		timeout = TIME_OUT;
	}

	timeout = TIME_OUT;
	lData = (unsigned long)EEPROM_WRDI<<16;
	EEPROM__spi(EE_PROTECT, &lData);
	do
	{
		timeout--;
		lData = (unsigned long)EEPROM_RDSR<<16;
		EEPROM__spi(EE_READSTATUS, &lData);
		while (!(lData &0x80000000));		// wait until valid data
		// keep doing this until we time out or ready bit is set.
	} while( ((lData&0x1) && (lData&0x2))&&(timeout) );
	if(0 == timeout) return -1;

	return(0);
}


// regardless of whether reading or writing to EEPROM, the data should include
// at least 16-bits of address and command.
// D32-D24 is empty
// D23-D16 is the command and A9 of the address
// D15-D8 is the address
// D7-D0 is the data to be written on a write or nothing on a read.				
#pragma CODE_SECTION(EEPROM__spi, ".sram0_resident")
// Function reads/writes EEPROM through SPI interface.
static void EEPROM__spi(EEPROM_CMD cmd, unsigned long * data)
{
	unsigned short i;
	unsigned short TotalBits;
	unsigned short iTmp;
	unsigned long  lData = *data;
	
	SPI_lock(SYS_FOREVER);
	
	// clear the clock.  All data is latched in on the rising edge.
	iTmp = SPI_CLK;		
	// clear tuner data line to set to input.
	//iTmp = TUNER_DAT;	
	
	EEPROM_ENABLE();
	
	switch(cmd)
	{
		case EE_WRITE:
			TotalBits = 24;		break;
		case EE_READ:
			TotalBits = 16;		break;
		default:
			TotalBits = 8;		break;
	}

	SYS_delayMicrosecond(2);
	for (i = 0; i < TotalBits; i++)
	{
		if (lData & 0x800000) SPI_DATA = 0x0;
		else iTmp = SPI_DATA;
		SYS_delayMicrosecond(1);
		lData = lData << 1;
		SPI_CLK = 0x0;
		SYS_delayMicrosecond(1);
		iTmp = SPI_CLK;
	}

	iTmp = SPI_DATA;

	SYS_delayMicrosecond(5);
				
	// read data and to location pointed at by pointer
	if( (EE_READ == cmd)||(EE_READSTATUS == cmd) )
	{
		iTmp = (SPI_DIN)&1;
		lData = iTmp;
		for (i = 0; i < 7; i++)
		{
			SPI_CLK = 0x0;				
			SYS_delayMicrosecond(1);
			iTmp = SPI_CLK;
			SYS_delayMicrosecond(1);
			iTmp = (SPI_DIN)&1;
			lData <<= 1;
			if (iTmp)	lData |= 1;
		}
		lData |= 0x80000000;
	}

	EEPROM_DISABLE();

	// clear SPI clock 
	iTmp = SPI_CLK;					
	// clear the DATA line, set to input.
	iTmp = SPI_DATA;
	
	*data = lData;	
	SPI_unlock();	
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
