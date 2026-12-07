/*****************************************************************************
 * DECODER__flac.c -- bobris: FLAC decoder plug-in (see flac/FLAC_dec.c).
 *
 * File positions are in 16-bit words like the other decoders; a FLAC frame
 * can start in the low byte of a word, kept in flacByteOfs. The decoder
 * input buffer holds at least one whole frame.
 *
 * Decoding a 4096-sample frame takes longer than the decoder pipe lasts, so
 * (as for WMA) the subcoder task (priority 6) decodes into a ring of pipe
 * frames in SRAM (left half, right half; FLAC_PIPE_FRAMELEN words each) and
 * the coder task (priority 7) only copies ring frames into the pipe.
 * Counters: flacRingWr is advanced only by the subcoder, flacRingRd only by
 * the coder; both are reset only with task switching disabled.
 *****************************************************************************/
#include "../system/sys_hardware.h"
#include "../message/message.h"
#include "../codec/codec.h"
#include "../coder/coder.h"
#include "../audio/audio.h"
#include "decoder.h"
#include "flac/FLAC_dec.h"
#include "../system/sys_led.h"
#include "../generic/generic.h"

/* bobris: diagnostic lights for the first player tests (FLAC_DIAG).
** HiSi LED on = waiting for input data; keypad LED toggles per decoded frame. */
#ifndef FLAC_DIAG
#define FLAC_DIAG	0		/* 1: TEST=flacdiag ./build.py */
#endif
#if FLAC_DIAG
static unsigned short flacDiagToggle;
#define DIAG_WAIT()		SYS_onOffLEDs(HISI_LED, LED_ON)
#define DIAG_FRAME()	{ SYS_onOffLEDs(HISI_LED, LED_OFF); flacDiagToggle ^= 1; \
						  SYS_onOffLEDs(KBD_LED, flacDiagToggle ? LED_ON : LED_OFF); }
#else
#define DIAG_WAIT()
#define DIAG_FRAME()
#endif

#ifdef FLAC_SUPPORT

#define HALF			(FLAC_PIPE_FRAMELEN/2)

#pragma DATA_SECTION(flacBitstreamData, "flac_bitstream_data")
Uns flacBitstreamData[FLAC_INPUT_BUFFER_SIZE + 8];	/* +8: the decoder reads a few words ahead */

#pragma DATA_SECTION(flacDec, "flac_dec_data")
FLAC_Dec flacDec;

unsigned long	flacReadPtr;		/* file word of the first unconsumed word */
unsigned long	flacEndOfReadPtr;	/* next file word the media task reads */
static unsigned long	flacStartPtr;		/* first audio frame (word) */
static unsigned long	flacFastFwdLen;		/* words per FF/RW step (~5 s) */
static unsigned long	flacSamplePos;		/* samples played (per channel) */
static unsigned short	flacByteOfs;		/* 0/1: byte within the first word */
static unsigned short	flacSeekGen;		/* bumped when the read position jumps */
static unsigned short	flacState;			/* 0 marker, 1 metadata, 2 audio, 3/4 unplayable */
static unsigned short	flacNeedSync;		/* search for a frame header first */
static unsigned short	flacTimeSync;		/* take the time from the next frame header */
static unsigned short	flacPcmLeft;		/* samples left in the decoded block */
static unsigned short	flacPcmPos;
static unsigned short	flacFill;			/* samples already in the pipe frame */
static unsigned short	flacShiftDown, flacShiftUp;
static unsigned short	flacRingWr, flacRingRd;	/* frames written / read (mod 65536) */
static unsigned short	flacDecDone;		/* subcoder: last frame is in the ring */
static unsigned short	flacFileEof;		/* media: whole file read */
static unsigned long	flacPlayPos;		/* samples sent to the pipe (playtime) */

#define RING_COUNT()	((unsigned short)(flacRingWr - flacRingRd))
#define RING_ADDR(n)	(flacRingAddr + (unsigned long)((n) & (flacRingN - 1)) * FLAC_PIPE_FRAMELEN)
#define INPUT_DONE()	(flacFileEof || (Coder.flag & F_CODER_DEC_EOF))

#pragma CODE_SECTION(DECODER_flacInit, ".flac_code")
/// Called from the decoder configuration.
void DECODER_flacInit(void)
{
	FLAC_init(&flacDec);
	flacReadPtr = flacEndOfReadPtr = flacStartPtr = 0L;
	flacFastFwdLen = 0L;
	flacSamplePos = 0L;
	flacByteOfs = flacSeekGen = flacState = 0;
	flacNeedSync = flacTimeSync = 0;
	flacPcmLeft = flacPcmPos = flacFill = 0;
	flacShiftDown = flacShiftUp = 0;
	flacRingWr = flacRingRd = 0;
	flacDecDone = flacFileEof = 0;
	flacPlayPos = 0L;
}

#pragma CODE_SECTION(_flacConsume, ".flac_code")
// Drop n bytes from the decoder input. Past the buffered data the read
// position simply moves on (skipping a large metadata block).
static void _flacConsume(unsigned long n)
{
	unsigned long	total = (unsigned long)flacByteOfs + n;
	unsigned long	words = total >> 1;
	unsigned short	avail = BITSTRM_numDataWords(Decoder.decodeBitstrm);

	flacByteOfs = (unsigned short)(total & 1);
	if(words <= (unsigned long)avail)
	{
		if(words) BITSTRM_remove(Decoder.decodeBitstrm, (unsigned short)words);
		flacReadPtr += words;
	}
	else
	{
		if(avail) BITSTRM_remove(Decoder.decodeBitstrm, avail);
		flacReadPtr += words;
		flacEndOfReadPtr = flacReadPtr;
		flacSeekGen++;
	}
}

#pragma CODE_SECTION(_flacJump, ".flac_code")
static void _flacJump(unsigned long word)
{
	unsigned short avail;
	BITSTRM_pack(Decoder.decodeBitstrm);
	avail = BITSTRM_numDataWords(Decoder.decodeBitstrm);
	if(avail) BITSTRM_remove(Decoder.decodeBitstrm, avail);
	flacReadPtr = flacEndOfReadPtr = word;
	flacByteOfs = 0;
	flacPcmLeft = 0;
	flacFill = 0;
	flacNeedSync = 1;
	flacTimeSync = 1;
	flacFileEof = 0;
	flacSeekGen++;
}

#pragma CODE_SECTION(DECODER__flacmedia, ".flac_code")
///
/// Media task: fill the decoder input.
///
USHORT DECODER__flacmedia(void)
{
	USHORT	free;
	USHORT	dataLen = 0;

	BITSTRM_pack(Decoder.inputBitstrm);
	free = BITSTRM_numWordsFree(Decoder.inputBitstrm);
	if(free > READ_THRESHOLD_FLAC)
	{
		unsigned short	gen = flacSeekGen;
		unsigned long	ptr = flacEndOfReadPtr;
		USHORT *		pDst = (USHORT *)BITSTRM_writePtr(Decoder.inputBitstrm);

		// Don't read at the end of the file: that sets F_CODER_DEC_EOF,
		// which ends the track as soon as the pipe is empty, while the
		// ring still holds audio. The coder ends the track itself.
		if(ptr >= Audio.file.size) { flacFileEof = 1; return 0; }
		Audio.fptr = ptr;
		dataLen = DECODER_getData((int *)pDst, ptr, free);
		// A seek while reading makes this data stale.
		if(gen == flacSeekGen)
		{
			flacEndOfReadPtr = ptr + dataLen;
			Audio.fptr = flacEndOfReadPtr;
			BITSTRM_add(Decoder.inputBitstrm, dataLen);
		}
		else dataLen = 0;
	}
	return dataLen;
}

#pragma CODE_SECTION(DECODER__flacfirst, ".flac_code")
///
/// Coder init: "fLaC" and the metadata blocks. TRUE once audio starts.
///
BOOL DECODER__flacfirst(void)
{
	for(;;)
	{
		const fl_u16 *	p;
		fl_u32			avail, consume;
		int				r;

		BITSTRM_pack(Decoder.decodeBitstrm);
		p = (const fl_u16 *)BITSTRM_readPtr(Decoder.decodeBitstrm);
		avail = (fl_u32)BITSTRM_numDataWords(Decoder.decodeBitstrm) * 2;

		if(flacState == 0)
		{
			if(avail < 4 + (fl_u32)flacByteOfs) { if(INPUT_DONE()) break; return FALSE; }
			if(!FLAC_isMarker(p, flacByteOfs, avail)) break;
			_flacConsume(4);
			flacState = 1;
			continue;
		}
		if(flacState != 1) return FALSE;

		r = FLAC_readMeta(&flacDec, p, flacByteOfs, avail, &consume);
		if(r == FLAC_NEED_MORE && INPUT_DONE()) break;
		if(r == FLAC_NEED_MORE) return FALSE;
		if(r != FLAC_OK && r != FLAC_LAST) break;
		_flacConsume(consume);
		if(r == FLAC_LAST)
		{
			FLAC_Info *		f = &flacDec.info;
			unsigned long	secs, wordsPerSec;

			if(f->sampleRate < 8000L || f->sampleRate > 48000L || f->channels == 0) break;
			flacState = 2;
			flacStartPtr = flacReadPtr;
			Decoder.firstPacketOffset = flacReadPtr;
			flacNeedSync = 1;
			flacTimeSync = 1;

			secs = f->totalSamples / f->sampleRate;
			if(secs == 0) secs = 1;
			wordsPerSec = (Audio.file.size > flacStartPtr) ? (Audio.file.size - flacStartPtr) / secs : 0;
			if(f->totalSamples == 0 || wordsPerSec == 0) wordsPerSec = 56000L;	/* ~900 kbps */
			flacFastFwdLen = 5L * wordsPerSec;
			Decoder.averageWordRate = (wordsPerSec > 65535L) ? 65535 : (UINT16)wordsPerSec;

			Decoder.status.numChannels = f->channels;
			Decoder.status.sampleRate  = f->sampleRate;
			Decoder.status.bitRate     = wordsPerSec * 16L;
			Decoder.status.isValid     = TRUE;
			if(f->bps >= 16) { flacShiftDown = f->bps - 16; flacShiftUp = 0; }
			else             { flacShiftDown = 0; flacShiftUp = 16 - f->bps; }

			PCM_samplerateChanged();
			Pcm.sampleRate = Decoder.status.sampleRate;
			if(Audio.offset) Decoder.flag |= DEC_MEDIASEEK;
			return TRUE;
		}
	}
	// Not FLAC, or a kind this decoder can't play: finish starting up like
	// any track and let DECODER__flac end it at once (the normal end-of-track
	// path), without decoding anything.
	flacState = 3;
	Decoder.status.numChannels = 2;
	Decoder.status.sampleRate  = 44100L;
	Decoder.status.bitRate     = 0;
	Decoder.status.isValid     = TRUE;
	// The PCM side still runs: give it a valid rate (it kept the last one).
	PCM_samplerateChanged();
	Pcm.sampleRate = 44100L;
	return TRUE;
}

#pragma CODE_SECTION(_flacNextBlock, ".flac_code")
// Decode the next frame into flacDec.buf. 1 = block ready, 0 = need more
// input, -1 = end of track.
static int _flacNextBlock(void)
{
	int tries;

	for(tries = 0; tries < 64; tries++)
	{
		const fl_u16 *	p;
		fl_u32			avail, used;
		unsigned short	words;
		int				r;

		BITSTRM_pack(Decoder.decodeBitstrm);
		p = (const fl_u16 *)BITSTRM_readPtr(Decoder.decodeBitstrm);
		words = BITSTRM_numDataWords(Decoder.decodeBitstrm);
		avail = (fl_u32)words * 2;

		if(flacNeedSync)
		{
			fl_u32 s = FLAC_findSync(&flacDec, p, flacByteOfs, avail);
			if(s >= avail)
			{
				if(INPUT_DONE()) return -1;
				if(avail > 64) _flacConsume(avail - 32 - flacByteOfs);	// keep a tail: a header may straddle
				return 0;
			}
			_flacConsume(s - flacByteOfs);
			flacNeedSync = 0;
			continue;
		}

		// Only try a frame once the whole of it must be here (the largest
		// frame size is in STREAMINFO). Decoding a frame that then runs out of
		// data costs nearly as much as decoding it; retrying that every few
		// ms while the media task refills took all the CPU (full freeze).
		if(!INPUT_DONE())
		{
			// bobris: the media task only adds data when more than
			// READ_THRESHOLD_FLAC words are free, so waiting for more than
			// that leaves room for never comes true (stuck at 0:00). With no
			// largest frame size in STREAMINFO (0, as recorders that can't
			// seek back write it), use the largest frame the stream can
			// have: verbatim, one extra bit for a side channel, plus headers.
			fl_u32 need = flacDec.info.maxFrame;
			fl_u32 cap  = (fl_u32)(FLAC_INPUT_BUFFER_SIZE - READ_THRESHOLD_FLAC - 32) * 2;
			if(need == 0)
			{
				fl_u32 blk = flacDec.info.maxBlock ? flacDec.info.maxBlock : 4608;
				need = (blk * flacDec.info.channels * (flacDec.info.bps + 1) + 7) / 8 + 32;
			}
			if(need + 64 > cap) need = cap;
			else need += 64;
			if(avail < need + flacByteOfs) { DIAG_WAIT(); return 0; }
		}

		r = FLAC_decodeFrame(&flacDec, p, flacByteOfs, avail, NULL, NULL, &used);
		if(r == FLAC_OK)
		{
			_flacConsume(used);
			if(flacTimeSync)
			{
				flacSamplePos = flacDec.blockingVariable ? flacDec.frameNumber :
								flacDec.frameNumber * (unsigned long)flacDec.info.maxBlock;
				flacTimeSync = 0;
				flacPlayPos = flacSamplePos;	// the ring is empty after a jump
			}
			flacSamplePos += flacDec.blockSize;
			flacPcmLeft = flacDec.blockSize;
			flacPcmPos = 0;
			DIAG_FRAME();
			return 1;
		}
		if(r == FLAC_NEED_MORE)
		{
			if(INPUT_DONE()) return -1;
			if(words < FLAC_INPUT_BUFFER_SIZE - 16) { DIAG_WAIT(); return 0; }
			// A frame larger than the whole buffer: skip it.
		}
		if(r == FLAC_UNSUPPORTED) return -1;
		_flacConsume(1);
		flacNeedSync = 1;
	}
	return 0;
}

#pragma CODE_SECTION(_flacCopyOut, ".flac_code")
// Move decoded 16-bit samples (packed into flacDec.buf) into the ring.
static void _flacCopyOut(void)
{
	USHORT *	L = (USHORT *)flacDec.buf[0];
	USHORT *	R = (flacDec.channels > 1) ? (USHORT *)flacDec.buf[1] : L;

	while(flacPcmLeft && RING_COUNT() < flacRingN)
	{
		unsigned long	a = RING_ADDR(flacRingWr) + flacFill;
		unsigned short	n = HALF - flacFill;

		if(n > flacPcmLeft) n = flacPcmLeft;
		GEN_wrSRAM(a, L + flacPcmPos, n);
		GEN_wrSRAM(a + HALF, R + flacPcmPos, n);
		flacFill += n;
		flacPcmPos += n;
		flacPcmLeft -= n;
		if(flacFill == HALF)
		{
			flacFill = 0;
			flacRingWr++;
		}
	}
}

#pragma CODE_SECTION(_flacPack16, ".flac_code")
// Convert the decoded block to 16 bits in place (word i of a channel holds
// sample i; it is written after sample i/2, the 32 bits it overlaps, was read).
static void _flacPack16(void)
{
	unsigned short	c, i, n = flacDec.blockSize;

	for(c = 0; c < flacDec.channels && c < 2; c++)
	{
		const fl_s32 *	src = flacDec.buf[c];
		fl_s16 *		dst = (fl_s16 *)flacDec.buf[c];

		if(flacShiftUp == 0 && flacShiftDown == 0)
			for(i = 0; i < n; i++) dst[i] = (fl_s16)src[i];
		else if(flacShiftUp)
			for(i = 0; i < n; i++) dst[i] = (fl_s16)(src[i] << flacShiftUp);
		else
			for(i = 0; i < n; i++) dst[i] = (fl_s16)(src[i] >> flacShiftDown);
	}
}

#pragma CODE_SECTION(DECODER__flacsub, ".flac_code")
///
/// Subcoder task: decode frames into the SRAM ring until it is full or the
/// input runs dry. Posted by the coder.
///
BOOL DECODER__flacsub(void)
{
	unsigned short	guard;

	if(flacState != 2) return TRUE;

	for(guard = 0; guard < 4; guard++)
	{
		int r;

		if(Decoder.flag & (DEC_FFWD|DEC_FRWD|DEC_MEDIASEEK))
		{
			unsigned long target;
			if(Decoder.flag & DEC_MEDIASEEK) target = Audio.offset;
			else if(Decoder.flag & DEC_FFWD) target = flacReadPtr + flacFastFwdLen;
			else target = (flacReadPtr > flacStartPtr + flacFastFwdLen) ? flacReadPtr - flacFastFwdLen : flacStartPtr;
			if(target < flacStartPtr) target = flacStartPtr;
			TSK_disable();
			Decoder.flag &= ~(DEC_FFWD|DEC_FRWD|DEC_MEDIASEEK);
			_flacJump(target);
			flacRingWr = flacRingRd = 0;
			flacDecDone = 0;
			TSK_enable();
			if(SEM_count(SEM_media) < 2) SEM_post(SEM_media);
			return TRUE;
		}
		if(flacPcmLeft)
		{
			_flacCopyOut();
			if(flacPcmLeft) return TRUE;		// ring full
			continue;
		}
		if(flacDecDone) return TRUE;

		r = _flacNextBlock();
		if(r == 0)
		{
			if(SEM_count(SEM_media) < 2) SEM_post(SEM_media);
			return TRUE;
		}
		if(r < 0)
		{
			// End: pad the partial frame with silence and commit it.
			if(flacFill && RING_COUNT() < flacRingN)
			{
				unsigned short	i;
				unsigned long	a = RING_ADDR(flacRingWr);
				USHORT *		z = (USHORT *)flacDec.buf[0];
				for(i = 0; i < HALF - flacFill; i++) z[i] = 0;
				GEN_wrSRAM(a + flacFill, z, HALF - flacFill);
				GEN_wrSRAM(a + HALF + flacFill, z, HALF - flacFill);
				flacFill = 0;
				flacRingWr++;
			}
			flacDecDone = 1;
			if(SEM_count(SEM_coder) == 0) SEM_post(SEM_coder);
			return TRUE;
		}
		_flacPack16();
		// Start playing as soon as the first frame is decoded.
		if(SEM_count(SEM_coder) == 0) SEM_post(SEM_coder);
	}
	return TRUE;
}

#pragma CODE_SECTION(DECODER__flac, ".flac_code")
///
/// Coder: copy ring frames into the pipe; keep the subcoder decoding.
///
BOOL DECODER__flac(void)
{
	PIPE_Obj *	pipe = &Decoder.pipe;
	ULONG		t;

	if(flacState != 2)
	{
		// Unplayable: end the track the normal way (empty pipe + EOF).
		if(!(Coder.flag & F_CODER_DEC_EOF)) DECODER_stop();
		return TRUE;
	}

	// A seek is pending: the subcoder empties the ring and jumps.
	if(Decoder.flag & (DEC_FFWD|DEC_FRWD|DEC_MEDIASEEK))
	{
		if(SEM_count(SEM_subcoder) == 0) SEM_post(SEM_subcoder);
		return TRUE;
	}

	while(PIPE_writeFrameNum(pipe) && RING_COUNT())
	{
		GEN_rdSRAM(RING_ADDR(flacRingRd), (USHORT *)pipe->WrFrame.Frame, FLAC_PIPE_FRAMELEN);
		flacRingRd++;
		flacPlayPos += HALF;
		PIPE_writeNext(pipe);
	}

	if(flacDecDone)
	{
		// All decoded: once the ring is empty, let the pipe run out.
		if(RING_COUNT() == 0 && !(Coder.flag & F_CODER_DEC_EOF)) DECODER_stop();
	}
	else if(RING_COUNT() < flacRingN)
	{
		if(SEM_count(SEM_subcoder) == 0) SEM_post(SEM_subcoder);
	}

	t = flacPlayPos / Decoder.status.sampleRate;
	if(Audio.playtime != t)
	{
		Audio.playtime = t;
		mMSG_send(sysMsgQ, SYS_MSG_ID, SAUDIOTIME_UPDT, DONTCARE, 0);
	}
	// FALSE: post the media task (it reads only when there is room). The
	// decode bitstream is not touched here: the subcoder may be using it.
	return flacFileEof ? TRUE : FALSE;
}

#endif /* FLAC_SUPPORT */
