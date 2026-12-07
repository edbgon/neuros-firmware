/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides various string functions.
///
/// <B>REVISION</B>
/// @li 10/27/2003 M.GAO	<br>
///     Initial creation.
/// @li 02/09/2004 M.GAO	<br>
///		Added hex/ascii convertion APIs.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "generic.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(GEN_strUnpack, ".sram0_resident")
///
/// Function checks to unpack given string. It is the caller's responsibility 
/// to make sure the buffer is big enough to hold the unpacked string.
/// 
/// @param pData
///			Input string.
/// @param iDataLen
///			Packed string length.
/// @return
///			Unpacked string length.
///
UINT GEN_strUnpack(UINT16 * pData, UINT16 iDataLen)
{	
	UINT16 * 	pCh;
	UINT16		ii;
	
	if( *pData & 0xFF00 )
	{	
		ii = iDataLen;
		pCh = pData + ii*2 - 1;
		pData  = pData + ii - 1;
		
		while(ii--)
		{
			*pCh-- = *pData&0x0ff;
			*pCh-- = (*pData--)>>8;
		}
			
		iDataLen *= 2;
	}
	
	return iDataLen;
}

#pragma CODE_SECTION(GEN_strPack, ".sram0_resident")
///
/// Function packs input string and returns number of output words. Packed
/// string is always NULL terminated on a word boundary. 
/// 
/// @param out
///			Output string.
/// @param in
///			Input string.
/// @param len
///			Input string length in words.
/// @return
///			String length in words.
///
UINT GEN_strPack( char * out, const char * in, UINT len)
{
	unsigned int ii, jj;
	
	jj = len / 2;
	for( ii = 0; ii < jj; ii++)
	{	
		out[ii] = (in[ii*2]<<8)|in[(ii*2) + 1];
	} 
	
	if(len & 0x01)
	{	
		out[ii] = (in[ii*2]<<8);		
		out[ii+1] = 0;
		jj++;
	}
	else out[ii] = 0;	
	
	return jj + 1;
}


#pragma CODE_SECTION(GEN_hex2ascii, ".sram0_resident")
///
/// Function turns a 16 bit hex number into ASCII format.
///
/// @param hex
///			Input hex number.
/// @return
///			32 bit number in ASCII format.
///
long GEN_hex2ascii(int hex)
{
	int  i;
	int  ch;
	long ascii = 0;
	
	for (i = 0; i < 4; i++)
	{
		ch = 0x0f&(hex>>12);
		if (ch > 9) ch += ('A'-10);
		else ch += '0';
		
		ascii <<= 8;
		ascii |= ch;
		
		hex <<= 4;
	}
	
	return ascii;
}

#pragma CODE_SECTION(GEN_ascii2hex, ".sram0_resident")
///
/// Function turns a 32 bit ASCII number into hex format.
///
/// @param ascii
///			Input ASCII number.
/// @return
///			16 bit number in hex format.
///
int GEN_ascii2hex(long ascii)
{
	int i;
	int ch;
	int hex = 0;
	
	for (i = 0; i < 4; i++)
	{
		ch = 0x0ff&(ascii>>24);
		if (ch >= 'A') ch -= ('A'-10);
		else ch -= '0';
		
		hex <<= 4;
		hex |= ch;
		
		ascii <<= 8;
	}
	
	return hex;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
