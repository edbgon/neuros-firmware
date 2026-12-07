/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// Audio module C header file.
///
/// <B>REVISION</B>
/// @li 11/04/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/26/2004 M.GAO	<br>
///		Added audio flag bit and macro definitions and myfi shutdown function 
///		prototype.
/// @li 02/13/2004 M.GAO	<br>
///		Added LinkIt audio format definition.
/// @li 03/16/2004 M.GAO	<br>
///		Added speed control interface function definition prototypes.
///

#ifndef AUDIO__H
#define AUDIO__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"
#include "../pipe/pipe.h"
#include "../generic/generic.h"
#include "../system/sys_cpld.h"
#include "audio_src.h"			// bobris: own SRC (replaces TI isrc.h)
#define SRC_inputBufferSize() (LeftSRC.inSize)	// samples per channel in a decoder block
// (TI ieq.h: no longer needed, own EQ)   
#include "../codec/codec.h"
#include "../fat/fat.h"

/*-- SHARED DEFINITIONS -----------------------------------------------------*/
#define MAX_VOLUME		63
#define MAX_GAIN		20

#define NORMAL_SPEED	512
#define MAX_SPEED		724
#define MIN_SPEED       300

///
/// Audio mode definition.
typedef enum 
{
	AM_PLAY,		///< Simple audio playback.
	AM_MYFI,		///< MyFi playback.
	AM_FMRADIO,		///< Simple FM tuner.
	AM_ILINK,		///< FM out for line in.
	AM_RECMIC,		///< Record from microphone.
	AM_RECLINE,		///< Record from line in.
	AM_RECFM,		///< Record from FM radio.
	AM_AUTOSCAN,	///< Autoscan mode, similar to COP_TUNER
	AM_TUNERMIC,	///< tuner mode but with micrphone enabled...MFG test
	AM_POWERDOWN,	///< Shut down entir audio interface.	
	AM_NULL			///< Audio interface is not valid.
} AUDIO_MODE;

///
/// Audio format definition.
typedef enum
{
	AF_MP3,			///< MP3 format.
	AF_WAV,			///< WAV format.
	AF_WMA,			///< WMA format.
	AF_OGG,			///< Ogg Vorbis format.
	AF_PCM,			///< Plain PCM.
	AF_ILINK,		///< LinkIt mode PCM.
	AF_NULL,		///< No audio data.
	AF_FLAC			///< bobris: FLAC (after AF_NULL so the older values stay).
} AUDIO_FORMAT;

///
/// Audio interface control enumeration.
typedef enum
{
	AI_CONFIG,		///< Config audio interface.
	AI_START,		///< Start audio interface.
	AI_PAUSE,		///< Pause audio interface.
	AI_STOP,		///< Stop current audio interface.
	AI_SHUTDOWN,	///< Shut down active audio interface.
	AI_UNMUTE		///< Unmute audio interface.
} AUDIO_CONTROL;

/// 
/// Energy Structure for Manufacturing Test code and generic energy estimator for other
/// audio applications 
typedef struct 
{
	long ShortTermEnergy;	///< the running short term energy for 35 frames of 64 sample audio
	long AverageEnergy;		///< average energy.  Should first be zeroed.
	///
	/// current frame count.  35 frames will be looked at before
	/// updating the AverageEnergy and zeroing the ShortTermEnergy.
	int FrameCount;			
	int *pFrame;			///< pointer at the audio frame
	int SlowPeak;			///< slowly decaying peak
	int FastPeak;			///< quickly decaying peak.
	int Temp;				///< temporary storage
	int Index;				///< indexing for accessing the source data
	int BlockSize;
	int SlowPeakdB;
	int FastPeakdB;
} st_AUDIOENERGY;

/// 
/// Audio Oscillator Structure for a discrete-time oscillator
typedef struct 
{
	int Tap1;
	int Tap2;
	int Coeff;
	int *pOutput;
} st_AUDIO_OSCILLATOR;

///
/// Audio control structure definition.
typedef struct 
{	
	File 		 file;		///< Decoder/encoder file handle.
	File 		 cachefile;	///< Caching file handle.
	AUDIO_MODE   mode;		///< Audio mode.
	AUDIO_FORMAT format;	///< Audio format.
	ULONG		 fptr;		///< Active audio file position pointer.
	ULONG		 playtime;	///< Audio play time in seconds.
	ULONG		 duration;	///< Audio duration in seconds.
	ULONG		 offset;	///< Audio file start offset.
	ULONG		 freeSpace;	///< Current disk free space in kilo(1024) bytes.
	USHORT		 wordCount;	///< Audio data word counter.
	USHORT		 kbCount;	///< Audio data KB counter.
	USHORT		 flag;		///< Audio interface flag.
} st_AUDIO;

// Audio flag bit definitions.
#define F_AUDIO_ISHISI	0x0001
#define F_AUDIO_ACTIVE	0x0002

#define AUDIO_isHisiRecording()		(Audio.flag &   F_AUDIO_ISHISI)
#define AUDIO_hiseRecording()		{Audio.flag |=  F_AUDIO_ISHISI;}
#define AUDIO_notHisiRecording()	{Audio.flag &= ~F_AUDIO_ISHISI;}

#define AUDIO_isActive()			(Audio.flag &   F_AUDIO_ACTIVE)
#define AUDIO_active()				{Audio.flag |=  F_AUDIO_ACTIVE;}
#define AUDIO_notActive()			{Audio.flag &= ~F_AUDIO_ACTIVE;}



#define AUDIO_isMyfiActive()  (AM_MYFI == Audio.mode)

/*-- GLOBAL DATA OBJECT REFERENCE -------------------------------------------*/




extern st_AUDIO 			Audio;

#define SYS_getCurPlayTime() 		(Audio.playtime)
#define SYS_getCurRecordDuration() 	(Audio.duration)

#if 0
extern SEM_Handle			SEM_audio;
#else
extern  SEM_Obj				SEM_sysaudio;
#define SEM_audio			(&SEM_sysaudio)
#endif

extern unsigned int			newSpeed;

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/
BOOL			AUDIO_initInterface(AUDIO_MODE,AUDIO_FORMAT,ULONG,ULONG);
void			AUDIO_setInterface(AUDIO_CONTROL);
void 			AUDIO_start(void);
BOOL			AUDIO_config(void);
void   			AUDIO_pause(void);
void 			AUDIO_stop(void);
void			AUDIO_unmute(void);
void 			AUDIO_shutdown(void);
void 			AUDIO_myfiShutdown(void);
void 			AUDIO_setCurrentTrack(void);
void 			AUDIO_getCacheTrackFile(int);
void 			AUDIO_setEQ(int *);
void			AUDIO_resetMyfiQuality(void);
extern void		AUDIO_toneGen (st_AUDIO_OSCILLATOR *);

#if 0
void 			AUDIO_queryIdle(void);
void			AUDIO_setIdle(void);
void 			AUDIO_waitIdle(USHORT);
#else
#define 		AUDIO_queryIdle() 	SEM_reset(SEM_audio, 0)
#define 		AUDIO_setIdle()		SEM_post(SEM_audio)
#define 		AUDIO_waitIdle(t)	{SEM_pend(SEM_audio, t);SEM_post(SEM_audio);}
#endif

extern void		AUDIO_Energy(st_AUDIOENERGY *);
#define 		AUDIO_energy(x) AUDIO_Energy(x)
void 			AUDIO_energyInit(st_AUDIOENERGY *, unsigned short);

extern int		AUDIO_speedFIR(int *, int *);
extern void		AUDIO_speedGetSample(int *, int*);
extern void		AUDIO_speedLoadCoeff(void);
int  			AUDIO_speedIsOutputBufferFull(void);
void			AUDIO_speedInit(void);
#define 		AUDIO_speedReset(s) {newSpeed = s;}

void 			AUDIO_setFilePtr(ULONG);
ULONG			AUDIO_getFilePtr(void);

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* AUDIO__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
