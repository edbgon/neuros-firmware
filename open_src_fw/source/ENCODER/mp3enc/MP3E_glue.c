/*****************************************************************************
    MP3E_glue.c - bobris: our MP3 encoder (MP3E_enc.c) as the recorder's
    MP3 encoder, in place of the closed mpr_far.lib. Build with MPR=own.

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.

    The recorder (ENCODER__mp3.c, unchanged) calls PAProcessInit once and
    then PAProcess for each pipe frame: 576 samples of the left channel and
    576 of the right (44.1 kHz). The bitrate is the index in
    bsi.bit_rate: 64, 96, 128 or 160 kbit/s. Every second call puts out an
    MP3 frame (at most ME_MAXFRAME words, below MAX_PACKET).
 *****************************************************************************/
#include "../../system/sys_hardware.h"
#include "../../iface/mp3enc.h"
#include "MP3E_enc.h"

#pragma DATA_SECTION(me, ".mp3e_state")
static MP3enc me;

static const me_u16 rates[4] = { 64, 96, 128, 160 };

void PAProcessInit(EncoderSideInfo *e)
{
	long i = e->bsi.bit_rate;
	me_init(&me, rates[i >= 0 && i < 4 ? (int)i : 2]);
	e->initialized = 1;
}

void PAProcess(EncoderInputBitstream *in, EncoderOutputBitstream *out)
{
	out->wordsProduced = me_granule(&me, (const me_s16 *)in->inputWord, (me_u16 *)out->outputWord);
	out->isErrorFree = 1;
	in->consumedInput = 1;
}
