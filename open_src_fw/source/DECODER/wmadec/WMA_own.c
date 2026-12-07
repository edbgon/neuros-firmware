/*****************************************************************************
    WMA_own.c - bobris: our WMA decoder (WMA_dec.c) as the firmware's WMA
    decoder, in place of the closed wma_tni library and its glue
    (DECODER/WMA_glue.c). Build with WMA=own.

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.

    How WMA runs (as with the library):
    - The subcoder task (DECODER__wmatask) calls WMA_task, which decodes one
      frame and puts the PCM into the SRAM ring SRAMPP.
    - The coder task calls the decoder object's decode (wmaDecode below),
      which takes one pipe frame out of the ring.
    - The decode stream holds the file words [startOfDataFileAdr,
      endOfDataFileAdr); the media task (DECODER__wmamedia.c) reads the
      file on from endOfDataFileAdr and moves it on. WMA_task takes the
      words the decoder has used off the front. The decoder reads the file
      from its start (it parses the ASF header itself); a seek starts it
      again at a packet.
    - FF/RW: DECODER__wmatask sets seekMode and the byte to go to
      (g_ErrorRetryPos), as it did for the library.
 *****************************************************************************/
#include <string.h>
#include "../../system/sys_hardware.h"
#include "../../generic/generic.h"
#include "../../codec/codec.h"
#include "../../coder/coder.h"
#include "../../iface/wmadec.h"
#include "../decoder.h"
#include "WMA_dec.h"

#ifdef WMA_SUPPORT

extern SramPP_Obj		SRAMPP;						/* DECODER__wma.c */
extern IDECFXN_Obj		SpecAn;						/* ALG_glue.c */

#pragma DATA_SECTION(wd, ".wma_state")
static WMAdec			wd;

wmadecode_globals wmadecode;
int				seekMode;			/* DECODER__wma.c: 1 FF, -1 RW, 0 play */
unsigned long	g_ErrorRetryPos;	/* where FF/RW go (file byte); where play is */

static int		skipByte;			/* the stream's first byte is not wanted */

static const long sampleRates[9] = {
	48000L, 44100L, 32000L, 24000L, 22050L, 16000L, 12000L, 11025L, 8000L
};

/* the stream as it is now */
static Uns importData(void)
{
	Uns n;
	BITSTRM_pack(Decoder.decodeBitstrm);
	n = BITSTRM_numDataWords(Decoder.decodeBitstrm);
	wmadecode.startOfData = (unsigned *)BITSTRM_readPtr(Decoder.decodeBitstrm);
	wmadecode.endOfData = wmadecode.startOfData + n;
	return n;
}

/* take n words off the front of the stream */
static void dropWords(Uns n)
{
	BITSTRM_remove(Decoder.decodeBitstrm, (Int)n);
	wmadecode.startOfDataFileAdr += n;
}

/* empty the stream; the media task reads on from file word adr */
static void restartAt(unsigned long adr)
{
	BITSTRM_pack(Decoder.decodeBitstrm);
	BITSTRM_remove(Decoder.decodeBitstrm, BITSTRM_numDataWords(Decoder.decodeBitstrm));
	wmadecode.startOfDataFileAdr = wmadecode.endOfDataFileAdr = adr;
}

static int stopped(void)
{
	return wmadecode.abort || wmadecode.isNewFile ||
		   (Coder.flag & (F_CODER_SETIDLE | F_CODER_DEC_EOF_POSTED));
}

/* wake the media task and sleep until it has added data */
static void waitForData(void)
{
	BITSTRM_pack(Decoder.decodeBitstrm);
	if(SEM_count(SEM_media) == 0) SEM_post(SEM_media);
	SEM_reset(SEM_subcoder, 0);
	SEM_pend(SEM_subcoder, SYS_FOREVER);
}

/* the header is read: the status for the firmware */
static void takeHeader(void)
{
	int i;
	wmadecode.hdr.version = wd.version;
	wmadecode.hdr.sample_rate = 1;
	for(i = 0; i < 9; i++) if(sampleRates[i] == wd.rate) wmadecode.hdr.sample_rate = i;
	wmadecode.hdr.num_channels = wd.nch;
	wmadecode.hdr.duration = wd.duration_ms;
	wmadecode.hdr.packet_size = wd.packet_size;
	wmadecode.hdr.first_packet_offset = wd.data_start;
	wmadecode.hdr.has_DRM = 0;
	wmadecode.hdr.bitrate = wd.bitrate;
	wmadecode.hdr.samplesPerFrame = wd.frame_len;
	wmadecode.isInitialized = 1;
}

/* a frame of silence keeps the output going */
static void silence(void)
{
	int n = wmadecode.isInitialized ? wd.frame_len : 2048;
	memset(wd.coefs, 0, 2 * n);
	sramPP_write(&SRAMPP, (int *)wd.coefs, 2 * n);
}

/* FF/RW: go to the packet at or before file byte g_ErrorRetryPos */
static void seek(void)
{
	unsigned long pos = g_ErrorRetryPos, pk;
	seekMode = 0;
	if(!wmadecode.isInitialized || wd.packet_size == 0) return;
	if((long)pos < (long)wd.data_start) pos = wd.data_start;
	pk = (pos - wd.data_start) / wd.packet_size;
	if(wd.packets && pk >= wd.packets) pk = wd.packets - 1;
	pos = wd.data_start + pk * wd.packet_size;
	g_ErrorRetryPos = pos;
	wma_seek(&wd, pos);
	restartAt(pos >> 1);
	skipByte = (int)(pos & 1);
}

/*-- the subcoder task: one frame -------------------------------------------------*/

void WMA_task(void)
{
	if(wmadecode.isNewFile)
	{
		wmadecode.abort = wmadecode.isNewFile = wmadecode.hasError = 0;
		wmadecode.isInitialized = 0;
		wmadecode.decodeErr = cWMA_NoErr;
		wma_reset(&wd);
		skipByte = 0;
		seekMode = 0;
	}
	if(seekMode) seek();

	for(;;)
	{
		Uns		n = importData();
		wm_u32	used = 0, avail;
		wm_s16	r;

		if(wmadecode.hasError)
		{	/* broken file: eat the input, play silence */
			dropWords(n);
			silence();
			return;
		}

		if(n == 0) r = WMA_NODATA;
		else
		{
			avail = (wm_u32)n * 2 - skipByte;
			r = wma_decode(&wd, (const wm_u16 *)wmadecode.startOfData, (wm_u32)skipByte, avail,
						   (wm_s16 *)wd.coefs, &used);
			used += skipByte;
			dropWords((Uns)(used >> 1));
			skipByte = (int)(used & 1);
		}
		if(!wmadecode.isInitialized && wd.data_start && wd.frame_len) takeHeader();

		if(r == WMA_OK)
		{
			wmadecode.decodeErr = cWMA_NoErr;
			g_ErrorRetryPos = wd.pkt_start;
			sramPP_write(&SRAMPP, (int *)wd.coefs, 2 * wd.frame_len);
			return;
		}
		if(r == WMA_NODATA)
		{
			if(stopped())
			{
				wmadecode.decodeErr = cWMA_NoMoreFrames;
				silence();
				return;
			}
			waitForData();
			continue;
		}
		/* the end, or not a file we play */
		wmadecode.decodeErr = cWMA_NoMoreFrames;
		if(r != WMA_END) wmadecode.hasError = 1;
		silence();
		return;
	}
}

/*-- the decoder object ------------------------------------------------------------*/

static Void wmaReset(IDECODE_Handle h)
{
	wmadecode.abort = 1;
	wmadecode.isComplete = wmadecode.isInitialized = wmadecode.hasError = 0;
	wmadecode.errorOffset = 0;
	wmadecode.isNewFile = 1;
	wmadecode.protectFileAdr = wmadecode.startOfDataFileAdr = 0;
	wmadecode.endOfDataFileAdr = wmadecode.maxReadFileAdr = 0;
}

static Int wmaInit(IALG_Handle h, const IALG_MemRec *mem, IALG_Handle parent, const IALG_Params *params)
{
	wmaReset((IDECODE_Handle)h);
	return 0;
}

/* one pipe frame out of the SRAM ring; wake the subcoder when there is room */
static Int wmaDecode(IDECODE_Handle h, BITSTRM_Obj *in, Int *out)
{
	if(!sramPP_isReadable(&SRAMPP)) return DECODE_NO_DATA;
	sramPP_read(&SRAMPP, out, WMA_PIPE_FRAMELEN);
	if(sramPP_isWritable(&SRAMPP) && SEM_count(SEM_subcoder) == 0) SEM_post(SEM_subcoder);
	return DECODE_NO_ERROR;
}

static Void wmaGetStatus(IDECODE_Handle h, IDECODE_Status *status)
{
	status->exponentsAvail = NULL;
	status->isValid = wmadecode.isInitialized && wmadecode.decodeErr == cWMA_NoErr;
	if(status->isValid)
	{
		status->sampleRate	= wd.rate;
		status->frameLen	= wd.frame_len;
		status->frameSize	= (Int)(wd.packet_size >> 1);	/* words */
		status->bitRate		= wd.bitrate;
		status->numChannels	= wd.nch;
	}
	else
	{	/* defaults until the header is read */
		status->frameLen	= 2048;
		status->sampleRate	= 44100L;
		status->bitRate		= 128000L;
		status->numChannels	= 2;
		status->frameSize	= 100;
	}
}

const IDECODE_Fxns WMA_own_fxns = {
	{ (Void *)&WMA_own_fxns, NULL, NULL, NULL, NULL, NULL, wmaInit, NULL, NULL },
	wmaGetStatus, NULL, wmaReset, NULL, wmaDecode
};

IDECODE_Obj WMA_TI_obj0 = { &WMA_own_fxns };
const IDECODE_Params WMA_TI_obj0_params = { sizeof(IDECODE_Params), &SpecAn };
const IALG_MemRec WMA_TI_obj0_memRec[1] = {
	{ sizeof(IDECODE_Obj), 0, IALG_SARAM, IALG_PERSIST, &WMA_TI_obj0 }
};

#endif /* WMA_SUPPORT */
