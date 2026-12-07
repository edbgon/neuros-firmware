/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages file handles.
///
/// <B>REVISION</B>
/// @li 11/12/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "fat.h"
#include "fat_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/
static USHORT runtimeID;
static USHORT fhdlRegist[FAT_MAX_FOPEN];

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
//#pragma CODE_SECTION(FAT_hdlInit, ".fat_code")
#pragma CODE_SECTION(FAT_hdlInit, ".sram0_resident")
///
/// Function initializes file system handle objects.
///
void FAT_hdlInit(void)
{
	runtimeID = 0;
	GEN_zeroOut((UINT16*)&fhdlRegist[0], FAT_MAX_FOPEN);
}

#pragma CODE_SECTION(FAT__getHdlID, ".fat_code")
// Function returns current runtime file handle ID.
USHORT FAT__getHdlID(void)
{
	USHORT 		ii;
	USHORT * 	pReg = &fhdlRegist[0];
	for( ii = 0; ii < FAT_MAX_FOPEN; ii++ )
	{
		if(*pReg == 0) break;
		pReg++;
	}
	
	if( ii == FAT_MAX_FOPEN ) return 0;
	
	runtimeID++;
		
	if(runtimeID == 0xfff)    runtimeID = 1;
	*pReg = runtimeID;
	
	return (runtimeID<<4)|ii;
}


#pragma CODE_SECTION(FAT__isHdlValid, ".fat_code")
// Function checks to see if file handle is valid.
BOOL FAT__isHdlValid(File * file)
{
	if(file)
	{
		USHORT ii, idx;
		ii  = file->hdlID;
		idx = ii&0x0f;
		
		if(idx < FAT_MAX_FOPEN)
		{
			idx = fhdlRegist[idx];
			if((idx != 0)&&(idx == ii>>4)) return TRUE;
		}
	}
	
	return FALSE;
}

#pragma CODE_SECTION(FAT__releaseHdlID, ".fat_code")
// Function releases runtime file handle ID.
void FAT__releaseHdlID(File * file)
{
	USHORT idx = file->hdlID&0x0f;
	USHORT reg = file->hdlID>>4;
	if(idx < FAT_MAX_FOPEN)
	{
		if(fhdlRegist[idx] == reg)
			fhdlRegist[idx] = 0;
	}
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
