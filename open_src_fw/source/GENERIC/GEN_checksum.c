/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides a generic checksum function.
///
/// <B>REVISION</B>
/// @li 12/23/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "generic.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(GEN_checksum, ".sram0_resident")
///
/// Function generates a checksum for supplied data.
///
/// @param pData
///			Input data
/// @param len
///			Data length in words.
/// @return
///			16-bit checksum.
///
USHORT GEN_checksum(USHORT * pData, USHORT len)
{
	USHORT	checkSum = *pData++;
	USHORT	tmp;
		
	/* Following to implement an unsigned short integer rotate right. */
	while(--len)
	{
		tmp = (checkSum & 0x0001)? 0x8000 : 0;		
		checkSum >>= 1;		
		checkSum += tmp + (*pData++);		
	}
	return checkSum;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
