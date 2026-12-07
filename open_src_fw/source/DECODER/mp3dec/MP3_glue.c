/*****************************************************************************
    MP3_glue.c - bobris: our MP3 decoder (MP3_dec.c) as the firmware's MP3
    decoder object, in place of TI's closed mp3_far.lib (build with MP3=own;
    OPEN_SOURCE_ROADMAP.md step 4).

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.

    The object keeps TI's name (MP3_TI_obj0), so DECODER_config.c and the
    MP3 glue (DECODER__mp3*.c) are unchanged apart from the empty-call case
    below. One decode call gives one granule (576 samples per channel,
    planar) as TI's did: an MPEG-1 frame takes two calls, the input frame
    is taken at the first. The decode stream is word-packed; a frame that
    ends in the middle of a word leaves currentBit = 8, the next call starts
    from that word's low byte.
    Results: DECODE_NO_ERROR with a granule, DECODE_NO_DATA without one
    (more input needed, or a frame used up without output; the glue tells
    the two apart by what was taken).
 *****************************************************************************/
#include <std.h>
#include "../../iface/xdais.h"
#include "MP3_dec.h"

#pragma DATA_SECTION(m3, ".mp3_state")
static M3dec m3;

#pragma CODE_SECTION(mp3Reset, ".mp3_code")
static Void mp3Reset(IDECODE_Handle h)
{
	m3_reset(&m3);
}

#pragma CODE_SECTION(mp3Init, ".mp3_code")
static Int mp3Init(IALG_Handle h, const IALG_MemRec *mem, IALG_Handle parent, const IALG_Params *params)
{
	m3_reset(&m3);
	return 0;
}

#pragma CODE_SECTION(mp3Decode, ".mp3_code")
static Int mp3Decode(IDECODE_Handle h, BITSTRM_Obj *in, Int *out)
{
	Uns		words = BITSTRM_numDataWords(in);
	m3_u32	at = in->currentBit ? 1 : 0, used = 0, avail;
	m3_s16	r;

	if(words == 0) return DECODE_NO_DATA;
	avail = (m3_u32)words * 2 - at;
	r = m3_decode(&m3, (const m3_u16 *)in->startOfData, at, avail, (m3_s16 *)out, &used);
	used += at;
	BITSTRM_remove(in, (Int)(used >> 1));
	in->currentBit = (used & 1) ? 8 : 0;
	return r == M3_OK ? DECODE_NO_ERROR : DECODE_NO_DATA;
}

#pragma CODE_SECTION(mp3GetStatus, ".mp3_code")
static Void mp3GetStatus(IDECODE_Handle h, IDECODE_Status *status)
{
	status->exponentsAvail = NULL;
	status->isValid = m3.rate != 0;
	status->frameLen = 576;
	status->fastFwdLen = 0;
	if(status->isValid)
	{
		status->sampleRate = m3.rate;
		status->bitRate = m3.bitrate;
		status->numChannels = m3.nch;
		status->frameSize = (Int)((m3.frame_bytes + 1) >> 1) + 2;	/* words, and the next header */
	}
}

const IDECODE_Fxns MP3_own_fxns = {
	{ NULL, NULL, NULL, NULL, NULL, NULL, mp3Init, NULL, NULL },
	mp3GetStatus, NULL, mp3Reset, NULL, mp3Decode
};

IDECODE_Obj MP3_TI_obj0 = { &MP3_own_fxns };
IDECODE_Params MP3_TI_obj0_params = { sizeof(IDECODE_Params), NULL };
IALG_MemRec MP3_TI_obj0_memRec[1] = {
	{ sizeof(IDECODE_Obj), 0, IALG_SARAM, IALG_PERSIST, &MP3_TI_obj0 }
};
