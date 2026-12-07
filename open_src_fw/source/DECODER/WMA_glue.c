/*****************************************************************************
    WMA_glue.c - bobris: glue between the firmware and the closed WMA
    decoder library (replaces TI's wma_ti.c and wma_ti_obj0.c).

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.

    How WMA runs:
    - The subcoder task (DECODER__wmatask) calls WMA_task, which has the
      library decode one frame and puts the PCM into the SRAM ring SRAMPP.
    - The coder task calls the decoder object's decode (wmaDecode below),
      which takes one pipe frame out of the ring.
    - The library asks for file bytes through WMAFileCBGetData. The decode
      stream holds the file words [startOfDataFileAdr, endOfDataFileAdr);
      when more are needed, the subcoder wakes the media task, which reads
      the file on from endOfDataFileAdr (DECODER__wmamedia.c), and waits.
      Words below protectFileAdr may be dropped from the stream; the
      library reads a little behind itself, so KEEP words are kept.
    - The library decodes with Huffman tables in RAM, copied from its own
      copies in external memory when it asks (initHuffManRunLevelVLCTable;
      overrides the library's own version of that function).
 *****************************************************************************/
#include <string.h>
#include "../system/sys_hardware.h"
#include "../generic/generic.h"
#include "../codec/codec.h"
#include "../coder/coder.h"
#include "../iface/wmadec.h"
#include "decoder.h"

#ifdef WMA_SUPPORT

#define KEEP			200			/* words kept behind the library's reads */
#define MAX_DROP		2048		/* most words dropped at once */
#define PREFETCH		2048		/* ask for more when this close to the end */
#define PCM_WORDS		4096		/* leftRight: one frame, interleaved */

extern int				leftRight[PCM_WORDS];		/* DECODER__wma.c */
extern SramPP_Obj		SRAMPP;						/* DECODER__wma.c */
extern IDECFXN_Obj		SpecAn;						/* ALG_glue.c */
extern int				seekMode;					/* library: FF/seek in progress */
extern short			g_iValidDataSizeinoutBuffer1, g_iDataGeneratedIntheFrame,
						g_cFrameSampleHalf;			/* library output buffer state */

wmadecode_globals wmadecode = { 0 };

static const long sampleRates[9] = {
	48000L, 44100L, 32000L, 24000L, 22050L, 16000L, 12000L, 11025L, 8000L
};

/*-- the decode stream as file addresses --------------------------------------*/

/* see what is in the decode stream now */
static void importData(void)
{
	Uns n = BITSTRM_numDataWords(Decoder.decodeBitstrm);
	wmadecode.startOfData = (unsigned *)BITSTRM_readPtr(Decoder.decodeBitstrm);
	wmadecode.endOfData = wmadecode.startOfData + n;
	wmadecode.endOfDataFileAdr = wmadecode.startOfDataFileAdr + n;
}

/* drop the stream's words below file address adr */
static void dropTo(unsigned long adr)
{
	Decoder.decodeBitstrm->startOfData += (Uns)(adr - wmadecode.startOfDataFileAdr);
	wmadecode.startOfDataFileAdr = adr;
}

/* raise protectFileAdr to adr (a value that wrapped below zero is ignored) */
static void protect(unsigned long adr)
{
	if((long)adr > 0 && adr > wmadecode.protectFileAdr) wmadecode.protectFileAdr = adr;
}

/* wake the media task and sleep until it has added data */
static void waitForData(void)
{
	BITSTRM_pack(Decoder.decodeBitstrm);
	if(SEM_count(SEM_media) == 0) SEM_post(SEM_media);
	SEM_reset(SEM_subcoder, 0);
	SEM_pend(SEM_subcoder, SYS_FOREVER);
	BITSTRM_pack(Decoder.decodeBitstrm);
	importData();
}

static int stopped(void)
{
	return wmadecode.hasError || wmadecode.abort || wmadecode.isNewFile ||
		   (Coder.flag & (F_CODER_SETIDLE | F_CODER_DEC_EOF_POSTED));
}

/* Make words [adr, adr + minWords) available, dropping old data as needed
 * but preferably keeping [adr, adr + maxWords) in the buffer. */
static tWMAFileStatus loadData(unsigned long adr, unsigned long minWords, unsigned long maxWords)
{
	unsigned long best;

	if(adr < wmadecode.startOfDataFileAdr) return cWMA_NoMoreFrames;	/* already dropped */
	if(adr + PREFETCH >= wmadecode.endOfDataFileAdr)
	{	/* getting close to the end: have the media task read ahead */
		BITSTRM_pack(Decoder.decodeBitstrm);
		if(SEM_count(SEM_media) == 0) SEM_post(SEM_media);
	}
	if(adr + minWords <= wmadecode.endOfDataFileAdr) return cWMA_NoErr;

	/* where the buffer should start so that all of maxWords fits */
	best = adr + maxWords - (unsigned)Decoder.buffer_size;
	if((long)best < 0 || best < wmadecode.protectFileAdr) best = wmadecode.protectFileAdr;

	while(adr + minWords > wmadecode.endOfDataFileAdr)
	{
		unsigned long drop;

		if(stopped()) return cWMA_NoMoreFrames;
		if(best < wmadecode.endOfDataFileAdr)		protect(best);
		else if(adr < wmadecode.endOfDataFileAdr)	protect(adr - KEEP);
		else										protect(wmadecode.endOfDataFileAdr - KEEP);

		drop = wmadecode.protectFileAdr;
		if(drop > wmadecode.endOfDataFileAdr) drop = wmadecode.endOfDataFileAdr;
		if(drop > wmadecode.startOfDataFileAdr + MAX_DROP) drop = wmadecode.startOfDataFileAdr + MAX_DROP;
		if(drop == wmadecode.startOfDataFileAdr)
		{	/* nothing may go: drop KEEP words anyway, or this never ends */
			drop += KEEP;
			wmadecode.protectFileAdr += KEEP;
			if(drop > wmadecode.endOfDataFileAdr) drop = wmadecode.endOfDataFileAdr;
			if(wmadecode.protectFileAdr > wmadecode.endOfDataFileAdr)
				wmadecode.protectFileAdr = wmadecode.endOfDataFileAdr;
		}
		dropTo(drop);
		waitForData();
	}
	return cWMA_NoErr;
}

/*-- called by the library ------------------------------------------------------*/

/* num_bytes of the file from byte offset into *ppData (or a small buffer of
 * ours when *ppData is NULL). Returns num_bytes, or a status on failure. */
tWMA_U32 WMAFileCBGetData(tHWMAFileState hstate, tWMA_U32 offset, tWMA_U32 num_bytes,
						  tStreamData **ppData)
{
	static unsigned	small[12];
	unsigned long	adr = offset >> 1;
	unsigned		words = (unsigned)((num_bytes + 1) >> 1);
	unsigned *		out = (unsigned *)*ppData;

	if(wmadecode.hasError || wmadecode.abort || wmadecode.isNewFile) return cWMA_NoMoreFrames;

	if(adr < wmadecode.startOfDataFileAdr)
	{	/* a jump back: empty the stream and have the media task read from adr */
		wmadecode.startOfDataFileAdr = wmadecode.endOfDataFileAdr = adr;
		BITSTRM_pack(Decoder.decodeBitstrm);
		BITSTRM_remove(Decoder.decodeBitstrm, BITSTRM_numDataWords(Decoder.decodeBitstrm));
		if(Coder.flag & F_CODER_SETIDLE) return cWMA_NoMoreFrames;
		waitForData();
	}

	/* remember how far the library has read; small reads far ahead are
	 * look-ups, not the reading position */
	if(!(adr > wmadecode.maxReadFileAdr + 100 && words <= 10) &&
	   adr + words > wmadecode.maxReadFileAdr)
		wmadecode.maxReadFileAdr = adr + words;

	importData();
	if(out == NULL)
	{
		out = small;
		*ppData = (tStreamData *)out;
	}

	while(words > 0)
	{
		const unsigned *	in;
		unsigned			n;
		tWMAFileStatus		err = loadData(adr, 2, (unsigned long)words + 1);

		if(err != cWMA_NoErr)
		{
			protect(adr - KEEP);
			return err;
		}
		n = (unsigned)(wmadecode.endOfDataFileAdr - adr - 1);	/* one spare for odd offsets */
		if(n > words) n = words;
		in = wmadecode.startOfData + (unsigned)(adr - wmadecode.startOfDataFileAdr);
		if((offset & 1) == 0)
		{
			memmove(out, in, n);
			out += n;
		}
		else
		{	/* odd byte offset: each word straddles two in the file */
			unsigned i;
			for(i = 0; i < n; i++, in++) *out++ = (in[0] << 8) | (in[1] >> 8);
		}
		adr += n;
		words -= n;
	}

	/* an ordinary 128-byte read in normal play: the rest behind can go */
	if(num_bytes == 128 && !seekMode) protect(adr - KEEP);
	return num_bytes;
}

/*-- the subcoder task: one frame -------------------------------------------------*/

void WMA_task(void)
{
	unsigned long drop;

	if(wmadecode.isNewFile)
	{
		tWMAFileStatus err;

		wmadecode.abort = wmadecode.isNewFile = wmadecode.hasError = 0;
		err = WMAFileDecodeInit(&wmadecode.state);
		if(err == cWMA_NoErr) err = WMAFileDecodeInfo(wmadecode.state, &wmadecode.hdr);
		wmadecode.decodeErr = err;
		wmadecode.hasError = (err != cWMA_NoErr);
		wmadecode.isInitialized = 1;
		WMA_TNI_ClearOutBuf();
	}

	if(!wmadecode.hasError)
	{
		wmadecode.decodeErr = WMAFileDecodeData(wmadecode.state);
		if(!wmadecode.isNewFile)
		{	/* keep only a little behind what the frame read */
			unsigned long p = wmadecode.maxReadFileAdr - KEEP;
			if(p > wmadecode.startOfDataFileAdr + MAX_DROP) p = wmadecode.startOfDataFileAdr + MAX_DROP;
			protect(p);
		}
		else wmadecode.decodeErr = cWMA_NoMoreFrames;	/* a new file came in meanwhile */
	}
	else
	{	/* broken file: eat the input 256 words per call */
		unsigned long p;
		importData();
		wmadecode.decodeErr = cWMA_NoMoreFrames;
		p = wmadecode.protectFileAdr + 256;
		if(p > wmadecode.endOfDataFileAdr) p = wmadecode.endOfDataFileAdr;
		wmadecode.protectFileAdr = p;
	}

	if(wmadecode.decodeErr == cWMA_NoErr)
	{
		tWMA_U32 n;
		/* The library can lock up when what is left in its output buffer
		 * plus the new frame overflows it (seen during FF/RW): cap it. */
		if(g_iDataGeneratedIntheFrame - g_cFrameSampleHalf + g_iValidDataSizeinoutBuffer1 > g_cFrameSampleHalf)
			g_iValidDataSizeinoutBuffer1 = g_cFrameSampleHalf * 2 - g_iDataGeneratedIntheFrame;
		n = WMAFileGetPCM(wmadecode.state, (tWMA_I16 *)leftRight, (tWMA_I16 *)leftRight, 2048);
		sramPP_write(&SRAMPP, leftRight, (int)(n << 1));
	}
	else
	{	/* no audio: a frame of silence keeps the output going */
		memset(leftRight, 0, sizeof(leftRight));
		sramPP_write(&SRAMPP, leftRight, wmadecode.hdr.samplesPerFrame << 1);
	}

	drop = wmadecode.protectFileAdr;
	if(drop > wmadecode.endOfDataFileAdr) drop = wmadecode.endOfDataFileAdr;
	dropTo(drop);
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
	if(status->isValid && (unsigned)wmadecode.hdr.sample_rate < 9)
	{
		status->sampleRate	= sampleRates[wmadecode.hdr.sample_rate];
		status->frameLen	= wmadecode.hdr.samplesPerFrame;
		status->frameSize	= (Int)(wmadecode.hdr.packet_size >> 1);	/* words */
		status->bitRate		= wmadecode.hdr.bitrate;
		status->numChannels	= wmadecode.hdr.num_channels;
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

const IDECODE_Fxns WMA_TI_fxns = {
	{ (Void *)&WMA_TI_fxns, NULL, NULL, NULL, NULL, NULL, wmaInit, NULL, NULL },
	wmaGetStatus, NULL, wmaReset, NULL, wmaDecode
};

IDECODE_Obj WMA_TI_obj0 = { &WMA_TI_fxns };
const IDECODE_Params WMA_TI_obj0_params = { sizeof(IDECODE_Params), &SpecAn };
const IALG_MemRec WMA_TI_obj0_memRec[1] = {
	{ sizeof(IDECODE_Obj), 0, IALG_SARAM, IALG_PERSIST, &WMA_TI_obj0 }
};

/*-- Huffman tables in RAM ---------------------------------------------------------
   Names and sizes as the library expects them. The library's copies are in
   external memory, reached by their (far) addresses. */
struct HuffEntry { short left, right; };

#pragma DATA_SECTION(R_hufftbl_runlevel_44sm_qb, "hufframsection1")
#pragma DATA_SECTION(R_hufftbl_runlevel_44ss_qb, "hufframsection1")
struct HuffEntry R_hufftbl_runlevel_44sm_qb[666];
struct HuffEntry R_hufftbl_runlevel_44ss_qb[555];

#pragma DATA_SECTION(R_hufftbl_runlevel_44sm_ob, "hufframsection2")
#pragma DATA_SECTION(R_hufftbl_runlevel_44ss_ob, "hufframsection2")
struct HuffEntry R_hufftbl_runlevel_44sm_ob[1336];
struct HuffEntry R_hufftbl_runlevel_44ss_ob[1072];

#pragma DATA_SECTION(R_hufftbl_runlevel_16sm_ob_leftover, "hufframsection3")
#pragma DATA_SECTION(treeLen, "hufframsection3")
#pragma DATA_SECTION(table1Mono, "hufframsection3")
#pragma DATA_SECTION(SkipLenTableMono, "hufframsection3")
#pragma DATA_SECTION(BSMMap_0, "hufframsection3")
#pragma DATA_SECTION(BSMMap_1, "hufframsection3")
#pragma DATA_SECTION(BSMMap_2, "hufframsection3")
#pragma DATA_SECTION(BSMMap_3, "hufframsection3")
#pragma DATA_SECTION(BSMMap_4, "hufframsection3")
#pragma DATA_SECTION(BSMMap_5, "hufframsection3")
#pragma DATA_SECTION(BSMMap_6, "hufframsection3")
#pragma DATA_SECTION(BSMMap_7, "hufframsection3")
#pragma DATA_SECTION(BSMMap_8, "hufframsection3")
#pragma DATA_SECTION(BSMMap_9, "hufframsection3")
#pragma DATA_SECTION(BSMMap_10, "hufframsection3")
#pragma DATA_SECTION(BSMMap_11, "hufframsection3")
#pragma DATA_SECTION(treeLenDiff, "hufframsection3")
#pragma DATA_SECTION(table1Diff, "hufframsection3")
#pragma DATA_SECTION(SkipLenTableDiff, "hufframsection3")
#pragma DATA_SECTION(BSDMap_0, "hufframsection3")
#pragma DATA_SECTION(BSDMap_1, "hufframsection3")
#pragma DATA_SECTION(BSDMap_2, "hufframsection3")
#pragma DATA_SECTION(BSDMap_3, "hufframsection3")
#pragma DATA_SECTION(BSDMap_4, "hufframsection3")
#pragma DATA_SECTION(BSDMap_5, "hufframsection3")
#pragma DATA_SECTION(BSDMap_6, "hufframsection3")
#pragma DATA_SECTION(BSDMap_7, "hufframsection3")
struct HuffEntry R_hufftbl_runlevel_16sm_ob_leftover[16];
int treeLen[13], table1Mono[64], SkipLenTableMono[64];
int BSMMap_0[41], BSMMap_1[90], BSMMap_2[77], BSMMap_3[85], BSMMap_4[74], BSMMap_5[90];
int BSMMap_6[85], BSMMap_7[90], BSMMap_8[4], BSMMap_9[153], BSMMap_10[26], BSMMap_11[85];
int treeLenDiff[9], table1Diff[16], SkipLenTableDiff[16];
int BSDMap_0[233], BSDMap_1[10], BSDMap_2[181], BSDMap_3[5];
int BSDMap_4[153], BSDMap_5[10], BSDMap_6[137], BSDMap_7[122];

/* the library's pointer tables (aliased to its own in Neuros200.cmd) */
extern int *optiTableMono[13], *optiTableDiff[9];

/* the library's copies, declared as code so the far address is taken */
extern void R_hufftbl_runlevel_44sm_qb_ROM(void), R_hufftbl_runlevel_44ss_qb_ROM(void);
extern void R_hufftbl_runlevel_44sm_ob_ROM(void), R_hufftbl_runlevel_44ss_ob_ROM(void);
extern void R_hufftbl_runlevel_16sm_ob_leftover_ROM(void);
extern void treeLen_ROM(void), table1Mono_ROM(void), SkipLenTableMono_ROM(void);
extern void BSMMap_0_ROM(void), BSMMap_1_ROM(void), BSMMap_2_ROM(void), BSMMap_3_ROM(void);
extern void BSMMap_4_ROM(void), BSMMap_5_ROM(void), BSMMap_6_ROM(void), BSMMap_7_ROM(void);
extern void BSMMap_8_ROM(void), BSMMap_9_ROM(void), BSMMap_10_ROM(void), BSMMap_11_ROM(void);
extern void treeLenDiff_ROM(void), table1Diff_ROM(void), SkipLenTableDiff_ROM(void);
extern void BSDMap_0_ROM(void), BSDMap_1_ROM(void), BSDMap_2_ROM(void), BSDMap_3_ROM(void);
extern void BSDMap_4_ROM(void), BSDMap_5_ROM(void), BSDMap_6_ROM(void), BSDMap_7_ROM(void);

#define COPY(rom, ram)	GEN_rdSRAM((ULONG)(rom), (unsigned short *)(ram), sizeof(ram))

/* set 1 and 2: the 44 kHz tables; set 3: the low-rate decode maps */
void initHuffManRunLevelVLCTable(short set)
{
	if(set == 1)
	{
		COPY(R_hufftbl_runlevel_44sm_qb_ROM, R_hufftbl_runlevel_44sm_qb);
		COPY(R_hufftbl_runlevel_44ss_qb_ROM, R_hufftbl_runlevel_44ss_qb);
	}
	else if(set == 2)
	{
		COPY(R_hufftbl_runlevel_44sm_ob_ROM, R_hufftbl_runlevel_44sm_ob);
		COPY(R_hufftbl_runlevel_44ss_ob_ROM, R_hufftbl_runlevel_44ss_ob);
	}
	else if(set == 3)
	{
		COPY(treeLen_ROM, treeLen);
		COPY(table1Mono_ROM, table1Mono);
		COPY(SkipLenTableMono_ROM, SkipLenTableMono);
		COPY(BSMMap_0_ROM, BSMMap_0);	COPY(BSMMap_1_ROM, BSMMap_1);
		COPY(BSMMap_2_ROM, BSMMap_2);	COPY(BSMMap_3_ROM, BSMMap_3);
		COPY(BSMMap_4_ROM, BSMMap_4);	COPY(BSMMap_5_ROM, BSMMap_5);
		COPY(BSMMap_6_ROM, BSMMap_6);	COPY(BSMMap_7_ROM, BSMMap_7);
		COPY(BSMMap_8_ROM, BSMMap_8);	COPY(BSMMap_9_ROM, BSMMap_9);
		COPY(BSMMap_10_ROM, BSMMap_10);	COPY(BSMMap_11_ROM, BSMMap_11);
		COPY(treeLenDiff_ROM, treeLenDiff);
		COPY(table1Diff_ROM, table1Diff);
		COPY(SkipLenTableDiff_ROM, SkipLenTableDiff);
		COPY(BSDMap_0_ROM, BSDMap_0);	COPY(BSDMap_1_ROM, BSDMap_1);
		COPY(BSDMap_2_ROM, BSDMap_2);	COPY(BSDMap_3_ROM, BSDMap_3);
		COPY(BSDMap_4_ROM, BSDMap_4);	COPY(BSDMap_5_ROM, BSDMap_5);
		COPY(BSDMap_6_ROM, BSDMap_6);	COPY(BSDMap_7_ROM, BSDMap_7);
		COPY(R_hufftbl_runlevel_16sm_ob_leftover_ROM, R_hufftbl_runlevel_16sm_ob_leftover);

		/* map number -> table; 0 and 1 share the first */
		optiTableMono[0] = BSMMap_0;	optiTableMono[1] = BSMMap_0;
		optiTableMono[2] = BSMMap_1;	optiTableMono[3] = BSMMap_2;
		optiTableMono[4] = BSMMap_3;	optiTableMono[5] = BSMMap_4;
		optiTableMono[6] = BSMMap_5;	optiTableMono[7] = BSMMap_6;
		optiTableMono[8] = BSMMap_7;	optiTableMono[9] = BSMMap_8;
		optiTableMono[10] = BSMMap_9;	optiTableMono[11] = BSMMap_10;
		optiTableMono[12] = BSMMap_11;
		optiTableDiff[0] = BSDMap_0;	optiTableDiff[1] = BSDMap_0;
		optiTableDiff[2] = BSDMap_1;	optiTableDiff[3] = BSDMap_2;
		optiTableDiff[4] = BSDMap_3;	optiTableDiff[5] = BSDMap_4;
		optiTableDiff[6] = BSDMap_5;	optiTableDiff[7] = BSDMap_6;
		optiTableDiff[8] = BSDMap_7;
	}
}

#endif /* WMA_SUPPORT */
