/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// Coder module C header file.
///
/// <B>REVISION</B>
/// @li 11/05/2003 M.GAO	<br>
///     Initial creation.
/// @li 03/04/2004 M.GAO	<br>
///		Added decoder EOF control flag definition.
///

#ifndef CODER__H
#define CODER__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"
#include "../audio/audio.h"
#include "../fat/fat.h"

/*-- SHARED DEFINITIONS ------------------------------------------------------*/

typedef BOOL 	(*PFCODER) 		(void);
typedef USHORT 	(*PFMEDIA) 		(void);
typedef BOOL	(*PFMEDIAINIT)	(void);
typedef void 	(*PFCACHE) 		(void);
typedef BOOL 	(*PFINIT)		(void);
typedef BOOL 	(*PFCACHEINIT)	(void);

///
/// Coder control structure definition.
typedef struct 
{	
	PFCODER		coder;		///< Decoder/encoder handle.
	PFCODER		subcoder;	///< Sub Decoder handle.
	PFMEDIA		media;		///< Decoder/encoder media access handle.
	PFMEDIAINIT mediaInit;	///< Decoder/encoder media init handle.
	PFCACHE		cache;		///< Decoder/encoder cache handle.
	PFCACHEINIT	cacheInit;	///< Coder cache init function handle.
	PFINIT		init;		///< Coder init function handle.	
	PFINIT		subcoderInit;///< Subcoder init function handle.
	USHORT		encSource;	///< Encoding source, mic/linein/FM.	
	USHORT		flag;		///< Various code flag.
} st_CODER;
// Code flag bit definitions.
#define F_CODER_SETIDLE				0x0001	// Set coder to idle state (decoder).
#define F_CODER_CACHESETIDLE		0x0002	// Set cache to idle state.
#define F_CODER_CACHESHUTDOWN		0x0004  // shut down cache.
#define F_CODER_ENCODER_IDLE    	0x0010  // Encoder is in idle state.
#define F_CODER_ENCODER_SETIDLE 	0x0020  // Set encoder to idle state.
#define F_CODER_ENCODER_DATAPENDING 0x0040	// Encoder output data buffer is not empty.
#define F_CODER_DEC_EOF				0x0080	// Decoder input hits the end of file.
#define F_CODER_DEC_EOF_POSTED		0x0100	// Decoder EOF post flag.
#define F_CODER_USE_CACHE			0x8000	// Set flag to use cache.

///
/// WAV header structure definition. Note that a char requires 16 bits in 
/// DSP while only 8 bits in PC, the size of st_WAVHEADER is 6 words bigger 
/// than the actual wave header size.
typedef	struct
{
	char					chID[4];	
	unsigned long			ckSize;   		//Counted by bytes.
	char					wave_ckID[4];
	char					fmt_ckID[4];
	unsigned long			fmt_ckSize;  	//Counted by bytes.
	unsigned short			formatTag;
	unsigned short			nChannels;
	unsigned long			nSamplesPerSec;	//SampleRate
	unsigned long			nAvgBytesPerSec;//ByteRate
	unsigned short			nBlockAlign;
	unsigned short			nBitsPerSample;
} st_WAVHEADER;

/*-- GLOBAL DATA OBJECT REFERENCE -------------------------------------------*/
extern TSK_Handle 	TSK_media;
extern TSK_Handle 	TSK_cache;
extern TSK_Handle	TSK_coder;
extern TSK_Handle	TSK_subcoder;
extern SEM_Handle	SEM_coder;
extern SEM_Handle	SEM_subcoder;
extern SEM_Handle	SEM_media;
extern SEM_Handle	SEM_cache;
extern SEM_Handle	SEM_coderIdle;
extern SEM_Handle	SEM_subcoderIdle;
extern SEM_Handle	SEM_mediaIdle;
extern SEM_Handle	SEM_cacheIdle;
extern st_CODER 	Coder;

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/
void			CODER_main(void);
void			CODER_submain(void);
void			CODER_media(void);
void			CODER_cache(void);
void 			CODER_waitDecoderIdle(void);
void 			CODER_waitEncoderIdle(void);
void			CODER_cacheShutdown(void);
void 			CODER_waitCacheIdle(void);

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* CODER__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
