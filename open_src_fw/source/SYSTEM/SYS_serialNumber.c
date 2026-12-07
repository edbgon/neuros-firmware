/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides the serial number support functions.
///
/// <B>REVISION</B>
/// @li 12/16/2003 M.GAO	<br>
///     Initial creation.
/// @li 02/09/2004 M.GAO	<br>
///		Define ascii/hex functions as generic ones.
/// @li 02/23/2004 M.GAO	<br>
///		Update SN string after unit gets re-initialized.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../generic/generic.h"
#include "../generic/eeprom.h"
#include "../menu/tmplt.h"
#include "../fat/fat.h"
#include "sys_hardware.h"
#include "sys_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
enum
{
	CHECKSUM_NORMAL,
	CHECKSUM_COMPL
};

// total number of bytes in serial number
#define SNLEN	SERIAL_NUMBER_END - SERIAL_NUMBER_BEGIN+1

static int _SNChecksum(int Mode, unsigned short *pChecksum);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(SYS_serialNumber, ".sram0_resident")
///
/// This module reads or writes a file containing the device serial number
//  The format of the serial number is:
/// abxxxxxcd
/// 
/// @param cmd
///         Serial number file read/write command.
/// @param strSN
///			Current SN string.
/// @return 
/// 	  	-1 if file was not present at read.
int SYS_serialNumber( int cmd, unsigned short * strSN )
{
	File *pSerialNumberFile;
	unsigned short SerialNumber[((SNLEN+1)/2)+2];
	unsigned short SerialNumber2[((SNLEN+1)/2)+2];
	unsigned short SerialNumberFilename[8];
	int Checksum;
	int ret = -1;
	int i;
	int chk;
	long lTmp;

	FAT_cd(strDISKD);	
	
	GEN_readXstr((ULONG)text_snFname, (USHORT *)SerialNumberFilename, 10);

	// +4 for 16-bit checksum
	// Serial number is stored and processed as two bytes per word.
	// For serial numbers to be written to eeprom, the checksum must be in 2's compliment
	
	switch (cmd)
	{
 		case SN_FILEWRITE:			
 			// Read EEPROM and create SN.txt if not already created.
			GEN_eepromRead(SERIAL_NUMBER_BEGIN, SNLEN+2, (int *)&SerialNumber[0]);
			Checksum = _SNChecksum(CHECKSUM_NORMAL, &SerialNumber[0]);
			
			if (Checksum != SerialNumber[sizeof(SerialNumber)-2])
			{
				unsigned short DefaultSN[SNLEN];
				
				/*GEN_readXdata((ULONG)text_defaultSN, (USHORT *)DefaultSN, SNLEN);
				for (i = 0; i < (sizeof(DefaultSN)-2); i += 2)
				{
					SerialNumber[i/2] = (DefaultSN[i]<<8)|DefaultSN[i+1];
				}
				*/
				// DefaultSN comes as packed.----12/19/03. MG
				GEN_readXdata((ULONG)text_defaultSN, (USHORT*)&SerialNumber[0], (SNLEN+1)/2);
				
				SerialNumber[sizeof(SerialNumber)-2] = _SNChecksum(CHECKSUM_NORMAL, &SerialNumber[0]);
				GEN_eepromWrite(SERIAL_NUMBER_BEGIN, SNLEN+2, (int *)&SerialNumber[0]);
			}
			
			if ((pSerialNumberFile = FAT_fopen((char *)&SerialNumberFilename[0], rb )) != NULL)
			{
				if ((FAT_fread(pSerialNumberFile, &SerialNumber2[0], ((SNLEN+1)/2)+2 ) < ((SNLEN+1)/2)+1))
				{
					// File corrupted, set flag to regenerate. M.Gao 10/16/2002.
					chk = 0;
				}
				FAT_fclose(pSerialNumberFile );

				chk = 1;
				for (i = 0; i < (SNLEN+1)/2; i++)
				{
					if (SerialNumber[i] != SerialNumber2[i])
					{
						chk = 0;
						break;
					}			
				}
				ret = 0;
			}
			else chk = 0;
			
			// Change checksums to ASCII.
			lTmp = GEN_hex2ascii(SerialNumber[sizeof(SerialNumber)-2]);
			SerialNumber[sizeof(SerialNumber)-2] = (lTmp>>16)&0x0ffff;
			SerialNumber[sizeof(SerialNumber)-1] = lTmp&0x0ffff;

			if (!chk)
			{
				if ((pSerialNumberFile = FAT_fopen((char *)&SerialNumberFilename[0], wb )) == NULL)
				{
					break;
				}
				
				i = FAT_fwrite(pSerialNumberFile, &SerialNumber[0], (SNLEN+1)/2+2);
				if (i < (SNLEN+1)/2+2) SYS_die(SYS_SERIALNUMBER); 
				ret = 0;
				FAT_fclose(pSerialNumberFile );
			}
			
			// Copy serial number into buffer.
			if(strSN)
			{
				i = 2 + (SNLEN+1)/2;
				memcpy(strSN, &SerialNumber[0], i);
				strSN[i] = 0;
			}
			
			// Update the default serial number string for "properties" menu reference.
			GEN_writeXdata((ULONG)text_defaultSN, (USHORT*)&SerialNumber[0], (SNLEN+1)/2);
			
			break;
		
		case SN_FILEREAD:
			// Read back SN and updates EEPROM if valid SN detected.
			if ((pSerialNumberFile = FAT_fopen((char *)&SerialNumberFilename[0], rb )) == NULL)
			{
				break;
			}
			if ((FAT_fread(pSerialNumberFile, &SerialNumber[0], ((SNLEN+1)/2)+2 ) < ((SNLEN+1)/2)+2))
			{
				break;
			}
			FAT_fclose(pSerialNumberFile );
			
			// Copy serial number into buffer.
			if(strSN)
			{
				i = 2 + (SNLEN+1)/2;
				memcpy(strSN, &SerialNumber[0], i);
				strSN[i] = 0;
			}
			
			lTmp = (long)SerialNumber[sizeof(SerialNumber)-2]<<16;
			lTmp |= SerialNumber[sizeof(SerialNumber)-1];
			SerialNumber[sizeof(SerialNumber)-2] = GEN_ascii2hex(lTmp);

			if ((Checksum = _SNChecksum(CHECKSUM_COMPL, &SerialNumber[0])) == SerialNumber[sizeof(SerialNumber)-2])
			{
				// checksum in file is the compliment, therefore, it's OK to write
				// the SN to EEPROM.  But first, we need to negate the checksum and
				// replace the one read from the file with the inverse.
				Checksum = -1*Checksum;
				SerialNumber[sizeof(SerialNumber)-2] = Checksum;
				GEN_eepromWrite(SERIAL_NUMBER_BEGIN, SNLEN+2, (int *)&SerialNumber[0]);
				
				if ((pSerialNumberFile = FAT_fopen((char *)&SerialNumberFilename[0], wb )) == NULL)
				{
					break;
				}
				
				lTmp = GEN_hex2ascii(SerialNumber[sizeof(SerialNumber)-2]);
				SerialNumber[sizeof(SerialNumber)-2] = (lTmp>>16)&0x0ffff;
				SerialNumber[sizeof(SerialNumber)-1] = lTmp&0x0ffff;
				
				i = FAT_fwrite(pSerialNumberFile, &SerialNumber[0], (SNLEN+1)/2+2);
				if (i < (SNLEN+1)/2+2) SYS_die(SYS_SERIALNUMBER2);	
				ret = 0;
				FAT_fclose(pSerialNumberFile );
				
				// Update the default serial number string for "properties" menu reference.
				GEN_writeXdata((ULONG)text_defaultSN, (USHORT*)&SerialNumber[0], (SNLEN+1)/2);
			}
			break;
	}
	
	return(ret);
}


#pragma CODE_SECTION(_SNChecksum, ".sram0_resident")
static int _SNChecksum(int Mode, unsigned short *pChecksum)
{
	int i;
	unsigned long Checksum;
	
	Checksum = 0;
	for (i = 0; i < (SNLEN+1)/2; i++)
	{
		Checksum += *pChecksum++;
	}
	if (Mode ==	CHECKSUM_NORMAL)
	{
		return((int)(Checksum&0xffff));
	}
	else if (Mode == CHECKSUM_COMPL)
	{
		return(-(int)(Checksum&0xffff));
	
	}
	else return(0);
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
