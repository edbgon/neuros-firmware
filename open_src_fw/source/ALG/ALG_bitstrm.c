/*****************************************************************************
    ALG_bitstrm.c - bobris: the shared bitstream buffer between the media
    task (which reads the file) and the decoders. Replaces bitstrm.obj from
    TI's utils_far.lib.

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.

    The firmware uses one buffer with two streams (DECODER_config.c):
      bitstream[1]  input: the media task writes at writePtr, then add()s;
      bitstream[0]  decode: the decoder reads from startOfData to endOfData
                    and remove()s (the closed MP3 decoder moves startOfData
                    itself).
    Buffer layout, low to high addresses:
      [decode: unread data][gap][input: written data][input: free space]
    pack(decode) first takes over the input's finished (add()ed) data, then
    moves all unread data down to the start of the buffer; pack(input)
    moves the written data down to the end of the decode data.
    Whenever the decode data ends where the input's written data begins,
    the written data becomes decode data. A task only packs its own stream
    (the media and decoder tasks run separately), so a pack only moves the
    data that stream owns; it runs with task switching held off.
    startOfBuffer/endOfBuffer of a stream are kept equal to
    startOfData/endOfData, as the interface defines them.
 *****************************************************************************/
#include <std.h>
#include <tsk.h>
#include <string.h>
#include "../iface/bitstrm.h"

#define OBJ_WORDS	((sizeof(BITSTRM_Obj) + sizeof(BITSTRM_Word) - 1) / sizeof(BITSTRM_Word))

static BITSTRM_Word *	bufStart = NULL;	// the buffer of the last BITBUF_init
static BITSTRM_Word *	bufEnd = NULL;

#pragma CODE_SECTION(syncLegacy, ".saram0_3_resident")
static void syncLegacy(BITSTRM_Obj * bs)
{
	bs->startOfBuffer = bs->startOfData;
	bs->endOfBuffer = bs->endOfData;
}

// Give the input's written data to the decode stream if the two touch.
#pragma CODE_SECTION(transfer, ".saram0_3_resident")
static void transfer(BITSTRM_Obj * dec, BITSTRM_Obj * in)
{
	if(dec->endOfData == in->startOfWrite)
	{
		BITSTRM_Word * w = in->writePtr;
		dec->endOfData = w;
		in->startOfWrite = w;
		syncLegacy(dec);
	}
}

#pragma CODE_SECTION(BITBUF_init, ".saram0_3_resident")
Void BITBUF_init(BITBUF_Obj * bb, BITBUF_Params const * params)
{
	Int n = params->numberOfBitstreams, i;
	BITSTRM_Word * start = params->startOfBuffer;
	BITSTRM_Word * end = params->endOfBuffer;
	BITSTRM_Obj * bs = params->bitstream;

	if(bs == NULL)
	{	// keep the stream objects at the end of the buffer
		end -= n * OBJ_WORDS;
		bs = (BITSTRM_Obj *)end;
	}
	bb->numberOfBitstreams = n;
	bb->bitstream = bs;
	bb->startOfBuffer = bufStart = start;
	bb->endOfBuffer = bufEnd = end;

	for(i = 0; i < n; i++)
	{
		bs[i].startOfData = bs[i].endOfData = start;
		bs[i].currentBit = 0;
		bs[i].startOfWrite = bs[i].writePtr = start;
		bs[i].maxFreeSpace = params->maxFreeSpace ? params->maxFreeSpace[i] : 0;
		bs[i].prev = i > 0 ? &bs[i - 1] : NULL;
		bs[i].next = i < n - 1 ? &bs[i + 1] : NULL;
		syncLegacy(&bs[i]);
	}
}

#pragma CODE_SECTION(BITSTRM_pack, ".saram0_3_resident")
Void BITSTRM_pack(BITSTRM_Obj * bs)
{
	TSK_disable();
	if(bs->prev == NULL)
	{
		// decode stream: first take over the input's finished data (it
		// still touches ours here), then move it all down to the start of
		// the buffer. Moving first would leave a gap and the decoder would
		// not see data the media task has already added (FLAC relies on
		// seeing all of it, e.g. to flush on a jump). A write the media
		// task has not add()ed yet lies above writePtr and is not touched.
		Uns n;
		if(bs->next) transfer(bs, bs->next);
		n = (Uns)(bs->endOfData - bs->startOfData);
		if(bs->startOfData != bufStart)
		{
			if(n) memmove(bufStart, bs->startOfData, n);
			bs->startOfData = bufStart;
			bs->endOfData = bufStart + n;
		}
		syncLegacy(bs);
		if(bs->next) transfer(bs, bs->next);
	}
	else
	{
		// input stream: written data down to the end of the decode data
		BITSTRM_Obj * dec = bs->prev;
		Uns n = (Uns)(bs->writePtr - bs->startOfWrite);
		if(bs->startOfWrite != dec->endOfData)
		{
			if(n) memmove(dec->endOfData, bs->startOfWrite, n);
			bs->startOfWrite = dec->endOfData;
			bs->writePtr = dec->endOfData + n;
		}
		transfer(dec, bs);
	}
	TSK_enable();
}

#pragma CODE_SECTION(BITSTRM_reset, ".saram0_3_resident")
Void BITSTRM_reset(BITSTRM_Obj * bs)
{
	TSK_disable();
	if(bs->prev == NULL)
	{	// drop the unread data (keeps it touching the input's data)
		bs->startOfData = bs->endOfData;
		bs->currentBit = 0;
		syncLegacy(bs);
	}
	else
		bs->writePtr = bs->startOfWrite;	// drop the written data
	TSK_enable();
}

#pragma CODE_SECTION(BITSTRM_remove, ".saram0_3_resident")
Void BITSTRM_remove(BITSTRM_Obj * bs, Int numWords)
{
	bs->startOfData += numWords;
	bs->startOfBuffer = bs->startOfData;
}

#pragma CODE_SECTION(BITSTRM_add, ".saram0_3_resident")
Void BITSTRM_add(BITSTRM_Obj * bs, Int numDataWords)
{
	bs->writePtr += numDataWords;
}

#pragma CODE_SECTION(BITSTRM_readPtr, ".saram0_3_resident")
BITSTRM_Word * BITSTRM_readPtr(BITSTRM_Obj * bs)
{
	return bs->startOfData;
}

#pragma CODE_SECTION(BITSTRM_writePtr, ".saram0_3_resident")
BITSTRM_Word * BITSTRM_writePtr(BITSTRM_Obj * bs)
{
	return bs->writePtr;
}

#pragma CODE_SECTION(BITSTRM_numDataWords, ".saram0_3_resident")
Uns BITSTRM_numDataWords(const BITSTRM_Obj * bs)
{
	return (Uns)(bs->endOfData - bs->startOfData);
}

#pragma CODE_SECTION(BITSTRM_numWordsFree, ".saram0_3_resident")
Uns BITSTRM_numWordsFree(const BITSTRM_Obj * bs)
{
	return bs->next == NULL ? (Uns)(bufEnd - bs->writePtr) : 0;
}
