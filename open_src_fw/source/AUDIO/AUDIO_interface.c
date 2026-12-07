/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages the audio interface.
///
/// <B>REVISION</B>
/// @li 11/04/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/27/2004 M.GAO	<br>
///		Initialize fptr for encoder interface to keep track of active 
///		file size in words.
/// @li 02/06/2004 M.GAO	<br>
///		Added code to advance play queue without modifying the cache structure.
/// @li 03/24/2004 M.GAO	<br>
///		Properly handle cache if file pointed to by queue does not exist.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../system/sys_main.h"
#include "../message/message.h"
#include "../ui/playQ.h"
#include "audio.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
///
/// This global bridges the GUI and entir audio system. It has to sit in
/// internal memory.
#pragma DATA_SECTION (Audio, "idata_resident")
st_AUDIO Audio;

//#pragma DATA_SECTION (SEM_audio, "idata_resident")
// SEM_audio is used to sync the audio events.
//SEM_Handle SEM_audio = NULL;

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(AUDIO_initInterface, ".audio_code")
///
/// Function initializes the audio interface. Function loads proper audio code
/// into memory.
///
/// @param mode
/// 		Target audio mode.
/// @param format
///			Audio data format.
/// @param offset
///			Audio data file offset.
/// @param duration
///			Audio duration in seconds.
/// @return
///			TRUE if audio interface successfully initialized, otherwise FALSE.
///
BOOL AUDIO_initInterface(	AUDIO_MODE mode, 
							AUDIO_FORMAT format, 
							ULONG offset, 
							ULONG duration)
{
	USHORT		amode; // 0: playback, 1: record, 2 other.
	
	if(AF_NULL == format) return FALSE;
	
	AUDIO_queryIdle();

	Audio.mode     = mode;
	Audio.format   = format;
	
	if     ((AM_PLAY    == mode)||(AM_MYFI   == mode))                     amode = 0;
	else if((AM_RECLINE == mode)||(AM_RECMIC == mode)||(AM_RECFM == mode)) amode = 1;
	else                                                                   amode = 2;
	
	if(0 == amode)
	{
		Audio.cachefile=
		Audio.file     = *UI_getCurrentAudioFileFromPlayQ();
		Audio.playtime = 0L; 
		Audio.fptr     = 0L;
		Audio.offset   = offset;		
		Audio.duration = duration;
	}
	else if(1 == amode) 
	{
		Audio.duration = 0L;
		Audio.fptr     = 0L;
	}

	// Config coder system.
	mMSG_send(sysMsgQ, SYS_MSG_ID, SAUDIOCTL, AI_CONFIG, SYS_FOREVER);
	
	if(0 == amode)
	{
		// Create decoder tasks if not created already.
		mMSG_send(sysMsgQ, SYS_MSG_ID, SCREATETASK, DECODER_TASKS, SYS_FOREVER);
	}
	else if(1 == amode)
	{
		// Create encoder tasks if not created already.
		mMSG_send(sysMsgQ, SYS_MSG_ID, SCREATETASK, ENCODER_TASKS, SYS_FOREVER);
	}
	
	AUDIO_waitIdle(SYS_FOREVER);
	return TRUE;
}


#pragma CODE_SECTION(AUDIO_setInterface, ".audio_code")
///
/// Function sets to start the audio interface.
///
void AUDIO_setInterface(AUDIO_CONTROL ctl)
{
	AUDIO_queryIdle();
	mMSG_send(sysMsgQ, SYS_MSG_ID, SAUDIOCTL, ctl, SYS_FOREVER);
	AUDIO_waitIdle(SYS_FOREVER);
}

/*
#pragma CODE_SECTION(AUDIO_queryIdle, ".audio_code")
///
/// Function sets semaphore to query the audio status.
///
void AUDIO_queryIdle(void)
{
	SEM_reset(SEM_audio, 0);
}

#pragma CODE_SECTION(AUDIO_setIdle, ".audio_code")
///
/// Function posts semaphore to indicate audio interface is idle, 
/// which means the audio is either stably active or idle.
///
void AUDIO_setIdle(void)
{
	SEM_post(SEM_audio);
}

#pragma CODE_SECTION(AUDIO_waitIdle, ".audio_code")
///
/// Function queries semaphore to wait till audio interface is idle. 
/// NOTE: This fucntion and AUDIO_queryIdle(...) shall be used 
/// 		as a pair.
///			AUDIO_queryIdle(); 
///			{code to shut down audio}; 
///			AUDIO_waitIdle(SYS_FOREVER);
///
/// @param tick
///			Wait ticks before reporting failure.
///
void AUDIO_waitIdle(USHORT tick)
{
	SEM_pend(SEM_audio, tick);
}
*/

#pragma CODE_SECTION(AUDIO_setCurrentTrack, ".decoder_code")
///
/// Function fetches the current playback file pointer.
///
void AUDIO_setCurrentTrack(void)
{
	UI_setCurrentAudioFileInPlayQ();
}


#pragma CODE_SECTION(AUDIO_getCacheTrackFile, ".decoder_code")
///
/// Function fetches the file pointer of that to be cached.
///
/// @param setCacheFile
///			If non-zero, reset the cache file, otherwise seek next track only.
///
void AUDIO_getCacheTrackFile(int setCacheFile)
{
	if(setCacheFile)
	{
		File * fp = UI_getNextAudioFileFromPlayQ(setCacheFile);
		if(fp) Audio.cachefile = *fp;
	}
	else
		UI_getNextAudioFileFromPlayQ(setCacheFile);
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
