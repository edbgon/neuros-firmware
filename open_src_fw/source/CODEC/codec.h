/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// Codec module C header file.
///
/// <B>REVISION</B>
/// @li 11/03/2003 M.GAO	<br>
///     Initial creation.
/// @li 02/13/2004 M.GAO	<br>
///		LinkIt style MyFi hidden feature support.
///

#ifndef CODEC__H
#define CODEC__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"
#include "../pipe/pipe.h"
#include "../generic/generic.h"
#include "../system/sys_cpld.h"
#include "aic23.h"

/*-- SHARED DEFINITIONS -----------------------------------------------------*/
#define MAX_MIC_GAIN	20
#define MIN_MIC_GAIN	0
#define MAX_LINE_GAIN	12
#define MIN_LINE_GAIN	-12

#define CODEC_McBSP	(0)				/* Codec uses McBSP 0 */

#define BUF_OUTPUTSIZE		(256) 	/* Codec output buffer size in words. */
#define PCM_PIPE_FRAMELEN	(128)	/* Length of pipe frame. */
#define PCM_CHANNEL_BUFLEN	(64)	/* Length of channel data buffer. */
#define MP3_PIPE_FRAMELEN	(1152)	/* MP3 pipe frame length. */
#define WAV_PIPE_FRAMELEN	(576)	/* WAV pipe frame length. */
#define WMA_PIPE_FRAMELEN	(1024)	/* WMA pipe frame length. */
#define FLAC_PIPE_FRAMELEN	(1152)	/* FLAC pipe frame length (bobris). */
#define OGG_PIPE_FRAMELEN   (64)

typedef void 	(* PFPCMPUT)		( int *, int);
typedef void 	(* PFPCMGET)		( int *, int);
typedef int * 	(* PFPCMDEC)		( void );
typedef int * 	(* PFPCMENC)		( void );

///
/// Codec operation mode definition.
typedef enum 
{
	COP_MUSIC		= 0x0001,	///< Simple audio playback.
	COP_TUNER		= 0x0002,	///< Simple FM tuner.
	COP_FMXMIT		= 0x0004,	///< FM out while audio playback.
	COP_ILINK		= 0x0008,	///< FM out for line in.
	COP_MIC_RECORD	= 0x0010,	///< Record from microphone.
	COP_LINE_RECORD	= 0x0020,	///< Record from line in.
	COP_FM_RECORD	= 0x0040,	///< Record from FM radio.
	COP_AUTOSCAN	= 0x0080,	///< Autoscan mode, similar to COP_TUNER
	COP_TUNER_MIC	= 0x0100,	///< tuner mode but with micrphone enabled...MFG test
	COP_PCMHALTED	= 0x0200,	///< PCM halted.
	COP_POWERDOWN	= 0x0000	///< Shut down codec.	
} COP_MODE;


///
/// PCM_Globals structure definition. 
typedef struct 
{
  	UINT16		flag;		///< PCM operation control flag.  
  	PIPE_Obj    pipe;   	///< Pointer to PCM pipe object. 
  	PFPCMPUT   	putFunc;	///< PCM data input handle.
  	PFPCMGET	getFunc;	///< PCM data output handle. 
  	PFPCMDEC	decode;		///< PCM decoder handle.
  	PFPCMENC	encode;		///< PCM encoder handle.
  	PFPCMPUT   	newPutFunc;	///< New PCM data input handle.
  	PFPCMGET	newGetFunc;	///< New PCM data output handle.
  	ULONG		sampleRate;	///< PCM sample rate. 
	COP_MODE  	codecMode;	///< Codec operation mode.  	
} st_PCM; 
// PCM control flag bits definition.
#define HAVE_NEXT_BLOCK		(0x0001)
#define STARTED_NEXT_BLOCK	(0x0002)
#define UPPER_HALF_BUF		(0x0004)   
#define IS_MUTED			(0x0008)
// Do NOT modify above definitions without looking CODEC ISR routines!
#define SAMPLE_RATE_CHANGED (0x0010)

#define PCM_samplerateChanged()		{Pcm.flag |= SAMPLE_RATE_CHANGED;}
#define PCM_samplerateNotChanged()	{Pcm.flag &= ~SAMPLE_RATE_CHANGED;}

#define CODEC_WARMUP()		CODEC_config(COP_TUNER)
#define CODEC_COOLDOWN()	CODEC_config(COP_POWERDOWN)

/*-- GLOBAL DATA OBJECT REFERENCE -------------------------------------------*/
extern SWI_Obj 		SWI_data;
extern SWI_Obj 		SWI_pcm;
extern st_PCM 		Pcm;   
extern int 			BUF_output[];          

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/
#define 		CODEC_myfiPcmGet CODEC_linkitPcmGet
#define			CODEC_playPcmGet CODEC_linkitPcmGet

void 			CODEC__spiWrite(unsigned short);
void			CODEC__defaultPcmGet(int *, int);
void			CODEC__defaultPcmPut(int *, int);

void			CODEC_linkitPcmGet(int *, int);
void			CODEC_linkitPcmPut(int *, int);
void			CODEC_autoscanPcmGet(int *, int);
void			CODEC_autoscanPcmPut(int *, int);
void			CODEC_linePcmGet(int *, int);
void			CODEC_linePcmPut(int *, int);
void			CODEC_micPcmGet(int *, int);
void			CODEC_tunerPcmPut(int *, int);
void			CODEC_tunerPcmGet(int *, int);
void			CODEC_playPcmPut(int *, int);
void			CODEC_myfiPcmPut(int *, int);
void			CODEC_config(COP_MODE);
void 			CODEC_data(void);
void 			CODEC_init(void);
void 			CODEC_hpVolume(int);
void			CODEC_gain();
void 			CODEC_pcm(void);
void 			CODEC_power(COP_MODE);
void 			CODEC_setHandle(PFPCMGET, PFPCMPUT, PFPCMDEC, PFPCMENC);
void 			CODEC_mute(void);
void 			CODEC_unmute(void);
void			CODEC_recordHdlReset(void);
void 			CODEC_haltPcm(void);
/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* CODEC__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
