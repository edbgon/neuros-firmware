/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// EEPROM module C header file.
///
/// <B>REVISION</B>
/// @li 08/16/2002 T.Johnson <br>
///		Initial Creation.
///		This file primarily holds the memory locations of various
///		objects stored in EEPROM so that they can be accounted for
/// @li 12/16/2003 M.GAO	<br>
///     Merged into 2.0 project base.
/// @li 02/09/2004 M.GAO	<br>
///		Added Neuros registration controls definition.
///

#ifndef EEPROM__H
#define EEPROM__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"


/*-- SHARED DEFINITIONS -----------------------------------------------------*/
// EEPROM write codes for Atmel, AT25010
#define		EEPROM_WREN				0x06		// d3 is reserved for the 9th bit of the address, write enable set
#define		EEPROM_WRDI				0x04		// d3 is reserved for the 9th bit of the address, disable write enable
#define		EEPROM_RDSR				0x05		// d3 is reserved for the 9th bit of the address, read status register
#define		EEPROM_WRSR				0x01		// d3 is reserved for the 9th bit of the address, write status register
#define		EEPROM_READ				0x03		// d3 is reserved for the 9th bit of the address, read data
#define		EEPROM_WRITE			0x02		// d3 is reserved for the 9th bit of the address, write data

enum
{
	SN_FILEWRITE,
	SN_FILEREAD
};

#define		EEPROM_SIZE			128
#if 0
#define		EEPROM_FORMAT_BEGIN		13
#else
#define		EEPROM_FORMAT_BEGIN		19		// don't want a format to wipe out serial number or battery data
#endif
#define		EEPROM_FORMAT_END		128

// valid only if EEPROM has been initialized properly.
 #if 0
#define		MagicWord_MSB			0		// 0xde
#define		MagicWord_LSB			1		// 0xad
#define		SERIAL_NUMBER_0			2
#define		SERIAL_NUMBER_1			3
#define		SERIAL_NUMBER_2			4
#define		SERIAL_NUMBER_3			5
#define		SERIAL_NUMBER_4			6
#define		SERIAL_NUMBER_5			7
#define		SERIAL_NUMBER_6			8
#define		SERIAL_NUMBER_7			9
#define		SERIAL_NUMBER_8			10
#define		MFG_DATE_YEAR			11		// year offset from 2000
#define		MFG_DATE_MONTH			12		// month in BCD
#define		MFG_DATE_DAY			13		// day in BCD
#define		MFG_LOCATION			14		// location code, 0x00 GKI China
 #else
#define		MagicWord_MSB			0		// 0xde
#define		MagicWord_LSB			1		// 0xad
// all serial number data is stored in ascii.
#define		SERIAL_NUMBER_BEGIN		2
#define		SERIAL_NUMBER_0			2		// product code
#define		SERIAL_NUMBER_1			3		// manufacturer
#define		SERIAL_NUMBER_2			4		// serialization 0
#define		SERIAL_NUMBER_3			5		// serialization 1
#define		SERIAL_NUMBER_4			6		// serialization 2
#define		SERIAL_NUMBER_5			7		// serialization 3
#define		SERIAL_NUMBER_6			8		// serialization 4
#define		SERIAL_NUMBER_7			9		// serialization 5
#define		SERIAL_NUMBER_8			10		// month
#define		SERIAL_NUMBER_9			11		// year
#define		SERIAL_NUMBER_END		11		// end of serial number
#define		SERIAL_CHECKSUM1		12		// 8-bit checksum of serial number
#define		SERIAL_CHECKSUM2		13
#define		RESERVED_1				14
 #endif
// Battery Monitor calibration data
// do not change this order without changing calibration code!
#define		BAT_2_DISCHARGE_MSB		15		// 2.0V discharge time, MSByte
#define		BAT_2_DISCHARGE_LSB		16		// 2.0V discharge time, LSByte
#define		BAT_3_DISCHARGE_MSB		17		// 3.0V discharge time, MSByte
#define		BAT_3_DISCHARGE_LSB		18		// 3.0V discharge time, LSByte

// General Purpose Flags
#define		NAND_CODE_RSV_SECTOR	20		// NAND reserved code section start
											// sector address, takes 4 bytes as 
											// the following, MSB first.
											// 20: sector(bit31-24)
											// 21: sector(bit23-16)												
											// 22: sector(bit15-8)
											// 23: sector(bit7-0)

#define 	USER_PARAMETERS			27		// User data starts from byte 27
											// and takes at most 64 bytes.
											// bobris: st_SYSPARAM is 82 bytes
											// (bytes 28-109); 92-113 were unused.

///
/// Neuros registration information.   
#define 	NEUROS_REGISTRATION		114 	// 114-117, 4 bytes.
#define 	OWNER_NAME				118		// 118 - 127, 10 characters.

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* EEPROM__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

