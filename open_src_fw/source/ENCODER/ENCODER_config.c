/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module initializes the encoder interface.
///
/// <B>REVISION</B>
/// @li 12/12/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/26/2004 M.GAO	<br>
///		Modified st_AUDIO to use bit-map flag to determine if it is hisi
///		recording or not.
/// @li 01/28/2004 M.GAO	<br>
///		Added code to initialize encoder mediaInit handle.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_main.h"
#include "../system/sys_hardware.h"
#include "../system/sys_assert.h"
#include "../codec/codec.h"
#include "../coder/coder.h"
#include "../audio/audio.h"
#include "../ui/ui.h"
#include "encoder.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
static USHORT _getBitrateIndex(void);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
#pragma DATA_SECTION(Encoder, 		".encoder_global")
///
/// Encoder globals.
/// Note that this global will be used by PCM SWIs, it has to be resident
/// all the time.
st_ENCODER Encoder;

#pragma DATA_SECTION (eib, 			".encoder_global")
#pragma DATA_SECTION (eob, 			".encoder_global")
///
/// encoder input bitstream data object.
EncoderInputBitstream  eib = { 0, 0, 1, 0 };
///
/// encoder output bitstream data object.
EncoderOutputBitstream eob = { 0, 0, 1 };

extern ULONG	sram_frameQ;
#ifdef MIC_CLEAN
extern void MIC_close(void);	// bobris: CODEC/MIC_ctl.c, the mic delay ring
#endif
extern short	sram_wrptr;
extern short	sram_rdptr;
extern short	sram_frameNum;
extern short	sram_noiseFrameNum;

#ifdef WAV_SUPPORT
extern int FakeSRAM[];
extern unsigned long  wavrFrameIdx;
extern unsigned short wavrChNum;
extern int *		  fsram_frameQ;
extern unsigned short fsram_frameNum;
extern unsigned short fsram_wrptr;
extern unsigned short fsram_rdptr;
#endif

extern unsigned long  mprFrameIdx;
extern unsigned short mprWordCounter;

/*-- FUNCTIONS --------------------------------------------------------------*/

#pragma CODE_SECTION(ENCODER_config, ".encoder_init_code")
///
/// Function configures the encoder module.
///
/// @param eType
///			Decoder type.
///
BOOL ENCODER_config( ENC_TYPE eType )
{
	Encoder.type = eType;
	Encoder.flag = 0;	
 	
	Coder.cache 	= ENCODER_cache;
	Coder.cacheInit	= ENCODER_cacheInit;
	Coder.mediaInit = ENCODER_mediaInit;
	
	Encoder.garbage = THROW_AWAY_SAMPLES;
	
	if(ENCMP3 == eType)
	{	
		Coder.coder						= ENCODER__mp3;
		Coder.media						= ENCODER__mp3media;	 		
		Coder.init						= ENCODER__mp3first;
	
		if((sram_frameQ = GEN_malloc(ENCODER_SRAM_BUFLEN)) == 0L) 
			SYS_die(SYS_ENCODER_CONFIG);
		sram_frameNum = MAX_SRAM_QFRAME;
		sram_wrptr = 
		sram_rdptr = 0;	
		
		switch(_getBitrateIndex())
		{
			case 0: 
				sram_noiseFrameNum = (4000/5)/ENCODER_MEDIA_PIPE_FRAMELEN;
				break;
			case 1: 
				sram_noiseFrameNum = (6000/5)/ENCODER_MEDIA_PIPE_FRAMELEN;
				break;
			case 2: 
				sram_noiseFrameNum = (8000/5)/ENCODER_MEDIA_PIPE_FRAMELEN;
				break;
			case 3: 
				sram_noiseFrameNum = (10000/5)/ENCODER_MEDIA_PIPE_FRAMELEN;
				break;
		}
		
		mprFrameIdx = 0L;
		mprWordCounter = 0;
				
		Encoder.encode.nested              = 0;
	  	Encoder.encode.posted              = 0;
	  	Encoder.encode.initialized         = 0;
	  	Encoder.encode.pipeAllocated       = 0;
	
	  	Encoder.encode.play                = 0;
	  	Encoder.encode.flush_len           = 0;
	  	Encoder.encode.test                = 0;
	  	Encoder.encode.data_start          = 0;
	  	Encoder.encode.data_new            = 0;
	  	Encoder.encode.data_len            = 0;
	  	Encoder.encode.req_pending         = 0;
	
	  	/* tells encoder whether a record file is open. */
	  	Encoder.encode.record_file_open    = 0;                
	  	
	  	/* tells encoder whether a record file is closed. */
	  	Encoder.encode.record_file_closed  = 0;                
	  	
	  	/* tells encoder to close record file  */
	  	Encoder.encode.close_record_file   = 0;                
		 		
		Encoder.encode.bsi.avail           = 0;
	  	Encoder.encode.bsi.sample_rate     = SR_44KHZ;
	  	Encoder.encode.bsi.bit_rate        = _getBitrateIndex();
	  	Encoder.encode.bsi.frame_size      = 0;
	
	#ifndef MONO
	  	Encoder.encode.bsi.no_of_channels = 2;
	#else
		Encoder.encode.bsi.no_of_channels = 1;
	#endif
	
	  	Encoder.encode.src_in_buf_size     = 0;
	
	  	Encoder.encode.tx_buf_size         = MMDRV_NUM_TXBUF_SAMPLES;
	  	Encoder.encode.quality             = 2;
	
		/*
	  	Encoder.encode.decode_out_buf_size = 0;
	  	Encoder.encode.fastfwd_chunk_size  = 0;
		*/
	}
	
	#ifdef WAV_SUPPORT
	else
	{	
		Coder.coder						= ENCODER__wav;
		Coder.media						= ENCODER__wavmedia;	 		
		Coder.init						= ENCODER__wavfirst;
		#ifdef REC_FLAC		// bobris
		if(UI_isRecFlac())
		{
			Coder.coder					= ENCODER__flac;
			Coder.media					= ENCODER__flacmedia;
			Coder.init					= ENCODER__flacfirst;
		}
		#endif
		
		wavrFrameIdx = 0L;	
		wavrChNum = (ES_MIC == ENCODER_getSource())? 1:2;			
		
		if(	(!SYS_isHDDpresent())&&(WAV_RECQUALITY_INDEX+2 == UI_recRate(sysParam.recQuality)) )
		{
			// Due file system overhead, we are not able to support 48KHz WAV 
			// stereo recording into NAND flash.
			wavrChNum = 1;
		}

		if((2==wavrChNum)&&(WAV_RECQUALITY_INDEX<UI_recRate(sysParam.recQuality)))
		{
			Coder.flag &= ~F_CODER_USE_CACHE;
		}
		
		fsram_frameQ = &FakeSRAM[0];
		fsram_frameNum = MAX_FSRAM_QFRAME;	
		#ifdef REC_FLAC
		if(UI_isRecFlac()) fsram_frameNum = FLAC_QFRAME;
		#endif
		fsram_wrptr = 
		fsram_rdptr = 0;	
		Encoder.encode.nested = 0;
	}
	#endif

	if( PIPE_init(&Encoder.mediaPipe, ENCODER_MEDIA_PIPE_FRAMELEN, 4, 0, 0) == 0 ) 
		SYS_die(SYS_ENCODER_CONFIG2);

	if( PIPE_init(&Encoder.pipe, ENCODER_PIPE_FRAMELEN, 2, 0, 0) == 0 ) 
		SYS_die(SYS_ENCODER_CONFIG4);
		
 	CODEC_recordHdlReset(); 			
	return TRUE;
}


#pragma CODE_SECTION(ENCODER_releaseObj, ".encoder_init_code")
///
/// Function releases all encoder allocated objects.
///
void ENCODER_releaseObj(void)
{
	PIPE_delete(&Encoder.pipe);
	PIPE_delete(&Encoder.mediaPipe);
	if(AF_MP3 == Audio.format) 
	{
		GEN_free(sram_frameQ);
		sram_frameQ = 0L;
	}
#ifdef MIC_CLEAN
	MIC_close();
#endif
}

#pragma CODE_SECTION(ENCODER_mediaInit, ".sram0_resident")
BOOL ENCODER_mediaInit(void)
{
	if(SYS_isHDDpresent())
	{
		USHORT buf[256];
		// Break decoder cache.
		buf[255] = 0;
		return NAND_writeSec(SYS_cacheStartSec()-1, buf, FALSE);
	}
	return FALSE;
}

#pragma CODE_SECTION(ENCODER_setSource, ".sram0_resident")
///
/// Function sets up the encoder input source.
///
/// @param source
///			Audio input source.
///
void ENCODER_setSource(ES_SOURCE source)
{
	Coder.encSource = (USHORT)source;
}

#pragma CODE_SECTION(ENCODER_getSource, ".sram0_resident")
///
/// Function returns the encoder input source.
///
/// @return
///			Audio input source.
///
ES_SOURCE ENCODER_getSource(void)
{
	return (ES_SOURCE)Coder.encSource;
}

#pragma CODE_SECTION(ENCODER_getAudioMode, ".encoder_init_code")
///
/// Function returns current encoding audio mode.
///
/// @param source
///			Audio input source.
/// @return
///			Audio mode.
///
USHORT ENCODER_getAudioMode(USHORT source)
{
	if     (ES_LINEIN == source) return AM_RECLINE;
	else if(ES_RADIO  == source) return AM_RECFM;
								 return AM_RECMIC;
}


#pragma CODE_SECTION(ENCODER_getAudioFormat, ".encoder_init_code")
///
/// Function returns current encoding format.
///
/// @return
///			Audio encoding format.
///
USHORT ENCODER_getAudioFormat(void)
{
	#ifdef WAV_SUPPORT
	if(sysParam.recQuality >= WAV_RECQUALITY_INDEX) return AF_WAV;
	#endif
													return AF_MP3;
}

#pragma CODE_SECTION(_getBitrateIndex, ".encoder_init_code")
// Function returns current encoding bitrate index.
USHORT _getBitrateIndex(void)
{
	if(AUDIO_isHisiRecording()) return 0;
	
	// Only good for MP3 encoding.
	return(sysParam.recQuality-1);
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
