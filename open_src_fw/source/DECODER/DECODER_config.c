/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module initializes the decoder interface.
///
/// <B>REVISION</B>
/// @li 11/05/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/28/2004 M.GAO	<br>
///		Initialize mediaInit handle to be NULL.
/// @li 02/11/2004 M.GAO	<br>
///		Allocte generic buffer where decoder pipe gets allocated in to prevent
///		memory fragmentation when switching tracks.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../system/sys_assert.h"
#include "../codec/codec.h"
#include "../coder/coder.h"
#include "decoder.h"
#include "../generic/generic.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
static void _xDAIS_init( void );
static void _wavConfig(void);
static void _mp3Config(void);
static void _wmaConfig(void);
static void _oggConfig(void);
static void _flacConfig(void);

/*-- STATIC DATA ------------------------------------------------------------*/
#pragma DATA_SECTION(_decPipeBuf, 	"decoder_global")
// Allocte decoder pipe buffer separately to prevent memory fragmentation
// due to track changes among different formated music.
#define _DEC_PIPE_BUF_LEN			((576+2)*4)
static int * _decPipeBuf;

/*-- GLOBAL DATA ------------------------------------------------------------*/
#pragma DATA_SECTION(Decoder, 		"idata_resident")
///
/// Decoder globals.
/// Note that this global will be used by PCM SWIs, it has to be resident
/// all the time.
st_DECODER Decoder;

#pragma DATA_SECTION(Decode, 		"decoder_global")
#pragma DATA_SECTION(Decode_memRec, "decoder_global")
#pragma DATA_SECTION(Decode_params, "decoder_global")
/* These globals can be unioned with that of the encoder. */
IDECODE_Obj * 		Decode;
IALG_MemRec * 		Decode_memRec;
IDECODE_Params * 	Decode_params;
                               

#pragma DATA_SECTION(Bitbuf_params, "decoder_global")
BITBUF_Params Bitbuf_params;

extern Uns mp3BitstreamData[];
extern Uns wavBitstreamData[];

#ifdef WMA_SUPPORT
extern void WMA_task(void);
extern Uns wmaBitstreamData[];
extern IDECODE_Obj WMA_TI_obj0;
extern IDECODE_Params WMA_TI_obj0_params;
extern IALG_MemRec WMA_TI_obj0_memRec[];
extern SramPP_Obj SRAMPP;
#endif

#ifdef WAV_SUPPORT
extern unsigned long wvReadPtr;
extern unsigned long wvEndOfReadPtr;
extern unsigned short wvSilence;
#endif

extern Uns mp3BitstreamData[];

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(DECODER_config, ".decoder_code")
///
/// Function configures the decoder module.
///
/// @param eType
///			Decoder type.
///
BOOL DECODER_config( DEC_TYPE eType )
{
	Decoder.type = eType;
	
	Coder.subcoder  = DECODER__nullsubcoder;
	Coder.cache 	= DECODER_cache;
	Coder.cacheInit	= DECODER_cacheInit;
	Coder.mediaInit = NULL;
	
	_decPipeBuf = (int*)malloc(_DEC_PIPE_BUF_LEN);
	if(NULL == _decPipeBuf) SYS_die(SYS_DECODER_CONFIG);
	
	switch(eType)
	{
		#ifdef WAV_SUPPORT
		case DECWAV:	_wavConfig();		break;
		#endif // WAV_SUPPORT
	 	case DECMP3:  	_mp3Config(); 		break;
		#ifdef WMA_SUPPORT
	 	case DECWMA:	_wmaConfig();		break;
		#endif // WMA_SUPPORT
		#ifdef OGG_SUPPORT
		case DECOGG:	_oggConfig();		break;			
		#endif //OGG_SUPPORT
		#ifdef FLAC_SUPPORT
		case DECFLAC:	_flacConfig();		break;
		#endif
	}
   
   	/* Reset the decoder pipe. */
   	PIPE_reset(&Decoder.pipe);
   
   	/* Clear decoder file flag. */
   	Decoder.flag = 0;
	
	return TRUE;
}


#pragma CODE_SECTION(DECODER_releaseObj, ".decoder_code")
///
/// Function releases all decoder allocated objects.
///
void DECODER_releaseObj(void)
{
	//PIPE_delete(&Decoder.pipe);
	if(_decPipeBuf) free(_decPipeBuf);
	_decPipeBuf = NULL;
	
	#ifdef WMA_SUPPORT
	if(AF_WMA == Audio.format) sramPP_delete(&SRAMPP);
	#endif
	#ifdef FLAC_SUPPORT
	if(AF_FLAC == Audio.format && flacRingAddr) GEN_free(flacRingAddr);	// (not zeroed at boot)
	flacRingAddr = 0L;
	#endif
}


#pragma CODE_SECTION(_xDAIS_init, ".decoder_code")
static void _xDAIS_init( void )
{
	Decoder.decode		= Decode;  	
  	Decoder.decrypt		= &Decrypt;
  	
  	/* This should be the input bitstream buffer size. */
  	//Decoder.buffer_size =  INPUT_BUFFER_SIZE;
		
  	if (Decoder.decrypt) 
  	{     	
  			#if 0
    	Bitbuf_params.numberOfBitstreams = 3;    	
    	BITBUF_init(&Decoder.bitbuf, &Bitbuf_params);
    	Decoder.inputBitstrm		= &Decoder.bitbuf.bitstream[2];
   		Decoder.decryptBitstrm	= &Decoder.bitbuf.bitstream[1];
    	Decoder.decodeBitstrm	= &Decoder.bitbuf.bitstream[0];
    		#endif
  	}
  	else 
  	{	   
	   	BITBUF_init(&Decoder.bitbuf, &Bitbuf_params);	   
    	Decoder.inputBitstrm		= &Decoder.bitbuf.bitstream[1];
    	Decoder.decryptBitstrm	= 0;
    	Decoder.decodeBitstrm	= &Decoder.bitbuf.bitstream[0];
  	}
  	
  	SCRYPT_algInit(&Decrypt, Decrypt_memRec, NULL, &Decrypt_params);
  	DECODE_algInit(Decode, Decode_memRec, NULL, Decode_params);
	DECODE_reset(Decoder.decode);
}

#ifdef WAV_SUPPORT
#pragma CODE_SECTION(_wavConfig, ".wav_code")
// Function configs WAV decoder.
static void _wavConfig(void)
{
	Coder.coder						= DECODER__wav;
	Coder.media						= DECODER__wavmedia;	 		
	Coder.init						= DECODER__wavfirst;
	/* Create pipes. */
	if( PIPE_init(&Decoder.pipe, WAV_PIPE_FRAMELEN, 4, 
					_decPipeBuf, _DEC_PIPE_BUF_LEN) == 0 ) 
	 	SYS_die(SYS_DECODER_CONFIG_WAV);

	Decoder.data 					= &wavBitstreamData[0];
	Decoder.buffer_size 			=  WAV_INPUT_BUFFER_SIZE;
	Bitbuf_params.numberOfBitstreams= 2;
	Bitbuf_params.startOfBuffer 	= &Decoder.data[0];
	Bitbuf_params.endOfBuffer 		= &Decoder.data[WAV_INPUT_BUFFER_SIZE];

	Bitbuf_params.bitstream 		= 0;
	Bitbuf_params.maxFreeSpace 		= 0;
	 			
	BITBUF_init(&Decoder.bitbuf, &Bitbuf_params);	   
   	Decoder.inputBitstrm		= &Decoder.bitbuf.bitstream[1];
   	Decoder.decryptBitstrm		= 0;
   	Decoder.decodeBitstrm		= &Decoder.bitbuf.bitstream[0];	
   	
   	wvReadPtr      = 0L;	
   	wvEndOfReadPtr = 0L;
   	wvSilence	   = 0;
}
#endif

#pragma CODE_SECTION(_mp3Config, ".mp3_code")
// Function configs MP3 decoder.
static void _mp3Config(void)
{
	Coder.coder						= DECODER__mp3;
	Coder.media						= DECODER__mp3media;
	Coder.init						= DECODER__mp3first;
	 		
	Decoder.data 					= &mp3BitstreamData[0];
	Decoder.buffer_size 			=  INPUT_BUFFER_SIZE;
	Bitbuf_params.numberOfBitstreams= 2;
	Bitbuf_params.startOfBuffer 	= &Decoder.data[0];
	Bitbuf_params.endOfBuffer 		= &Decoder.data[INPUT_BUFFER_SIZE];

	Bitbuf_params.bitstream 		= 0;
	Bitbuf_params.maxFreeSpace 		= 0;

	/* Create pipes. */
	if( PIPE_init(&Decoder.pipe, MP3_PIPE_FRAMELEN, 2, 
					_decPipeBuf, _DEC_PIPE_BUF_LEN) == 0 ) 
	 	SYS_die(SYS_DECODER_CONFIG_MP3);
	 		
	Decode			= &MP3_TI_obj0;	 		
	Decode_memRec	= MP3_TI_obj0_memRec;			
	Decode_params 	= &MP3_TI_obj0_params;                               
			
	_xDAIS_init();
	
	mp3ReadPtr      = 0;
	mp3EndOfReadPtr = 0;
	mp3Silence      = 0;
	mp3FrameIdx     = 0;
}

#ifdef WMA_SUPPORT
#pragma CODE_SECTION(_wmaConfig, ".wma_code")
// Function configs WMA decoder.
static void _wmaConfig(void)
{
	Coder.coder						= DECODER__wma;
	Coder.subcoder					= DECODER__wmatask;
	Coder.media						= DECODER__wmamedia;	 		
	Coder.init						= DECODER__wmafirst;
	Coder.subcoderInit				= DECODER__wmainit;

	Decoder.data 					= &wmaBitstreamData[0];
	Decoder.buffer_size 			=  WMA_INPUT_BUFFER_SIZE;
	Bitbuf_params.numberOfBitstreams= 2;
	Bitbuf_params.startOfBuffer 	= &Decoder.data[0];
	Bitbuf_params.endOfBuffer 		= &Decoder.data[WMA_INPUT_BUFFER_SIZE];

	Bitbuf_params.bitstream 		= 0;
	Bitbuf_params.maxFreeSpace 		= 0;
			
	if( PIPE_init(&Decoder.pipe, WMA_PIPE_FRAMELEN, 2, 
					_decPipeBuf, _DEC_PIPE_BUF_LEN) == 0 ) 
		SYS_die(SYS_DECODER_CONFIG_WMA);
	 		
	if (sramPP_init(&SRAMPP, 4096) == FALSE ) 
		SYS_die(SYS_DECODER_CONFIG_WMA2);
	 		
	Decode			= &WMA_TI_obj0;
	Decode_memRec	= WMA_TI_obj0_memRec;
	Decode_params 	= &WMA_TI_obj0_params;
			
	_xDAIS_init();
}
#endif

#ifdef OGG_SUPPORT
#pragma CODE_SECTION(_oggConfig, ".ogg_code")
// Function configs OGG decoder.
static void _oggConfig(void)
{
	Coder.coder						= DECODER__ogg;
	Coder.media						= DECODER__oggmedia;	 		
	Coder.init						= DECODER__oggfirst;

	/* Create pipes. */
	if( PIPE_init(&Decoder.pipe, OGG_PIPE_FRAMELEN, 32, 
					_decPipeBuf, _DEC_PIPE_BUF_LEN) == 0 ) 
	 	SYS_die(SYS_DECODER_CONFIG_OGG);
}
#endif


#ifdef FLAC_SUPPORT
extern Uns flacBitstreamData[];
// bobris: decoded FLAC audio waits in an SRAM ring of pipe frames, so the
// PCM side keeps playing while the subcoder task decodes a long frame.
#pragma DATA_SECTION(flacRingAddr, "decoder_global")
#pragma DATA_SECTION(flacRingN,    "decoder_global")
unsigned long	flacRingAddr;
unsigned short	flacRingN;			/* frames in the ring, a power of 2 */
#pragma CODE_SECTION(_flacConfig, ".flac_code")
// bobris: FLAC decoder (DECODER__flac.c).
static void _flacConfig(void)
{
	Coder.coder						= DECODER__flac;
	Coder.subcoder					= DECODER__flacsub;
	Coder.subcoderInit				= NULL;
	Coder.media						= DECODER__flacmedia;
	Coder.init						= DECODER__flacfirst;

	// As large as the SRAM heap allows (16 frames = 209 ms at 44.1 kHz).
	for(flacRingN = 16; flacRingN >= 2; flacRingN >>= 1)
		if((flacRingAddr = GEN_malloc(flacRingN * FLAC_PIPE_FRAMELEN)) != 0L) break;
	if(0L == flacRingAddr) SYS_die(SYS_DECODER_CONFIG);

	if( PIPE_init(&Decoder.pipe, FLAC_PIPE_FRAMELEN, 2, 
					_decPipeBuf, _DEC_PIPE_BUF_LEN) == 0 ) 
	 	SYS_die(SYS_DECODER_CONFIG);

	Decoder.data 					= &flacBitstreamData[0];
	Decoder.buffer_size 			=  FLAC_INPUT_BUFFER_SIZE;
	Bitbuf_params.numberOfBitstreams= 2;
	Bitbuf_params.startOfBuffer 	= &Decoder.data[0];
	Bitbuf_params.endOfBuffer 		= &Decoder.data[FLAC_INPUT_BUFFER_SIZE];
	Bitbuf_params.bitstream 		= 0;
	Bitbuf_params.maxFreeSpace 		= 0;
	BITBUF_init(&Decoder.bitbuf, &Bitbuf_params);
   	Decoder.inputBitstrm		= &Decoder.bitbuf.bitstream[1];
   	Decoder.decryptBitstrm		= 0;
   	Decoder.decodeBitstrm		= &Decoder.bitbuf.bitstream[0];
   	DECODER_flacInit();
}
#endif

#pragma CODE_SECTION(DECODER__nullsubcoder, ".decoder_code")
BOOL DECODER__nullsubcoder( void ){return TRUE;}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
