/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module This module translates file size into string.
///
/// <B>REVISION</B>
/// @li 11/11/2003 M.GAO	<br>
///     Initial creation.
/// @li 02/11/2004 M.GAO	<br>
///		Use 1000 as the divider.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "generic.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(GEN_createSizeString, ".sram0_resident")
///
/// Function creates a size string that is ready to be displayed. Function takes
/// the following rule,
/// @li	if size < 100000, return xyzKB
/// @li	else xyzMB
///
/// @param size
///			size specified in kilo bytes.
/// @param str
///			output string.
/// @return
///			string length in words.
///
USHORT GEN_createSizeString( ULONG size, char * str )
{     
	int 		len = 0;
	int			tmp;
	BOOL		returnMB = FALSE;
	BOOL		bLeadZero = FALSE;
	
	if( size >= 100000L )
	{
		/* Return in MB. */
		size = size/1000;
		returnMB = TRUE;		
	}
		
	/* Determine if , is needed. */
	if( size >= 1000 )
	{
		tmp = size/1000;	

		len = GEN_int2ASCII(tmp, str, FALSE, 0);

		str += len;
		*str++ = ',';
		len++;	
		size %= (ULONG)1000;	

		bLeadZero = TRUE;
	}

	tmp = GEN_int2ASCII(size, str, bLeadZero, 3);
	str += tmp;

	if(returnMB == FALSE)
	{		
		*str++ = 'K';
		*str++ = 'B';
	}
	
	else
	{
		*str++ = 'M';
		*str++ = 'B';
	}

	*str = 0;
		
	return len + tmp + 3;	
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
