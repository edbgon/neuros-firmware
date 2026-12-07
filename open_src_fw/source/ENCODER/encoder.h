/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// Encoder module C header file.
///
/// <B>REVISION</B>
/// @li 11/05/2003 M.GAO	<br>
///     Initial creation.
///
#ifndef ENCODER__H
#define ENCODER__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"
#include "../iface/mp3enc.h"
#include "../pipe/pipe.h"

/*-- SHARED DEFINITIONS -----------------------------------------------------*/
#define ENCODER_PIPE_FRAMELEN		1152
#define ENCODER_MEDIA_PIPE_FRAMELEN	0x100

#define ENCODER_SRAM_BUFLEN			0x3000
#define MAX_SRAM_QFRAME				(ENCODER_SRAM_BUFLEN/ENCODER_MEDIA_PIPE_FRAMELEN)
#define RESERVED_SRAM_QFRAME		(0x1000/ENCODER_MEDIA_PIPE_FRAMELEN)

#ifdef WAV_SUPPORT
#define ENCODER_FSRAM_BUFLEN		0x6000
// bobris: FLAC recording: the queue is shorter, the encoder has the rest.
#define FLAC_FSRAM_BUFLEN			0x4000
#define FLAC_QFRAME					(FLAC_FSRAM_BUFLEN/ENCODER_MEDIA_PIPE_FRAMELEN)
#define FLAC_HDRWORDS				21		// = FE_HDRWORDS
#define MAX_FSRAM_QFRAME			(ENCODER_FSRAM_BUFLEN/ENCODER_MEDIA_PIPE_FRAMELEN)
#define	WAV_SRC_BUFLEN				(ENCODER_MEDIA_PIPE_FRAMELEN*2)
#endif

#define THROW_AWAY_SAMPLES			(2*(44100/5)/ENCODER_PIPE_FRAMELEN)

#define SR_INVALID 0xFFFF
#define SR_8KHZ    0x0000
#define SR_11KHZ   0x0001
#define SR_16KHZ   0x0002
#define SR_22KHZ   0x0003
#define SR_44KHZ   0x0004
#define SR_12KHZ   0x0005
#define SR_24KHZ   0x0006
#define SR_32KHZ   0x0007
#define SR_48KHZ   0x0008

#define BR_INVALID 0xFFFF
#define BR_64		 0x0000
#define BR_96		 0x0001
#define BR_128     0x0002
#define BR_160     0x0003

///
/// Encoder source enumeration.
typedef enum
{
	ES_LINEIN,
	ES_RADIO,
	ES_MIC
} ES_SOURCE;

///
/// Encoder type definition.
typedef enum 
{
	ENCMP3,
	ENCWMA,
	ENCWAV,
	Invalid_Encoder_Type
} ENC_TYPE;

///
/// Encoder control structure definition.
typedef struct 
{
	ENC_TYPE				type;		///< Encoder type specifier.
	PIPE_Obj				pipe;		///< Data input pipe.
	PIPE_Obj				mediaPipe; 	///< Media pipe.
	EncoderSideInfo 		encode;		///< TI encoder object.
	USHORT					garbage;	///< Startup garbage audio counter. 
	USHORT					flag;		///< Various encoder flags.
} st_ENCODER;

// Encoder flag bit definitions.
#define ENC_PIPE_WRITENEXT_PENDING 		0x0001
#define ENC_DISKFULL_POSTED				0x0002

/*-- GLOBAL DATA OBJECT REFERENCE -------------------------------------------*/
extern st_ENCODER Encoder;

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/
int * 			ENCODER_main(void);
BOOL 			ENCODER_config(ENC_TYPE);
void 			ENCODER_releaseObj(void);
void			ENCODER_setSource(ES_SOURCE);
ES_SOURCE 		ENCODER_getSource(void);
USHORT			ENCODER_getAudioMode(USHORT);
USHORT			ENCODER_getAudioFormat(void);
BOOL			ENCODER_mediaInit(void);

BOOL 			ENCODER__mp3(void);
USHORT 			ENCODER__mp3media(void);
BOOL 			ENCODER__mp3first(void);
BOOL 			ENCODER__wav(void);
USHORT 			ENCODER__wavmedia(void);
BOOL 			ENCODER__wavfirst(void);
int 			ENCODER__wavEncode(int *, int *, int, int);
int 			ENCODER__createWaveHeader(USHORT *);

BOOL			ENCODER__flac(void);		// bobris: flacenc/ENCODER__flac.c
USHORT			ENCODER__flacmedia(void);
BOOL			ENCODER__flacfirst(void);
void			ENCODER__flacheader(USHORT *);
unsigned long	ENCODER__flacsamples(void);
void			ENCODER__flacsizes(USHORT *);
void			ENCODER_cache(void);
BOOL 			ENCODER_cacheInit(void);
unsigned short 	ENCODER_putData(int *, unsigned short);
void            ENCODER_putInputBuf(void);
BOOL            ENCODER_getInputBuf(int **, int **);
void 			ENCODER_resetInputBuf(void);

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* ENCODER__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
