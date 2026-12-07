/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module creates ASCII string of the given integer.
///
/// <B>REVISION</B>
/// @li 10/27/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "generic.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
#define kGenInt2AsciiBufLen 		20

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(GEN_int2ASCII, ".sram0_resident")
///
/// Function converts an unsigned long integer value into ASCII character array.
///
/// @param ii
///				long integer that is going to be converted.
/// @param pC
///				character array pointer.
/// @param bZeroLead
///				determine if created array is zero leaded. If TRUE, leading zeros to 
///				fit bits specified ASCIIbits.
/// @param ASCIIbits
///				if bZeroLead is TRUE, specifies total ouput bits, otherwise 
///				don't care.
/// @return
///				return ASCII array length in words, excluding the NULL terminator.
///
USHORT GEN_int2ASCII( ULONG ii, char * pC, BOOL bZeroLead, USHORT ASCIIbits)
{
	char 	buf[kGenInt2AsciiBufLen];
	int 	i;
	USHORT 	retLen;
	int  	bufLen = 0;
	char*	pC0 = pC;	// Save the original pointer.
	
	// Do-while ensures at least one iteration.  If ii is zero, we want string to be '0'
	do{
		// Isolate each digit, starting with the least significant.
		ULONG newii = ii / 10L;
		int   digit = (int)(ii - (newii * 10L));
		
		// Convert to ASCII.  Digits going in backward.
		buf[bufLen++] = (char)(digit + '0');	
		
		ii = newii;	
				
	} while (ii != 0);	
	
	if (bZeroLead){
		// How many leading zeros do we need to add?
		int nLeadingZeros = (int)ASCIIbits - bufLen;
		if (nLeadingZeros < 0){
			return 0;	// error.
		}
		
		for (i=0 ; i < nLeadingZeros ; i++){
			*pC++ = '0';
		}
	}
	
	for (i = bufLen-1 ; i >= 0 ; i--){
		*pC++ = buf[i];
	}
	*pC = '\0';	// Terminate the string.
	
	retLen = (USHORT)(pC - pC0);

	return retLen;		
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
