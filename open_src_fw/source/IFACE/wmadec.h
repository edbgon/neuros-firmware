/*****************************************************************************
    wmadec.h - bobris: the closed WMA decoder library and our glue to it
    (DECODER/WMA_glue.c; replaces TI's wma_ti.h, wmadrm_ti.h, wmaudio.h,
    wma_dec_emb_ti5410.h and the headers they pulled in).

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.

    The library (LIBs/wma_tni_abr_ndrm_far_rel.l54) parses the ASF file and
    decodes; it asks for file bytes through WMAFileCBGetData and decodes
    with Huffman tables it expects in RAM (copied from its own ROM copies
    by initHuffManRunLevelVLCTable). Its structures are fixed by the
    library: enums and shorts are one word, longs two words, aligned.
    Addresses in the file are counted in 16-bit words here.
 *****************************************************************************/
#ifndef IFACE_WMADEC_H
#define IFACE_WMADEC_H

#include "xdais.h"

/*-- library types ------------------------------------------------------------*/
typedef unsigned long	tWMA_U32;
typedef short			tWMA_U16;
typedef short			tWMA_I16;
typedef unsigned short	tStreamData;		/* one 16-bit word */
typedef void *			tHWMAFileState;

typedef enum {								/* results; library order */
	cWMA_NoErr, cWMA_Failed, cWMA_BadArgument, cWMA_BadAsfHeader,
	cWMA_BadPacketHeader, cWMA_BrokenFrame, cWMA_NoMoreFrames,
	cWMA_BadSamplingRate, cWMA_BadNumberOfChannels, cWMA_BadVersionNumber,
	cWMA_BadWeightingMode, cWMA_BadPacketization, cWMA_BadBitRate,
	cWMA_PacketLost, cWMA_BadDRMType, cWMA_DRMFailed, cWMA_DRMUnsupported,
	cWMA_DemoExpired, cWMA_BadState, cWMA_Internal
} tWMAFileStatus;

typedef struct {							/* from WMAFileDecodeInfo */
	int			version;
	int			sample_rate;				/* index: 48000, 44100, 32000, 24000,
											   22050, 16000, 12000, 11025, 8000 */
	int			num_channels;
	tWMA_U32	duration;
	tWMA_U32	packet_size;				/* bytes */
	tWMA_U32	first_packet_offset;		/* bytes */
	tWMA_U32	last_packet_offset;
	tWMA_U32	has_DRM;
	tWMA_U32	bitrate;
	tWMA_U16	samplesPerFrame;
} tWMAFileHeader;

typedef struct {							/* licence data (DRM: not supported) */
	unsigned char *	pPMID;
	tWMA_U32		cbPMID;
} tWMAFileLicParams;

tWMAFileStatus	WMAFileDecodeInit(tHWMAFileState *phstate);
tWMAFileStatus	WMAFileDecodeInfo(tHWMAFileState hstate, tWMAFileHeader *hdr);
tWMAFileStatus	WMAFileDecodeData(tHWMAFileState hstate);		/* one frame */
tWMA_U32		WMAFileGetPCM(tHWMAFileState hstate, tWMA_I16 *ch0, tWMA_I16 *ch1,
							  tWMA_U32 maxSamples);			/* interleaved if ch0 == ch1 */
void			WMA_TNI_ClearOutBuf(void);
/* ours, called by the library: num_bytes of the file from byte offset */
tWMA_U32		WMAFileCBGetData(tHWMAFileState hstate, tWMA_U32 offset, tWMA_U32 num_bytes,
								 tStreamData **ppData);

/*-- glue state ----------------------------------------------------------------
   The decode stream holds file words [startOfDataFileAdr, endOfDataFileAdr);
   the media task reads the file on from endOfDataFileAdr (DECODER__wmamedia.c).
   Words below protectFileAdr may be dropped. DECODER__wma*.c read some of
   these fields, so the order stays as it was. */
#define WMAMediaIDMaxNumBytes	20

typedef struct {
	int				isInitialized;			/* header read */
	unsigned long	startOfDataFileAdr;
	unsigned long	endOfDataFileAdr;
	unsigned long	protectFileAdr;
	unsigned long	maxReadFileAdr;			/* farthest word the library read */
	unsigned long	errorOffset;			/* (unused) */
	unsigned *		startOfData;			/* the stream's data, in memory */
	unsigned *		endOfData;
	unsigned long	startOfFrtDataPack;		/* (unused) */
	int				isComplete;				/* (unused) */
	int				isNewFile;
	int				hasError;
	int				abort;
	tWMAFileStatus	decodeErr;
	Uns				restorePriKey;			/* (unused) */
	tHWMAFileState	state;
	tWMAFileHeader	hdr;
	tWMAFileLicParams lic_params;			/* (unused) */
	unsigned int	mediaID[WMAMediaIDMaxNumBytes];	/* (unused) */
} wmadecode_globals;

extern wmadecode_globals wmadecode;

/* the first audio packet, in words from the start of the file */
#define FIRST_PACKET_OFFSET		((wmadecode.hdr.first_packet_offset >> 1) - 1)

extern IDECODE_Obj		WMA_TI_obj0;		/* the decoder object (DECODER_config.c) */
void					WMA_task(void);		/* decode one frame into the SRAM ring */

#endif
