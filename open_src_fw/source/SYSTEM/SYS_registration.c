/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides various Neuros registration support.
///
/// <B>REVISION</B>
/// @li 02/09/2004 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"
#include "../fat/fat.h"
#include "../generic/eeprom.h"
#include "../generic/generic.h"
#include "../menu/tmplt.h"
#include "sys_main.h"
#include "sys_hardware.h"


/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
#define _KEYLEN 8
static unsigned char _hex2ch(unsigned short);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(SYS_regist, ".sram0_resident")
///
/// Function checks to regist Neuros for various feature support.
///
/// @return
///			TRUE if successfully registered.
///
BOOL SYS_regist(void)
{	
#if 1
	int				ii;
	BOOL			ret = FALSE;
	char			fname[16];
	char			ownerName[12];
	unsigned short	key[_KEYLEN];
	File *		   	fp;
	
	// Is registration file present?
	GEN_readXstr((ULONG)text_regfname, (USHORT *)fname, 16);
	
	if(SYS_isHDDpresent())  FAT_cd(strDISKC);
	else					FAT_cd(strDISKD);
	
	fp = FAT_fopen(fname, rb);
	if( NULL == fp ) return FALSE;
	
	// Read key.
	if(_KEYLEN == FAT_fread(fp, key, _KEYLEN))
	{
		unsigned short buf[6];
		
		// Retrieve to byte array and pack to 16 bit integer.
		for(ii = 0; ii < _KEYLEN; ii += 2)
		{
			key[ii/2] = _hex2ch(key[ii])<<8;
			key[ii/2]|= _hex2ch(key[ii+1]);
		}
		
		buf[0] = key[0];
		
		// Read back Neuros serial number and validate registration key.
		GEN_eepromRead(SERIAL_NUMBER_BEGIN, 10, (int *)&buf[1]);	
		if(GEN_checksum(buf, 6) == key[1])
		{
			key[2] ^= key[0];
			key[3] ^= key[0];
			
			ret = TRUE;
			FAT_fread(fp, (unsigned short *)&ownerName[0], 6);			
		}
	}
	
	FAT_fclose(fp);
	
	if(TRUE == ret)
	{
		unsigned short tmp, checkSum;
		unsigned short reg[4];
		
		// Check registration data.
		memcpy(reg, &key[2], 2);

		// Unpack to bytes.
		for( ii = 1; ii >= 0; ii--)
		{
			tmp = reg[ii];
			reg[ii*2] = (tmp>>8)&0x0ff;
			reg[ii*2+1] = tmp&0x0ff;
		}
		
		// Calculate checksum to validate registration.
		checkSum = reg[0];
		for( ii = 1; ii < 3; ii++ )
		{
			tmp = (checkSum & 0x01)? 0x80 : 0;		
			checkSum >>= 1;		
			checkSum += tmp + reg[ii];
			checkSum &= 0x0ff;
		}	
		
		if(reg[3] == checkSum)
		{
			GEN_eepromWrite(NEUROS_REGISTRATION, 4, (int*)&key[2]);
			
			// Check to write owner name.
			// Unpack.
			GEN_strUnpack((UINT16*)ownerName, 6);
			if((ownerName[0]== '[')&&(ownerName[1] != ']') )
			{
				unsigned short owner[5];
				unsigned char * pC;
				
				pC = (unsigned char *)ownerName + 1;
				ii = 0;
				while( ii < 5 )
				{
					if(*pC == ']') break;
					owner[ii] = (*pC++)<<8;
					if(*pC == ']') {ii++; break;}
					owner[ii++]|= *pC++;
				}
				if(ii < 5) owner[ii] = 0;
				GEN_eepromWrite(OWNER_NAME, ii*2, (int*)&owner[0]);
			}
			
			// Done with registration, delete registration file.
			FAT_delete(fname);
		}
		else ret = FALSE;		
	}
	
	return ret;
#endif	
}


#pragma CODE_SECTION(SYS_checkRegistration, ".sram0_resident")
///
/// Function checks to pull registration information out of EEPROM.
///
void SYS_checkRegistration(void)
{
	int 			ii;
	unsigned short 	tmp, checkSum;	
	char 			sn[5];
	unsigned short  reg[4];
	
	// Read back Neuros serial number.
	GEN_eepromRead(SERIAL_NUMBER_BEGIN, 10, (int *)&sn[0]);
	
	// Check first byte of SN for enhanced MyFi support.
	if( (0x0ff&(sn[0]>>8)) >= 'C') SYS_enhancedMyfi();

#if 1	
	// Read 4 bytes Neuros registration information.
	GEN_eepromRead(NEUROS_REGISTRATION, 4, (int*)&reg[0]);
	
	// Unpack to bytes.
	for( ii = 1; ii >= 0; ii--)
	{
		reg[2*ii + 1] = reg[ii] & 0x0ff;
		reg[2*ii]     = (reg[ii]>>8)&0x0ff;
	}
	
	// Calculate checksum to validate registration.
	checkSum = reg[0];
	for( ii = 1; ii < 3; ii++ )
	{
		tmp = (checkSum & 0x0001)? 0x80 : 0;		
		checkSum >>= 1;		
		checkSum += tmp + reg[ii];
		checkSum &= 0x0ff;
	}
	
	if(reg[3] != checkSum) return;
	
	// Interpret registration information.
	if( reg[0] & 0x80 )	SYS_neurosPro();
#endif
	
}

#pragma CODE_SECTION(_hex2ch, ".sram0_resident")
// Function converts 16bit hex to a byte.
static unsigned char _hex2ch(unsigned short hex)
{
	unsigned char ch;
	unsigned char tmp;
	
	// ASCII to hex.
	tmp = hex >> 8;
	if( tmp <= '9') tmp -= '0';
	else            tmp -= 'A'-10;
	ch = tmp*36;
	
	tmp = hex & 0x0ff;
	if( tmp <= '9') tmp -= '0';
	else            tmp -= 'A'-10;	
	ch += tmp;
	
	return ch;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
