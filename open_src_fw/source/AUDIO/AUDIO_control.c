/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module controls the audio interface.
///
/// <B>REVISION</B>
/// @li 11/11/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/15/2004 M.GAO	<br>
///		Reset audio mode at API level other than in _stopAudio,
///		since mode is still used after _stopAudio gets called.
/// @li 01/20/2004 M.GAO	<br>
///		MyFi antenna support code was accidently disabled.
/// @li 01/26/2004 M.GAO	<br>
///		Implemented the audio macros to prevent audio interface shutdown
///		malfunction.
///		Delay shutting MyFi down by 10 seconds.
/// @li 01/28/2004 M.GAO	<br>
///		EQ index needs to be subtracted by 2.
/// @li 02/13/2004 M.GAO	<br>
///		LinkIt style MyFi hidden feature support.
/// @li 02/17/2004 M.GAO	<br>
///		When EQ is off, use default EQ value.
///		Added MyFi quality API function.
/// @li 02/27/2004 M.GAO	<br>
///		Turn on transmitter after Codec being initialized to get rid of MyFi
///		startup pop noise, eliminate delay after MyFi frequency is set.
/// @li 03/04/2004 M.GAO	<br>
///		Reset the record interface flag to indicate active recording in case 
///		recording was initiated from playback state.
/// @li 03/09/2004 M.GAO	<br>
///		Added MyFi MF test mode setup code. 
/// @li 03/11/2004 M.GAO	<br>
///		Unioned MyFi and normal playback IPROG code.
/// @li 03/16/2004 M.GAO	<br>
///		Audio speed interface initialization code.
/// @li 03/31/2004 M.GAO	<br>
///		Added decoder file offset controls.
/// @li 04/23/2004 M.GAO	<br>
///		Has to run EQ once to initialize, don't know why.
/// @li 05/31/2004 M.GAO	<br>
///		Added mixer support.
///
/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../system/sys_hiddenfeature.h"
#include "../system/sys_main.h"
#include "../system/sys_clock.h"
#include "../message/message.h"
#include "../codec/codec.h"
#include "../coder/coder.h"
#include "../decoder/decoder.h"
#include "../encoder/encoder.h"
#include "../fat/fat.h"
#include "../fmxmit/xmit_inc.h"
#include "../ui/ui.h"
#include "audio.h"
#include "audio_eq.h"			// bobris: own EQ (replaces TI's)
#include "audio_xfeed.h"		// bobris: headphone crossfeed

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
///
/// TI interface EQ ranges from -15 to 15.
#define EQ_VALUE_OFFSET	(15)	


static _audioConfig(BOOL, AUDIO_FORMAT);
static void _pauseAudio(void);
static void _stopAudio(void);
static void _myfiConfig(void);
static void _myfiAntenna(void);
static void _myfiShutdown(void);

/*-- STATIC DATA ------------------------------------------------------------*/
static BOOL 	myfiIsShutdown = TRUE;
static int 		EQgain[5];

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(AUDIO_config, ".audio_code")
///
/// Function configures the audio system.
///
/// @return
///			TRUE if audio system is successfully configured, otherwise FALSE.
///
BOOL AUDIO_config(void)
{
	AUDIO_MODE   mode   = Audio.mode;
	USHORT       amode; // 0: playback, 1: record, 2 other.
	
	if     ((AM_PLAY    == mode)||(AM_MYFI   == mode))                     amode = 0;
	else if((AM_RECLINE == mode)||(AM_RECMIC == mode)||(AM_RECFM == mode)) amode = 1;
	else                                                                   amode = 2;
	
	Coder.flag = SYS_isHDDpresent()? F_CODER_USE_CACHE:0;
	switch(Audio.format)
	{
		case AF_MP3:
		{
			if( 0 == amode )
			{
				GEN_load(MP3_CODE);
				GEN_load(MP3_CONST);
				GEN_reinit(MP3_DECODER_OBJ);
				DECODER_config(DECMP3);
				_audioConfig(TRUE, AF_MP3);
			}
			else if( 1 == amode )
			{
				GEN_load(MPR_CODE);
				GEN_load(MPR_CONST);
				GEN_reinit(MP3_ENCODER_OBJ);
				ENCODER_config(ENCMP3);
				_audioConfig(FALSE, AF_MP3);
			}
			break;
		}
		#ifdef WMA_SUPPORT
		case AF_WMA:
		{
			if( 0 == amode )
			{
				GEN_load(WMA_CODE);
				GEN_load(WMA_CONST);
				GEN_reinit(WMA_DECODER_OBJ);
				DECODER_config(DECWMA);
				_audioConfig(TRUE, AF_WMA);
			}
			break;
		}
		#endif
		#ifdef WAV_SUPPORT
		case AF_WAV:
		{
			if( 0 == amode )
			{
				GEN_load(WAV_CODE);
				GEN_load(WAV_CONST);
				GEN_reinit(WAV_DECODER_OBJ);
				DECODER_config(DECWAV);
				_audioConfig(TRUE, AF_WAV);
			}
			else if( 1 == amode )
			{
				GEN_load(WAVR_CODE);
				GEN_reinit(WAV_ENCODER_OBJ);
				ENCODER_config(ENCWAV);
				_audioConfig(FALSE, AF_WAV);
			}
			break;		
		}
		#endif
		#ifdef OGG_SUPPORT
		case AF_OGG:
		{
			if( 0 == amode )
			{
				GEN_load(OGG_CODE);
				GEN_load(OGG_CONST);
				GEN_reinit(OGG_DECODER_OBJ);
				DECODER_config(DECOGG);
				_audioConfig(TRUE, AF_OGG);
			}
			break;		
		}
		#endif
		#ifdef FLAC_SUPPORT
		case AF_FLAC:	// bobris
		{
			if( 0 == amode )
			{
				GEN_load(FLAC_CODE);
				DECODER_config(DECFLAC);
				_audioConfig(TRUE, AF_FLAC);
			}
			break;
		}
		#endif
		case AF_PCM:
		{		
			if(2 == amode) _audioConfig(-1, DONTCARE);
			break;
		}
	}

	AUDIO_setIdle();
	return TRUE;
}

#pragma CODE_SECTION(AUDIO_start, ".audio_code")
///
/// Function starts the audio interface.
///
void AUDIO_start(void)
{
	COP_MODE	 copMode;
	AUDIO_MODE   mode   = Audio.mode;

	SYS_autoResumePlayDisable();
	SYS_autoffDisable();
	AUDIO_active();
	   		
	switch(mode)
	{
		case AM_PLAY:
			GEN_load(PLAY_IPROG_CODE);
			#ifdef DJ_SUPPORT
			AUDIO_speedInit();
			#endif
			copMode = COP_MUSIC;
			#ifdef MIXER_SUPPORT
			CODEC_setHandle(CODEC_playPcmGet, CODEC_playPcmPut, DECODER_main, NULL);
			#else
			CODEC_setHandle(NULL, CODEC_playPcmPut, DECODER_main, NULL);
			#endif
			_myfiShutdown();
			break;
		case AM_MYFI:
			TMR_delete(TMR_MYFISHUTDOWN);
			GEN_load(MYFI_IPROG_CODE);
			copMode = COP_FMXMIT;
			#ifdef MIXER_SUPPORT
			CODEC_setHandle(CODEC_myfiPcmGet, CODEC_myfiPcmPut, DECODER_main, NULL);
			#else
			CODEC_setHandle(NULL, CODEC_myfiPcmPut, DECODER_main, NULL);
			#endif
			_myfiConfig();
			break;
		case AM_FMRADIO:
			copMode = COP_TUNER;
			CODEC_setHandle(CODEC_tunerPcmGet, CODEC_tunerPcmPut, NULL, NULL);
			// Immediately shuts down MyFi.
			AUDIO_myfiShutdown();
			break;
		case AM_RECMIC:
			SYS_recordActive();
			copMode = COP_MIC_RECORD;
			CODEC_setHandle(CODEC_micPcmGet, NULL, NULL, ENCODER_main);
			break;
		case AM_RECLINE:
			SYS_recordActive();
			copMode = COP_LINE_RECORD;
			CODEC_setHandle(CODEC_linePcmGet, CODEC_linePcmPut, NULL, ENCODER_main);
			break;
		case AM_RECFM:
			SYS_recordActive();
			CODEC_setHandle(NULL, NULL, NULL, ENCODER_main);
			Pcm.codecMode = COP_FM_RECORD;
			AUDIO_setIdle();
			return;
		case AM_AUTOSCAN:
		case AM_TUNERMIC:
			GEN_load(MYFI_IPROG_CODE);
			break;
		case AM_ILINK:
			TMR_delete(TMR_MYFISHUTDOWN);
			copMode = COP_ILINK;
			GEN_load(MYFI_IPROG_CODE);
			CODEC_setHandle(CODEC_linkitPcmGet, CODEC_linkitPcmPut, NULL, NULL);
			_myfiConfig();
			break;
		
		case AM_POWERDOWN:
		default:
			copMode = COP_POWERDOWN;
			CODEC_setHandle(NULL, NULL, NULL, NULL);
			break;
	}
	
	CODEC_config(copMode);
	// Turn on MyFi VCO after Codec is configured.
	if( (mode == AM_MYFI)||(mode == AM_ILINK) ) _myfiAntenna();
	
	AUDIO_setIdle();
}

#pragma CODE_SECTION(AUDIO_pause, ".audio_code")
///
/// Function pause the audio interface.
///
void AUDIO_pause(void)
{
	_pauseAudio();
	AUDIO_setIdle();
}

#pragma CODE_SECTION(AUDIO_unmute, ".audio_code")
///
/// Function unmute the audio interface.
///
void AUDIO_unmute(void)
{
	CODEC_unmute();
	AUDIO_setIdle();
}

#pragma CODE_SECTION(AUDIO_stop, ".audio_code")
///
/// Function shuts down active audio interface and releases all
/// data objects used by active interface.
///
void AUDIO_stop(void)
{	
	_stopAudio();
	AUDIO_setIdle();
}


#pragma CODE_SECTION(AUDIO_myfiShutdown, ".audio_code")
///
/// Function shuts down MyFi broadcasting.
///
void AUDIO_myfiShutdown(void)
{	
	register volatile unsigned int *pPortSubAddr;
	register volatile unsigned int *pPortSubData; 

	if( TRUE == myfiIsShutdown ) return;
	myfiIsShutdown = TRUE;

#if 0
	/* Get the Sub-address register address. */
	pPortSubAddr = (unsigned int*)MCBSP_SPSA_ADDR(2);								
	/* Get the Sub-address Data register address. */
	pPortSubData = (unsigned int*)MCBSP_SPAD_ADDR(2);
	*pPortSubAddr = MCBSP_SPCR2_SUBADDR;
	//' Set XRST = 0
	*pPortSubData &= (~(1<<XRST));
	*pPortSubAddr = MCBSP_SPCR1_SUBADDR;
	//' Set RRST = 0
	*pPortSubData &= (~(1<<RRST));

	*pPortSubAddr = MCBSP_PCR_SUBADDR;
	*pPortSubData |= ((1<<RIOEN)|(1<<FSRM)|(1<<CLKXM)|(1<<XIOEN));
	*pPortSubData &= (~((1<<FSRP)|(1<<CLKXP)));
#endif
	//StereoMod.Mute = 1;	
	GPIOSR = GPIOSR | VCTRL_XMIT;
	// Halt PCM only if the Codec interface is still MyFi since this
	// is a delayed operation.
	if(Pcm.codecMode == COP_FMXMIT) CODEC_haltPcm();
	
	//XmitSetup(NO_OUTPUT);
	//XmitSetup(NO_ENCODING);
	SYS_CLOCKOUTNOTNEEDED();	
}

#pragma CODE_SECTION(AUDIO_shutdown, ".audio_code")
///
/// Function completely shuts down the audio interface and deletes
/// all coder tasks and task level objects.
///
void AUDIO_shutdown(void)
{
	_stopAudio();
	if(AM_RECFM != Audio.mode)
	{
		SYS_audioNotActive();
		SYS_autoffEnable();
		if(AM_MYFI != Audio.mode) CODEC_haltPcm(); 
	}
	else SYS_recordNotActive();
	
	switch(Audio.mode)
	{
		case AM_MYFI:	
			_myfiShutdown();
			// Run through.
		case AM_PLAY:
			CODER_cacheShutdown();
			
			// Delete all coder tasks.
			SEM_delete(SEM_coder);
			SEM_delete(SEM_subcoder);
			SEM_delete(SEM_media);
			SEM_delete(SEM_subcoderIdle);
			SEM_delete(SEM_coderIdle);
			SEM_delete(SEM_mediaIdle);	
			//if(SYS_isHDDpresent())
			{
				SEM_delete(SEM_cacheIdle);
				SEM_delete(SEM_cache);
				TSK_delete(TSK_cache);
			}	
			TSK_delete(TSK_coder);
			TSK_delete(TSK_subcoder);
			TSK_delete(TSK_media);
			SYS_decoderTaskNotCreated();
			break;
		case AM_RECMIC:
		case AM_RECLINE:
		case AM_RECFM:
			// Delete all coder tasks.
			SEM_delete(SEM_coder);
			SEM_delete(SEM_media);
			SEM_delete(SEM_coderIdle);
			SEM_delete(SEM_mediaIdle);	
			SEM_delete(SEM_cacheIdle);
			SEM_delete(SEM_cache);
			//if(SYS_isHDDpresent()) 
			{
				TSK_delete(TSK_cache);
			}
			TSK_delete(TSK_coder);
			TSK_delete(TSK_media);
			if(AM_RECFM == Audio.mode) Audio.mode = AM_FMRADIO;
			// Reenable USB detection.
			SYS_usbEnabled();
			break;			
	}
	
	Audio.mode = AM_NULL;
	AUDIO_setIdle();	
}

#pragma CODE_SECTION(AUDIO_energyInit, ".audio_code")
///
/// Function initializes the energy calculation module.
///
/// @param pEnergy
///			Energy data structure.
///
void AUDIO_energyInit(st_AUDIOENERGY * pEnergy, unsigned short blockSize)
{
	pEnergy->ShortTermEnergy =
	pEnergy->AverageEnergy   = 0;
	
	pEnergy->FastPeak = 
	pEnergy->SlowPeak = 0;
	
	pEnergy->Index = 1;
	pEnergy->BlockSize = blockSize-1;
}


#pragma CODE_SECTION(AUDIO_setEQ, ".audio_code")
///
/// Function resets the EQ parameters.
///
/// @param pEq
///			New EQ parameters pointer.
///

void AUDIO_setEQ(int * pEq)
{
	USHORT 	ii = 5;
	int 	tmp;
	int 	eq[5] = {15,15,15,15,15};
	int *	p = &EQgain[0];
	
	if(NULL == pEq) pEq = eq;
	
	while(ii--)
	{
		tmp = *pEq - EQ_VALUE_OFFSET;
		if( (tmp < -15) || (tmp > 15) )
		{
			*pEq = 15;
			tmp = 0;
		}
		*p++ = tmp;
		pEq++;
	}
	
	AEQ_setGains(EQgain);
}

#pragma CODE_SECTION(AUDIO_getFilePtr, ".audio_code")
///
/// Function returns current audio file pointer offset. It currently
/// only supports decoder operation.
///
/// @return
///			File pointer offset in words.
///
ULONG AUDIO_getFilePtr(void)
{
	ULONG fptr = 0L;
	
	switch(Audio.format)
	{
		case AF_MP3:	DECODER_mp3fptr(&fptr); break;
		case AF_WAV:	DECODER_wavfptr(&fptr); break;
		case AF_OGG:	DECODER_oggfptr(&fptr); break;
		case AF_WMA:	DECODER_wmafptr(&fptr); break;
		#ifdef FLAC_SUPPORT
		case AF_FLAC:	DECODER_flacfptr(&fptr); break;
		#endif
	}
	return fptr;
}


#pragma CODE_SECTION(AUDIO_setFilePtr, ".audio_code")
///
/// Function sets audio file pointer to given offset. It currently
/// only supports decoder operation.
///
/// @param fptr
///			File pointer offset in words.
///
void AUDIO_setFilePtr(ULONG fptr)
{
	HWI_disable();
	Audio.offset = fptr;
	Decoder.flag |= DEC_MEDIASEEK;
	HWI_enable();
}


#pragma CODE_SECTION(AUDIO_resetMyfiQuality, ".audio_code")
///
/// Function resets MyFi quality control.
///
void AUDIO_resetMyfiQuality(void)
{
	if (sysParam.myfiQuality == 1)
 	{
		StereoMod.Stereo = 0;
 	}
 	else
 	{
 		StereoMod.Stereo = 1;
 	}
}


#pragma CODE_SECTION(_audioConfig, ".audio_code")
// Function configures the system audio modules to control the SRC, EQ, and 
// volume.
static _audioConfig( BOOL isDecode, AUDIO_FORMAT format ) 
{ 
	int				inBufSize;
	int				outBufSize;
	unsigned int	outRate;
	unsigned int	buf[64];
	
	AEQ_reset();
	AXF_reset();	// bobris: crossfeed
	AUDIO_setEQ(NULL);
	 	
	if(nandSysParam.eq.curEqIdx>=2)
		 AUDIO_setEQ(nandSysParam.eq.eqBands[nandSysParam.eq.curEqIdx-2]);				  			  	
	
	if(TRUE == isDecode)
	{
			
		
		/* Set up SRC output buffer size. */
		outBufSize 	= PCM_PIPE_FRAMELEN/2;
		outRate		= 44100;
		switch( format ) 
		{
			case AF_MP3:
				inBufSize = MP3_PIPE_FRAMELEN/2;	break;
			case AF_WAV:
				inBufSize = WAV_PIPE_FRAMELEN/2;	break;
			case AF_WMA:
				inBufSize = WMA_PIPE_FRAMELEN/2;	break;
			case AF_OGG:
				inBufSize = OGG_PIPE_FRAMELEN/2;	break;
			case AF_FLAC:
				inBufSize = FLAC_PIPE_FRAMELEN/2;	break;
		}

	}
	else if(FALSE == isDecode)
	{
		Audio.wordCount = 0;
		Audio.kbCount   = 0;
		
	  	if(AF_MP3 == format)
	  	{
			inBufSize 	= PCM_PIPE_FRAMELEN/2;
			outBufSize 	= MP3_PIPE_FRAMELEN/2;
			outRate		= 44100;	
		}
		#ifdef WAV_SUPPORT
		else if(AF_WAV == format)
		{
			inBufSize 	= ENCODER_PIPE_FRAMELEN/2;
			outBufSize 	= WAV_SRC_BUFLEN/2;			
			switch(UI_recRate(sysParam.recQuality))
			{
			case WAV_RECQUALITY_INDEX:		outRate = 8000;  break;
			case WAV_RECQUALITY_INDEX + 1:	outRate = 44100; break;
			case WAV_RECQUALITY_INDEX + 2:	outRate = 48000; break;
			}
		}
		#endif
	}
	else return;
	
	ASRC_init(&LeftSRC, inBufSize, outBufSize, 44100L, (long)outRate);	// bobris: own SRC
	ASRC_init(&RightSRC, inBufSize, outBufSize, 44100L, (long)outRate);
}      

#pragma CODE_SECTION(_pauseAudio, ".audio_code")
// Function pauses audio interface.
static void _pauseAudio(void)
{
	CODEC_mute();
	CODEC_setHandle(NULL, NULL, NULL, NULL);
	CODEC_config(Pcm.codecMode);
}


#pragma CODE_SECTION(_stopAudio, ".audio_code")
// Function stops the audio interface.
static void _stopAudio(void)
{
	if(!AUDIO_isActive()) return;
	
	switch(Audio.mode)
	{
		case AM_PLAY:
		case AM_MYFI:
			_pauseAudio();
			// Wait till coder task is idle.
			CODER_waitDecoderIdle();		
			DECODER_releaseObj();
			SYS_playNotActive();
			break;
		case AM_RECMIC:
		case AM_RECLINE:
		case AM_RECFM:
			if(AM_RECFM != Audio.mode)
			{
				CODEC_setHandle(NULL, NULL, NULL, NULL);
			}
			else
			{
				Pcm.codecMode = COP_TUNER;
				CODEC_setHandle(CODEC_tunerPcmGet, CODEC_tunerPcmPut, NULL, NULL);
			}
			
			CODEC_config(Pcm.codecMode);

			// Flush cache.
			CODER_cacheShutdown();
			ENCODER_releaseObj();
			break;
		case AM_FMRADIO:
			_pauseAudio();
			TUNER_control(OFF);
			SYS_radioNotActive();
			break;
		default:
			break;	
	}
	
	AUDIO_notActive();
}

#pragma CODE_SECTION(_myfiConfig, ".audio_code")
// Function sets up the MyFi interface.
static void _myfiConfig(void)
{
	unsigned short ii;
	
	if( FALSE == myfiIsShutdown ) return;
	SYS_clockSetup(CLOCK_MYFI);
	
	StereoMod.Mute = 0;
	
	if(SYS_HF_linkit())
	{
		XmitSetup(LOOPTHRU_ENCODING);
		if(SYS_HF_myfiTest()) StereoMod.Mute = 1;
	}
	else
	{
		XmitSetup(DECODED_ENCODING);
	}
				
	// Calculate channel index based on channel frequency.
	 #if 0
		ii =(1077-sysParam.myfiChannel)/6;
	 #else
		ii =(MAX_CHANNEL-sysParam.myfiChannel)/2;
	 #endif
				
	XMIT_SetFreq(XMIT_SET, ii);		// mid channel for right now.
	//SYS_delayMicrosecond(1000000);	// wait for 1 second
}

#pragma CODE_SECTION(_myfiAntenna, ".audio_code")
// Function sets up the MyFi antenna.
static void _myfiAntenna(void)
{
	if( FALSE == myfiIsShutdown ) return;
	myfiIsShutdown = FALSE;

 	SYS_delayMicrosecond(200000);	// wait for 200ms.
	XmitSetup(INTERNAL_ANT);
}

#pragma CODE_SECTION(_myfiShutdown, ".audio_code")
// Function sets up the MyFi antenna.
static void _myfiShutdown(void)
{
	StereoMod.Mute = 1;	
	TMR_create(TMR_MYFISHUTDOWN, 1500, TMYFISHUTDOWN, 0, NO_RELOAD);
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
