/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides encoder cache support.
///
/// <B>REVISION</B>
/// @li 12/12/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/27/2004 M.GAO	<br>
///		Added code to monitor the maximum file size.
/// @li 05/04/2004 M.GAO	<br>
///		Changed file boundary to be 16MB less than 4GB.
/// @li 06/02/2004 M.GAO	<br>
///		Scale down disk space before free space percentage calculation to 
///		prevent overflow.
///	
/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../system/sys_main.h"
#include "../message/message.h"
#include "../codec/codec.h"
#include "../coder/coder.h"
#include "encoder.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
//#define MAX_CACHED_SECNUM 0x1000
#define MAX_CACHED_SECNUM 0x800

/*-- STATIC DATA ------------------------------------------------------------*/
#pragma DATA_SECTION(rdCacheSec, ".encoder_global")
#pragma DATA_SECTION(wrCacheSec, ".encoder_global")
#pragma DATA_SECTION(cachedSecNum,".encoder_global")
static unsigned long rdCacheSec;
static unsigned long wrCacheSec;
static unsigned long cachedSecNum;

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(ENCODER_putData, ".encoder_code")
///
/// Function puts encoder output data into media. A NAND cache is
/// managed here if HDD is present.
///
/// @param pD
///			Encoder output data pointer.
/// @param reqLen
///			Requested data length in words, it has to be a multiple
///			of sector size.
/// @return
///			Written data length in words.
///
unsigned short ENCODER_putData( int * pD, unsigned short reqLen )
{
	unsigned short secNum;

	if(Coder.flag & F_CODER_USE_CACHE)
	{	
		secNum = reqLen>>8;
		while(secNum--)
		{
			if(cachedSecNum == SYS_cacheSecNum())
			{
				// Can't catch up.
				return 0;
			}
			NAND_writeSec(wrCacheSec, (USHORT*)pD, FALSE);
			pD += 256;
			wrCacheSec = SYS_nextCacheSec(wrCacheSec);
			cachedSecNum++;
		}
		
		if(cachedSecNum > MAX_CACHED_SECNUM)
		{
			if(0==SEM_count(SEM_cache)) SEM_post(SEM_cache);
		}	
	}
	else
	{
		FAT_fwrite(&Audio.file, (unsigned short *)pD, reqLen);		
	}
	
	if(Coder.flag & F_CODER_ENCODER_SETIDLE)
	{
		if(0==SEM_count(SEM_cache)) SEM_post(SEM_cache);
	}

	if(!(Encoder.flag&ENC_DISKFULL_POSTED))
	{
		Audio.fptr += reqLen;
		Audio.wordCount += reqLen;
		while(Audio.wordCount > 512)
		{
			Audio.wordCount -= 512;
			Audio.freeSpace -= 1;
			Audio.kbCount   += 1;
		}
		
		if(Audio.kbCount >= 1024)
		{
			USHORT percent;
			ULONG	totalsp = FAT_totalSpace(SYS_isHDDpresent()?DISK_C:DISK_D)/16;

			Audio.kbCount = 0;
	   		percent  = ((Audio.freeSpace/16)*100)/totalsp;
	   		percent |= ((((Audio.freeSpace+sysParam.memSync)/16)*100)/totalsp)<<8;
			mMSG_send(sysMsgQ, SYS_MSG_ID, SMEMBAR_UPDT, percent, SYS_FOREVER);	
		}
		
		if( (Audio.freeSpace < DISK_RESERVED_SPACE)||
			(Audio.fptr > 0x7F800000) )
		{
			mMSG_send(uiParentMsgQ, SYS_MSG_ID, SSTATE_END, DONTCARE, SYS_FOREVER);
			Encoder.flag |= ENC_DISKFULL_POSTED;	
		}
	}
	
	return reqLen;
}


#pragma CODE_SECTION(ENCODER_cache, ".encoder_code")
///
/// Function serves as the encoder cache task handle. This task writes the 
/// media.
///
void ENCODER_cache(void)
{
	USHORT	buf[256];
	
	if(!(Coder.flag&F_CODER_USE_CACHE)) 
	{
		// Cache is requested to shut down, this should be the only
		// reason coming here when cache is not used.
		Coder.flag |= F_CODER_ENCODER_SETIDLE;
	 	if( Coder.flag & F_CODER_ENCODER_IDLE) SEM_post(SEM_cacheIdle);
	 	else SEM_post(SEM_media);
	 	return;
	}
	
	if(!(F_CODER_CACHESHUTDOWN & Coder.flag))
	{
		// If not in flushing mode, only write when cached enough data.
		if(cachedSecNum < MAX_CACHED_SECNUM) return;
	}
	
	while(cachedSecNum)
	{
		NAND_readSec(rdCacheSec, buf, FALSE);
		FAT_fwrite(&Audio.file, buf, 256);
		rdCacheSec = SYS_nextCacheSec(rdCacheSec);
		cachedSecNum--;
	}
	
	if( F_CODER_CACHESHUTDOWN & Coder.flag )
	{
	 	Coder.flag |= F_CODER_ENCODER_SETIDLE;
	 	if( Coder.flag & F_CODER_ENCODER_IDLE) SEM_post(SEM_cacheIdle);
	 	else 
	 	{
	 		SEM_post(SEM_media);
	 		return;
	 	}
	}
	HDD_setPowerMode(HDD_POWEROFF, 0);
}

#pragma CODE_SECTION(ENCODER_cacheInit, ".encoder_init_code")			
///
/// Function initialized the encoder cache interface.
///
BOOL ENCODER_cacheInit(void)
{
	if(Coder.flag&F_CODER_USE_CACHE)
	{
		wrCacheSec   = 
		rdCacheSec   = SYS_cacheStartSec();
		cachedSecNum = 0;
		
		HDD_setPowerMode(HDD_POWEROFF, 0);
	}
	return TRUE;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
