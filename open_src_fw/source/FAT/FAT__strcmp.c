/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides special FAT string compare function.
///
/// <B>REVISION</B>
/// @li 10/13/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "fat.h"
#include "fat_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(FAT__strcmp, ".fat_code")
///
/// Function carries out special FAT string comparation, it checks the '/' 
/// or NULL as the string terminator and compares at upper case.
///
/// @param str1
///			string 1.
/// @param str2
///			string 2.
/// @return
///			0 If str1 is equal to str2, nonzero otherwise.
///
int FAT__strcmp( const char * str1, const char * str2 )
{
	FAT_assert((unsigned short)str1&&(unsigned short)str2, FAT__STRCMP);
	
	do
	{
		if( toupper(*str1) != toupper(*str2) ) return 1;
		str1++;
		str2++;
	} while( (*str1 != 0)&&(*str1 != '/') );
	
	if( (*str2 != 0)&&(*str2 != '/') ) return 1;

	return 0;
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
