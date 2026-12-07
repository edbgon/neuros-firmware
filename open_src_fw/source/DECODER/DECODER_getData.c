/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides decoder cache support.
///
/// <B>REVISION</B>
/// @li 11/05/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/25/2004 M.GAO	<br>
///		Fix of over-cache problem when cache is full and the top cached track
///		is actively playing back. Also do not shut down HD when huge file
///		is active.
/// @li 01/27/2004 M.GAO	<br>
///		Added algorithm to preserve cache contents when audio interface is
///		shut down.
/// @li 02/06/2004 M.GAO	<br>
///		Added code to advance play queue without modifying the cache structure.
///		Also cache is carried over different playbacks, it is not safe to use 
///		cache header to determine "cached all" any more. CacheDepth is increased
///		every time a cached track is found instead.
/// @li 02/11/2004 M.GAO	<br>
///		Do not void cache pointed to by cacheHead while decoder is reading
///		from it.
/// @li 02/17/2004 M.GAO	<br>
///		Increased default cache depth to minimize break sound during caching.
/// @li 02/27/2004 M.GAO	<br>
///		Always check to sync the file pointer with cache when cache is not hit.
/// @li 03/04/2004 M.GAO	<br>
///		Boundary fix when playback hits the end of track. Corrected sector
///		offset calculation algorithm when starting from the middle of file.
///		Added cache state code to check cache only once when new file is dectected.
/// @li 03/10/2004 M.GAO	<br>
///		Cache sector offset shall always start on a sector boundary.
/// @li 04/06/2004 M.GAO	<br>
///		Check to set cache idle flag before any return from cache task.
/// @li 05/17/2004 M.GAO	<br>
///		Type cast seek offset to prevent sign overflow.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../system/sys_main.h"
#include "../message/message.h"
#include "../codec/codec.h"
#include "../coder/coder.h"
#include "../ui/playQ.h"
#include "decoder.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
#define MAX_CACHED_TRACKS	16

///
/// Cache control structure definition.
typedef struct st_CACHE
{
	struct st_CACHE * 	prev;			///< previous cache element.
	struct st_CACHE * 	next;			///< Next cache element.
	ULONG 				actvStartClus;	///< Actv file start cluster.
	ULONG				actvFileSize;	///< Actv file size.
	ULONG				secOffset;		///< File sector offset in cache.
	ULONG				startSec;		///< Start sector of file cache.
	ULONG				endSec;			///< End sector of file cache.
	ULONG				secNum;			///< Total number of cached sectors.
	BOOL				done;			///< File has been fully cached.
	USHORT				dummy;			///< Memory padding.
} st_CACHE;

///
/// Cache check state definitions.
typedef enum
{
	INCACHE_ALREADY, 	///< Data partially or wholly cached.
	INCACHE_CHECK,		///< Check to see if data is cached already.
	INCACHE_WAIT		///< Data not in cache, wait till it is cached.	
} IN_CACHE_STATE;

static BOOL _loadCache(void);
static void _saveCache(USHORT *);
static void _cacheShutdown(USHORT *);
static st_CACHE * _cachePosition(File *);
static BOOL _isCacheHit(File *, unsigned long, unsigned short *);
static unsigned short _cacheRead(unsigned long, unsigned short *, unsigned short);
//#define CACHE_RETURN() {HDD_setPowerMode(HDD_STANDBY_IMMEDIATE, 0); return;}
//#define CACHE_RETURN() {HDD_setPowerMode(HDD_SLEEP, 0); return;}
#define CACHE_RETURN() {HDD_setPowerMode(HDD_POWEROFF, 0); 			\
						if( F_CODER_CACHESETIDLE & Coder.flag )		\
						{SEM_post(SEM_cacheIdle);}					\
						return;}

/*-- STATIC DATA ------------------------------------------------------------*/
static st_CACHE 	playCACHE[MAX_CACHED_TRACKS];

static st_CACHE *	cacheHead;
static st_CACHE *	cacheTail;
static st_CACHE *	rdCache;
static st_CACHE *	wrCache;
static ULONG		wrCacheSec;
static ULONG		prevOffset;
static ULONG		cacheDepth;
static File			cachefile;

#pragma DATA_SECTION(cacheUpperThreshold, ".idata_resident")
#pragma DATA_SECTION(cacheLowerThreshold, ".idata_resident")
#pragma DATA_SECTION(inCacheState,        ".idata_resident")
static ULONG			cacheUpperThreshold;
static ULONG			cacheLowerThreshold;
static IN_CACHE_STATE	inCacheState;

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(DECODER_getData, ".decoder_code")
///
/// Function feeds data into docoder bit stream/buffer. A NAND cache is
/// managed here if HDD is present.
///
/// @param pD
///			Decoder input data pointer.
/// @param offset
///			Requested data offset in media file.
/// @param reqLen
///			Requested data length in words.
/// @return
///			Available data length in words.
///
unsigned short DECODER_getData( int * pD, unsigned long offset, unsigned short reqLen )
{
	unsigned short 	len;
	File *			fp = &Audio.file;
	if(FALSE == _isCacheHit(fp, offset, &reqLen))
	{
		if(offset != fp->ptr) FAT_fseek(fp, (long)(offset-fp->ptr), SEEK_MID);
		len = FAT_fread(fp, (unsigned short*)pD, reqLen);
	}
	else
	{
		len = _cacheRead(offset, (unsigned short*)pD, reqLen);
	}
	
	if(len == 0) DECODER_stop();
	
	return len;
}

#pragma CODE_SECTION(DECODER_cache, ".decoder_code")
///
/// Function serves as the decoder cache task handle. This task feeds the 
/// cache.
///
void DECODER_cache(void)
{
	unsigned short	len;
	st_CACHE *		c;
	unsigned short 	buf[256];	

	if( F_CODER_CACHESETIDLE & Coder.flag )
	{
		SEM_post(SEM_cacheIdle);
		return;
	}
	
	// bobris: Play Cache off: nothing to fill (shutdown still saves state).
	if( SYS_isPlayCacheOff() && !(F_CODER_CACHESHUTDOWN & Coder.flag) )
	{
		CACHE_RETURN();
	}
	
	// On entry, check the lower threshold.
	if( (!(F_CODER_CACHESHUTDOWN & Coder.flag)) &&
		(cacheDepth > cacheLowerThreshold) )
	{
		CACHE_RETURN();
	}
		
	while(1)
	{
		if( F_CODER_CACHESHUTDOWN & Coder.flag ) 
		{
			_cacheShutdown(buf);
			SEM_post(SEM_cacheIdle);
			CACHE_RETURN();
		}
		if( F_CODER_CACHESETIDLE & Coder.flag )
		{
			SEM_post(SEM_cacheIdle);
		}
		
		// Every time cache gets posted, check will be done 
		// in the following order,
		// 1) Is current audio file in cache queue and has it been fully cached?
		// 2) Is it necessary to update cache to read in more new data?

		// File in cache and fully cached, check to read in more.
		if( (rdCache->actvStartClus == Audio.file.startClus)&&
			(rdCache->actvFileSize == Audio.file.size)&&
			(rdCache->done == TRUE) )
		{
			if(wrCache->done == TRUE)
			{
				// Try next file.
				mMSG_send(uiParentMsgQ, SYS_MSG_ID, SNEXTAUDIOFILE, 1, SYS_FOREVER);
					
				// Get a copy of cachefile handle.
				//TSK_disable();
				cachefile = Audio.cachefile;
				//TSK_enable();
				c = _cachePosition(&cachefile);
				
				//if( (c->done == TRUE)&&(c == cacheHead) ) 
				//{
					// Already cached all tracks.
					//msgOUT.id = SYS_MSG_ID;
					//msgOUT.d1 = SCURRENTAUDIOFILE;
					//mMSG_send(uiParentMsgQ, &msgOUT, SYS_FOREVER);
					//CACHE_RETURN();
				//}
				//else 
				
				if( (c->actvStartClus == cachefile.startClus)&&
					(c->actvFileSize  == cachefile.size)&&
					(c->done == TRUE) ) 
				{
					cacheDepth += c->secNum;
					
					if(c->actvStartClus != wrCache->actvStartClus)
					{
						wrCacheSec += c->secNum;
						if(wrCacheSec > SYS_cacheEndSec()) wrCacheSec -= SYS_cacheSecNum();
					}
					CACHE_RETURN();
					//continue;
				}
				else
				{
					FAT_fseek(&cachefile, 0, SEEK_HEAD);
					//TSK_disable();
					cacheTail = c->next;
					cacheTail->actvStartClus = 0;
					cacheTail->done = FALSE;
				
					if(cacheTail == cacheHead) 
						cacheHead = cacheHead->next;

					wrCache           = c;
					wrCacheSec        =
					wrCache->startSec =
					wrCache->endSec	  =	c->prev->endSec;
					wrCache->secNum   = 0;
					wrCache->secOffset= 0;
						
					wrCache->actvStartClus = cachefile.startClus;
					wrCache->actvFileSize  = cachefile.size;
					wrCache->done     = FALSE;								
					//TSK_enable();
				}					
			}
		}
		else 
		{
			if( (wrCache->actvStartClus != Audio.file.startClus)||
				(wrCache->actvFileSize  != Audio.file.size)||
				(wrCache != rdCache))
			{
				ULONG secOffset = 0;
				
				mMSG_send(uiParentMsgQ, SYS_MSG_ID, SCURRENTAUDIOFILE, DONTCARE, SYS_FOREVER);
				
				//TSK_disable();
				cachefile = Audio.file;
				
				//TSK_enable();
				if(prevOffset > 0x40000)
				{
					secOffset = prevOffset/256;
					FAT_fseek(&cachefile, secOffset*256, SEEK_HEAD);
				}
				else FAT_fseek(&cachefile, 0, SEEK_HEAD);
				
				//TSK_disable();			
				if(wrCache->done == TRUE) 
				{
					wrCacheSec = wrCache->endSec;
					wrCache = wrCache->next;
					wrCache->startSec = wrCacheSec;
				}
				else wrCacheSec = wrCache->startSec;

				cacheTail = wrCache->next;
				cacheTail->actvStartClus = 0;
				cacheTail->done = FALSE;
				if(cacheTail == cacheHead) 
					cacheHead = cacheHead->next;
				
				wrCache->actvStartClus = cachefile.startClus;
				wrCache->actvFileSize  = cachefile.size;
						
				wrCache->endSec	  =	wrCacheSec ;
				wrCache->secNum   = 0;
				wrCache->done     = FALSE;
				wrCache->secOffset= secOffset;
				
				rdCache    = wrCache;
				cacheDepth = 0;
				//TSK_enable();
			}
		}
		
		// Check cache depth.
		if(cacheDepth > cacheUpperThreshold) 
		{
			DECODER_cacheDepthReset(2);
			mMSG_send(uiParentMsgQ, SYS_MSG_ID, SNEXTAUDIOFILE, 0, SYS_FOREVER);
			CACHE_RETURN();
		}
		
		if(SYS_nextCacheSec(wrCache->endSec) == cacheHead->startSec)
		{
			//TSK_disable();
			if( (cacheHead != wrCache) )
			{
				if(cacheHead != rdCache)  cacheHead = cacheHead->next;
				else CACHE_RETURN();
			}
			else 
			{
				// Cache is full.
				cacheHead->secOffset++;
				cacheHead->secNum--;
				cacheHead->startSec = SYS_nextCacheSec(cacheHead->startSec);
			}
			//TSK_enable();			
		}
		
		len = FAT_fread(&cachefile, buf, 256);
		NAND_writeSec(wrCacheSec, buf, FALSE);
		cacheDepth++;
		wrCacheSec = SYS_nextCacheSec(wrCacheSec);
		wrCache->endSec = wrCacheSec;
		wrCache->secNum++;
		if(len<256) wrCache->done = TRUE;
		
		SYS_swWdtReset();
	}
}			


#pragma CODE_SECTION(DECODER_cacheInit, ".decoder_code")			
///
/// Function initialized the decoder cache.
///
BOOL DECODER_cacheInit(void)
{
	DECODER_cacheDepthReset(0);
	if(TRUE == _loadCache()) return TRUE;
	
	cacheDepth = 0;
	cacheHead = &playCACHE[0];
 	while(cacheHead < &playCACHE[MAX_CACHED_TRACKS])
	{
		cacheHead->actvStartClus = 0;
		cacheHead->secOffset     = 0;
		cacheHead->startSec    =
 		cacheHead->endSec      = SYS_cacheStartSec();
		cacheHead->secNum      = 0;
		cacheHead->done        = FALSE;
		cacheHead->prev        = cacheHead-1;
		cacheHead->next        = cacheHead+1;
		cacheHead++;
	}
	cacheHead--;
	cacheHead->next = &playCACHE[0];
	cacheHead = &playCACHE[0];
	cacheHead->prev = &playCACHE[MAX_CACHED_TRACKS-1];
	
	cacheTail = cacheHead;	
	rdCache   = cacheTail;
	wrCache   = cacheTail;
	return TRUE;
}

#pragma CODE_SECTION(DECODER_stop, ".decoder_code")
// Function stops decoder interface due to EOF or error.
void DECODER_stop(void)
{
	Coder.flag |= F_CODER_DEC_EOF;
	//if(!(Decoder.flag&DEC_EOF_POSTED))
	//{
		// End of music.
		//mMSG_send(sysMsgQ, SYS_MSG_ID, SAUDIOCTL, AI_STOP, SYS_FOREVER);
		//mMSG_send(uiParentMsgQ, SYS_MSG_ID, SENDOFMUSIC, DONTCARE, SYS_FOREVER);
			
	//	Decoder.flag |= DEC_EOF_POSTED;
	//}
}

#pragma CODE_SECTION(DECODER_cacheDepthReset, ".decoder_code")
///
/// Function resets cache depth controls. This function also resets cache check
/// state to verify if file exists in cache.
///
/// @param mode
///			Cache depth control mode. 	0: reset to default. 
///										1: Double current.
///										2: Increment.
///
void DECODER_cacheDepthReset(unsigned short mode)
{
	TSK_disable();
	inCacheState = INCACHE_CHECK;
	if(0 == mode)
	{
		cacheUpperThreshold = 0x1000;
		cacheLowerThreshold = 0x800;
	}
	else 
	{
		if(1 == mode) // Double upper threshold.
		{
			cacheUpperThreshold <<= 1;
		}
		else // Increment upper threshold.
		{
			cacheUpperThreshold += 0x1000;
		}
		
		if(cacheUpperThreshold >= SYS_cacheSecNum() )
		{
			// Aligned to NAND page boundary.
			cacheUpperThreshold = SYS_cacheSecNum() - 62;
		}
	}
	TSK_enable();
}

#pragma CODE_SECTION(_isCacheHit, ".decoder_code")
// Function checks to see if requested data is fully in cache.
static BOOL _isCacheHit(File * fp, unsigned long offset, unsigned short * pReqLen)
{
	// bobris: Play Cache off reads straight from the disk, as without a HDD.
	if(!SYS_isHDDpresent() || SYS_isPlayCacheOff()) 	return FALSE;
	
	prevOffset = offset;

	if(INCACHE_ALREADY != inCacheState)
	{	
		if( (rdCache->actvStartClus != fp->startClus)||
			(rdCache->actvFileSize  != fp->size) )
		{
			if(INCACHE_CHECK == inCacheState)
			{
				// About to modifiy cache data structure, wait till
				// cache task is idle.
				CODER_waitCacheIdle();
				// New file, search if file is in cache.
				rdCache = _cachePosition(fp);
				inCacheState = ( (rdCache->actvStartClus == fp->startClus)&&
							 	 (rdCache->actvFileSize  == fp->size) )? INCACHE_ALREADY: INCACHE_WAIT;
			}
		}
		else inCacheState = INCACHE_ALREADY;
	}
	
	if(INCACHE_ALREADY == inCacheState)
	{
		if( *pReqLen+offset > fp->size )
		{
			if(fp->size > offset) 	*pReqLen = fp->size-offset;
			else 					
			{
				*pReqLen = 0;
				return TRUE;
			}
		}
		
		if( ((*pReqLen+offset)/256 <= rdCache->secOffset + rdCache->secNum) &&
			(offset/256 >= rdCache->secOffset) )
		{
			return TRUE;
		}
		else if(offset != fp->ptr) FAT_fseek(fp, (long)(offset-fp->ptr), SEEK_MID);
		
		if(offset/256 < rdCache->secOffset)
		{
			// Rewind out of boundary, void it and recache all.
			rdCache->actvStartClus = 0;
		}
	}
	
	cacheDepth = 0;
		
	if(SEM_count(SEM_cache) == 0) SEM_post(SEM_cache);
	return FALSE;
}


#pragma CODE_SECTION(_cacheRead, ".decoder_code")
// Function reads data out of cache.
static unsigned short _cacheRead(unsigned long offset, unsigned short * pD, unsigned short reqLen)
{
	ULONG	sec;
	USHORT	wordOffset;
	USHORT	len;
	USHORT	buf[256];

	sec = offset/256 + rdCache->startSec - rdCache->secOffset;
	if(sec > SYS_cacheEndSec())
	{
		sec = sec - SYS_cacheSecNum();
	}
	
	if(sec <= wrCacheSec)
	{
		cacheDepth = wrCacheSec - sec;
	}
	else
	{
		cacheDepth = SYS_cacheSecNum() + wrCacheSec - sec;
	}
	
	wordOffset = offset%256;
	
	NAND_readSec(sec, buf, FALSE);
	sec = SYS_nextCacheSec(sec);

	len = 256-wordOffset;
	if(len > reqLen)
	{
	 	memcpy(pD, buf+wordOffset, reqLen);
	}		
	else
	{
		memcpy(pD, buf+wordOffset, len);
		pD += len;
		
		while(len < reqLen)
		{
			if(reqLen-len >= 256)
			{
				// bobris: whole sectors skip the sector cache (keeps DB sectors).
				NAND_readSecNC(sec, pD);
			}
			else break;
			sec = SYS_nextCacheSec(sec);	
			pD  += 256;
			len += 256;	
		}
		
		if(len != reqLen)
		{
			NAND_readSec(sec, buf, FALSE);
			len = reqLen-len;
			memcpy(pD, buf, len);
		}
	}
	
	if( (cacheDepth < cacheLowerThreshold) )
	{
		if(SEM_count(SEM_cache) == 0) SEM_post(SEM_cache);
	}

	return reqLen;
}

#pragma CODE_SECTION(_cachePosition, ".decoder_code")
// Function tells cache position of specified file, if not cached, return the 
// cache tail.
static st_CACHE * _cachePosition(File * fp)
{
	st_CACHE *	c = cacheHead;
	ULONG		clus = fp->startClus;
	ULONG		size = fp->size;
	
	while( (c->actvStartClus != clus)||(c->actvFileSize != size) )
	{
		if(c == cacheTail) break;
		c = c->next;
	}
	return c;
}

#pragma CODE_SECTION(_loadCache, ".decoder_code")
// Function checks to load the cache header, first sector.
static BOOL _loadCache(void)
{
	USHORT		ii;
	USHORT * 	p;
	USHORT *	pCache;
	// First sector is reserved for cache control parameters.
	// 255: magic ID, 0x1234
	USHORT 		buf[256];

	if(!SYS_isHDDpresent()) return TRUE;
	
	NAND_readSec(SYS_cacheStartSec()-1, buf, FALSE);
	if(0x1234 != buf[255]) return FALSE;
	p = &buf[0];
	cacheHead  = (st_CACHE *)*p++;
	cacheTail  = (st_CACHE *)*p++;
	rdCache	   = (st_CACHE *)*p++;
	wrCache    = (st_CACHE *)*p++;
	wrCacheSec =((ULONG)*p++)<<16;
	wrCacheSec|= *p++;
	prevOffset =((ULONG)*p++)<<16;
	prevOffset|= *p++;
	cacheDepth =((ULONG)*p++)<<16;
	cacheDepth|= *p++;
	
	pCache = (USHORT *)&cachefile;
	for(ii = 0; ii < sizeof(File); ii++)
	{
		*pCache++ = *p++;
	}
			
	NAND_readSec(SYS_cacheStartSec()-2, buf, FALSE);
	p = &buf[0];
	pCache = (USHORT *)&playCACHE[0];
	for(ii = 0; ii < MAX_CACHED_TRACKS*sizeof(st_CACHE); ii++)
	{
		*pCache++ = *p++;
	}
	
	// Break the cache here.
	buf[255] = 0;
	NAND_writeSec(SYS_cacheStartSec()-1, buf, FALSE);
	NAND_flush();
	HDD_setPowerMode(HDD_POWEROFF, 0);
	return TRUE;
}

#pragma CODE_SECTION(_saveCache, ".decoder_code")
// Function saves the cache header back to cache file.
static void _saveCache(USHORT * buf)
{
	USHORT		ii;
	USHORT * 	p;
	USHORT *	pCache;
	// First 2 sectors are reserved for cache control parameters.
	// 255: magic ID, 0x1234
		
	if(!SYS_isHDDpresent()) return;
	
	p = &buf[0];
	pCache = (USHORT *)&playCACHE[0];
	for(ii = 0; ii < MAX_CACHED_TRACKS*sizeof(st_CACHE); ii++)
	{
		*p++ = *pCache++;
	}
	NAND_writeSec(SYS_cacheStartSec()-2, buf, FALSE);

	buf[255] = 0x1234;
	p = &buf[0];
	*p++ = (USHORT)cacheHead;
	*p++ = (USHORT)cacheTail;
	*p++ = (USHORT)rdCache;
	*p++ = (USHORT)wrCache;
	*p++ = (USHORT)(wrCacheSec>>16);
	*p++ = (USHORT)(wrCacheSec&0x0ffff);
	*p++ = (USHORT)(prevOffset>>16);
	*p++ = (USHORT)(prevOffset&0x0ffff);
	*p++ = (USHORT)(cacheDepth>>16);
	*p++ = (USHORT)(cacheDepth&0x0ffff);

	pCache = (USHORT *)&cachefile;
	
	for(ii = 0; ii < sizeof(File); ii++)
	{
		*p++ = *pCache++;
	}
	NAND_writeSec(SYS_cacheStartSec()-1, buf, FALSE);
}

#pragma CODE_SECTION(_cacheShutdown, ".decoder_code")
// Function shuts down cache and preserve parameters.
static void _cacheShutdown(USHORT * buf)
{
	if(FALSE == wrCache->done)
	{
		if(TRUE == rdCache->done) wrCache = wrCache->prev;
	}	
	_saveCache(buf);
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
