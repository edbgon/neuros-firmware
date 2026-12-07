/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides EAR support routines.
///
/// <B>REVISION</B>
/// @li 12/30/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../system/sys_main.h"
#include "../menu/tmplt.h"
#include "ear.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
/* Product ID and DIOS version are hard coded here. */
#define EAR_PRODUCT_ID			0x0000

static void _versionStr2ASCII( ULONG, ULONG *);

/*-- STATIC DATA ------------------------------------------------------------*/
static File * _earfile;

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(EAR_init, ".sram0_resident")
///
/// Function initializes EAR module and checks to create the EAR file.
///
/// @param drive
///			Drive letter string.
/// @return
///			TRUE if EAR file successfully created, otherwise FALSE.
///
BOOL EAR_init(const char * drive)
{
	File * 				file;
	st_EARHEADER		earHeader;
	char				strSYNCDIR[16];
	char				strWOID2PCEAR[16];
	
	GEN_readXstr((ULONG)text_syncDir, (USHORT*)strSYNCDIR, 16);
	GEN_readXstr((ULONG)text_neuros2pcEar, (USHORT*)strWOID2PCEAR, 16);
		
	FAT_cd(drive);
	if(FAT_cd(strSYNCDIR) == FALSE)
	{
		if(FAT_mkdir(strSYNCDIR) == FALSE) return FALSE;
		if(FAT_cd(strSYNCDIR) == FALSE) return FALSE;
	}
	
	file = FAT_fopen(strWOID2PCEAR, rb);
	if( file == NULL )
	{	
		/* File does not exist, create new file and generate header. */
		file = FAT_fopen(strWOID2PCEAR, wb);
		
		/* Form the EAR file header. */
		earHeader.manufactID = EAR_MANUFACTURE_ID;
		
		earHeader.productID = EAR_PRODUCT_ID;
		
		_versionStr2ASCII(	(ULONG)text_OSversion,
									&earHeader.DIOSversion);
									
		earHeader.syncCtl = (SYS_isHDDpresent())?1:0;
		
		earHeader.pendingDiskSpace = 0L;
		
		GEN_zeroOut((UINT *)earHeader.reserved, 7);
		
		earHeader.signature = EAR_SIGNATURE;
		
		FAT_fwrite(file, (USHORT *)&earHeader, sizeof(st_EARHEADER));
	}	
	
	/* Close EAR file. */
	return(FAT_fclose(file));
}


#pragma CODE_SECTION(EAR_put, ".sram0_resident")
///
/// Function adds an EAR entry to the EAR file.
///
/// @param drive
///			Drive letter string.
/// @param id
///				device to PC EAR id.
/// @param pData
///				EAR request support data pointer.
///	@param dataLen
///				EAR support data length in words.
/// @param diskSpace
///				EAR disk space usage in kilo bytes. (1024).
/// @return
///				TRUE if request successfully added, otherwise FALSE.
///
BOOL EAR_put(	const char *	drive,
				D2PEAR_ID		id,
				PEAR_DATA		pData,
				USHORT			dataLen,
				long			diskSpace ) 
{
	File * 				file;
	USHORT				tmp;
	char				strWOID2PCEAR[16];
	EAR_DATA			earData[MAX_DEVICE_EAR_LENGTH];
	EAR_DATA *			pE;
	EAR_DATA *			pD;
	long				lTmp;
	
	GEN_readXstr((ULONG)text_neuros2pcEar, (USHORT*)strWOID2PCEAR, 16);
	
	if(EAR_init(drive) == FALSE) return FALSE;
	
	// Check if EAR already exists.
	if(EAR_getFirst(drive, earData, FALSE) == TRUE)
	{
		do
		{
			pE = &earData[0];
			pD = pData;
			if(*pE++ == id)
			{
				USHORT ii;
				
				for(ii = 0; ii<dataLen; ii++)
				{
					if(*pE++ != *pD++) break;
				}
				if(ii == dataLen)
				{
					EAR_getClose();
					return TRUE;
				}
			}
		} while( EAR_getNext(earData) == TRUE );	
		
		EAR_getClose();
	}
			
	file = FAT_fopen(strWOID2PCEAR, ab);
	
	/* Put EAR sync ID. */
	tmp = EAR_SYNC_ID;
	FAT_fwrite(file, &tmp, 1);
	
	// Put EAR entry length = data length + actID cell
	//		+ length cell + checksum cell.
	tmp = dataLen + 3;
	
	FAT_fwrite(file, &tmp, 1);
	
	/* Put EAR action ID. */
	FAT_fwrite(file, (unsigned short *)&id, 1);
	
	/* Put entry data. */
	FAT_fwrite(file, pData, dataLen);
	
	/* Calculate checksum. */
	tmp = EAR_checkSum(pData, dataLen, id);
	
	/* Put checksum. */
	FAT_fwrite(file, &tmp, 1);
	
	sysParam.synclog.pending++;
	
	/* Close EAR file. */
	FAT_fclose(file);
	
	// Modify pending disk space field if needed.
	file = FAT_fopen(strWOID2PCEAR, r_b);
	FAT_fseek(file, 5, SEEK_HEAD);
	FAT_fread(file, (USHORT*)&lTmp, 2);
	FAT_fseek(file, 5, SEEK_HEAD);
	lTmp += diskSpace;
	FAT_fwrite(file, (USHORT*)&lTmp, 2);	
	FAT_fclose(file);
	
	return TRUE;
}

#pragma CODE_SECTION(EAR_getFirst, ".sram0_resident")
/// 
/// Function gets the first EAR from the EAR file if available. This function 
/// shall open the EAR file and do all signature check.
///
/// @param drive
///			Drive letter string.
/// @param earData
///			EAR data buffer.
/// @param bP2W
///			TRUE if accessing PC-TO-WOID EAR file, otherwise FALSE.
/// @return
///			TRUE if valid EAR entry is interpreted, otherwise FALSE.
///
BOOL EAR_getFirst(const char * drive, PEAR_DATA earData, BOOL bP2W ) 
{
	char				strSYNCDIR[16];
	char				strPC2WOIDEAR[16];
	st_EARHEADER		earHeader;
	
	GEN_readXstr((ULONG)text_syncDir, (USHORT*)strSYNCDIR, 16);
	if(TRUE == bP2W)
		GEN_readXstr((ULONG)text_pc2neurosEar, (USHORT*)strPC2WOIDEAR, 16);
	else 
		GEN_readXstr((ULONG)text_neuros2pcEar, (USHORT*)strPC2WOIDEAR, 16);
		
	FAT_cd(drive);
	
	// If woid sync directory does not exist, no EAR is pending.
	if(FAT_cd(strSYNCDIR) == FALSE ) return FALSE;
	
	// Check to see if EAR file exists.
	if( (_earfile = FAT_fopen(strPC2WOIDEAR, rb) ) == NULL ) return FALSE;
	
	// Read EAR header.
	if(FAT_fread(_earfile, (USHORT *)&earHeader, sizeof(st_EARHEADER))
	  	== sizeof(st_EARHEADER) )
	{	
		// Verify EAR header.
		if( (earHeader.manufactID == EAR_MANUFACTURE_ID ) &&
			 (earHeader.signature == EAR_SIGNATURE) )
		{
			 // Verifications all pass, try to fetch the first EAR.
			if( EAR_getNext(earData) == TRUE ) return TRUE;
		}
	}
	
	// Close EAR file and reports error.
	FAT_fclose(_earfile);	
	
	return FALSE;
}


#pragma CODE_SECTION(EAR_getNext, ".sram0_resident")
///
/// Function gets the next EAR from EAR file if there is any.
///
/// @param earData
///			EAR data buffer.
/// @return
///			TRUE if valid EAR entry found, otherwise FALSE.
///
BOOL EAR_getNext( PEAR_DATA earData ) 
{
	unsigned long	startOffset = _earfile->ptr;
	unsigned short	tmp;
	unsigned short length;
	
	while(1)
	{
		if(FAT_fread(_earfile, &tmp, 1) != 1) break;
		
		if( tmp != EAR_SYNC_ID ) continue;
		
		if(FAT_fread(_earfile, &length, 1) != 1) break;
		
		if(length == 0) break;
		
		// Read potential EAR ID, data and checksum.
		if(FAT_fread(_earfile, (unsigned short *)earData, length-1) 
			!= length-1) break;

		// Check data checksum. 
		if(earData[length-2] == EAR_checkSum(	earData + 1, 
												length - 3, 
												(D2PEAR_ID)earData[0]) )	return TRUE;
			
		// Checksum failed, start from next word.
		if( FAT_fseek(	_earfile, 
						startOffset + 1, 
						SEEK_HEAD) == FALSE) break;
	}
	
	return FALSE;
}

#pragma CODE_SECTION(EAR_getClose, ".sram0_resident")
///
/// Function closes the EAR file.
///
void EAR_getClose( void ) 
{
	FAT_fclose(_earfile);
}

#pragma CODE_SECTION(EAR_checkSum, ".sram0_resident")
///
/// Function generates EAR entry checksum.
///
/// @param pData
///				EAR support data pointer.
///	@param dataLen
///				EAR support data length in words.
/// @param id
///				Device to PC EAR id.
/// @return
///				16 bits EAR entry checksum.
///
USHORT EAR_checkSum( PEAR_DATA pData, USHORT dataLen, D2PEAR_ID id ) 
{	
	USHORT	checkSum = dataLen + 3;
	USHORT	tmp;
	
	tmp = (checkSum & 0x0001)? 0x8000 : 0;
		
	checkSum >>= 1;
		
	checkSum += tmp + id;
		
	/* Following to implement an unsigned short integer rotate right. */
	for(; dataLen != 0; dataLen--)
	{	
		tmp = (checkSum & 0x0001)? 0x8000 : 0;
		
		checkSum >>= 1;
		
		checkSum += tmp + (*pData++);
	}

	return checkSum;
}

#pragma CODE_SECTION(_versionStr2ASCII, ".sram0_resident")
///
/// Function converts version string into a 32 bit value in ASCII format.
///
static void _versionStr2ASCII( ULONG versionStr, ULONG * version)
{
	
	int		ii = 0;
	char 		buf[3];
	
	GEN_readXdata(versionStr, (unsigned short *)buf, 3);
	
	/*
	 * Search for '.', it is either xx.yy or x.yy
	 */
	do
	{
		if(((buf[ii]&0x00ff) == 0x2e) ||
			((buf[ii]&0xff00) == 0x2e00) ) break;
	
	} while(ii++ < 3 );
	
	if(ii == 0) 
	{
		/* x.yy case */
		*version = ((ULONG)(buf[0]&0xff00)<<8)|(buf[1])|
						0x30000000L;
	}
	
	else if(ii == 1)
	{
		/* xx.yy case. */
		*version = ((ULONG)buf[0]<<16)|((ULONG)(buf[1]&0x0ff)<<8)|
						((ULONG)(buf[2]&0xff00)>>8);
	}
	
	else /* ERROR! */ 
		*version = 0L;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
