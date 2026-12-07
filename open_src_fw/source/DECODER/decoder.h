/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// Decoder module C header file.
///
/// <B>REVISION</B>
/// @li 11/05/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/27/2004 M.GAO	<br>
///		Added decoder cache depth support function prototype.
/// @li 03/04/2004 M.GAO	<br>
///		Removed decoder EOF flag controls.
///
#ifndef DECODER__H
#define DECODER__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"
#include "../iface/decbuf.h"
#include "../iface/xdais.h"
#include <pip.h>
// bobris: own interface headers (iface/) replace TI's tistd/
#include "../pipe/pipe.h"
#ifdef OGG_SUPPORT
#include "vorbis/OGGV_ogg.h"
#endif

/*-- SHARED DEFINITIONS -----------------------------------------------------*/

///
/// Threshold to minize the media reading frequency.
#define READ_THRESHOLD		0x400

#ifdef WMA_SUPPORT
#define READ_THRESHOLD_WMA	128
#endif

#ifdef WAV_SUPPORT
#define READ_THRESHOLD_WAV  0x100
#endif
#ifdef FLAC_SUPPORT
#define READ_THRESHOLD_FLAC		0x100
#define FLAC_INPUT_BUFFER_SIZE	9216	/* words; holds a whole frame (bobris) */
#endif

///
/// Decoder type definition.
typedef enum 
{
	DECMP3,
	DECWMA,
	DECWAV,
	DECOGG,
	DECFLAC,
	Invalid_Decoder_Type
} DEC_TYPE;

///
/// Decoder warning structure.
typedef struct
{
  	int buf[15]; ///< warning messge buffer.
} st_WARNING;


///
/// Decoder control structure definition.
typedef struct 
{	
	PIPE_Obj		pipe;			///< Decoder output pipe.
	DEC_TYPE		type;			///< Decoder type specifier.
  	BITBUF_Obj 		bitbuf; 		///< Decoder bitstream buffer object.
  	BITSTRM_Obj *	inputBitstrm;	///< Decoder input bitstream pointer (media side).
  	BITSTRM_Obj *	decryptBitstrm;	///< Decoder decrypt bitstream pointer.
  	BITSTRM_Obj *	decodeBitstrm;	///< Decoder input bitstream pointer (decoder side).
  	ISCRYPT_Obj *	decrypt;        ///< Bitstream decryption object pointer.
  	IDECODE_Obj *	decode;         ///< Decoder object pointer.
  	ISPECAN_Obj *	specan;         ///< Spectrum analyzer object pointer. 
  	IDECODE_Status 	status;       	///< Current decoder status.
	Uns * 			data;			///< Bitstream data buffer.
	st_WARNING		warn;			///< Decoder warning message structure.
  	int 			buffer_size;	///< Decoder buffer size.
	UINT16			flag;			///< Decoder control flag.
	UINT16			averageWordRate;///< Average word rate.
	ULONG			firstPacketOffset;///< First data packet offset.
	#ifdef OGG_SUPPORT  	
  	ogg_sync_state   *oy;
	#endif
} st_DECODER;

// Decoder flag bit definitions.
#define DEC_PIPE_READNEXT_PENDING 	0x0001
#define DEC_FFWD					0x0002
#define DEC_FRWD					0x0004
//#define DEC_EOF					0x0008
//#define DEC_EOF_POSTED			0x0010
#define DEC_MEDIASEEK				0x0020

#define DECODER_ffwd()				{Decoder.flag |= DEC_FFWD;}
#define DECODER_frwd()				{Decoder.flag |= DEC_FRWD;}

/*-- GLOBAL DATA OBJECT REFERENCE -------------------------------------------*/
extern ISCRYPT_Obj				Decrypt;
extern const ISCRYPT_Params		Decrypt_params;
extern const IALG_MemRec		Decrypt_memRec[];

extern IDECODE_Obj 				MP3_TI_obj0;
extern IALG_MemRec 				MP3_TI_obj0_memRec[];
extern IDECODE_Params 			MP3_TI_obj0_params;


extern st_DECODER 				Decoder;

extern unsigned long 			mp3EndOfReadPtr;
extern unsigned long 			mp3ReadPtr;
extern unsigned short 			mp3Silence;
extern unsigned long  			mp3FrameIdx;
extern unsigned long  			mp3FastFwdLen;

// Reference the following globals from GUI.
extern unsigned long			wvReadPtr;
extern unsigned long			sync_pos;
extern unsigned long			flacReadPtr;
#include "../iface/wmadec.h"
extern wmadecode_globals 		wmadecode;
#define DECODER_mp3fptr(x)		(GEN_getIgbl(&mp3ReadPtr, (void*)x, 2))
#define DECODER_wavfptr(x)		(GEN_getIgbl(&wvReadPtr, (void*)x, 2))
#define DECODER_oggfptr(x)		(GEN_getIgbl(&sync_pos, (void*)x, 2))
#define DECODER_wmafptr(x)		(GEN_getIgbl(&wmadecode.startOfDataFileAdr, (void*)x, 2))
#define DECODER_flacfptr(x)		(GEN_getIgbl(&flacReadPtr, (void*)x, 2))

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/

short 			DECODER__mp3findSync(st_DECODER *, short);
BOOL 			DECODER__mp3first(void);
USHORT 			DECODER__mp3media(void);
BOOL			DECODER__mp3(void);
void 			DECODER_resetMp3MileStone(void);

BOOL 			DECODER__wavfirst(void);
USHORT 			DECODER__wavmedia(void);
BOOL			DECODER__wav(void);

BOOL 			DECODER__wmainit(void);
BOOL 			DECODER__wmafirst(void);
USHORT 			DECODER__wmamedia(void);
BOOL			DECODER__wma(void);
BOOL			DECODER__wmatask(void);

BOOL 			DECODER__oggfirst(void);
USHORT 			DECODER__oggmedia(void);
BOOL			DECODER__ogg(void);
void			DECODER_flacInit(void);
BOOL 			DECODER__flacfirst(void);
USHORT 			DECODER__flacmedia(void);
BOOL			DECODER__flac(void);
BOOL			DECODER__flacsub(void);
extern unsigned long	flacRingAddr;
extern unsigned short	flacRingN;

int * 			DECODER_main(void);
void			DECODER_cache(void);
BOOL 			DECODER_config(DEC_TYPE);
void			DECODER_releaseObj(void);
BOOL 			DECODER_cacheInit(void);
void 			DECODER_cacheDepthReset(unsigned short);
unsigned short 	DECODER_getData(int *, unsigned long, unsigned short);
void 			DECODER_stop(void);

BOOL			DECODER__nullsubcoder(void);
/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* DECODER__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
