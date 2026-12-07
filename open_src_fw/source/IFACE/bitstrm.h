/*****************************************************************************
    bitstrm.h - bobris: the decoder input buffer (ALG/ALG_bitstrm.c;
    replaces TI's bitstrm.h).

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.

    One word buffer shared by two streams: [0] the decode stream (data the
    decoder reads) and [1] the input stream (where the media task writes).
    The closed decoders read BITSTRM_Obj directly, so its field order and
    sizes are fixed: start/end of data, current bit, start/end of buffer,
    start of write, write pointer, largest free space, prev/next stream.
 *****************************************************************************/
#ifndef IFACE_BITSTRM_H
#define IFACE_BITSTRM_H

#include <std.h>

typedef Uns BITSTRM_Word;

typedef struct BITSTRM_Obj {
	BITSTRM_Word *			startOfData;	/* first unread word */
	BITSTRM_Word *			endOfData;		/* one past the last data word */
	SmInt					currentBit;
	BITSTRM_Word *			startOfBuffer;
	BITSTRM_Word *			endOfBuffer;
	BITSTRM_Word *			startOfWrite;
	BITSTRM_Word *			writePtr;
	Int						maxFreeSpace;
	struct BITSTRM_Obj *	prev;
	struct BITSTRM_Obj *	next;
} BITSTRM_Obj;

typedef struct BITBUF_Params {
	Int				numberOfBitstreams;
	BITSTRM_Word *	startOfBuffer;
	BITSTRM_Word *	endOfBuffer;
	BITSTRM_Obj *	bitstream;			/* array of numberOfBitstreams */
	Int *			maxFreeSpace;		/* per stream */
} BITBUF_Params;

typedef struct BITBUF_Obj {
	Int				numberOfBitstreams;
	BITSTRM_Obj *	bitstream;
	BITSTRM_Word *	startOfBuffer;
	BITSTRM_Word *	endOfBuffer;
} BITBUF_Obj;

Void			BITBUF_init(BITBUF_Obj *bb, BITBUF_Params const *params);
Void			BITSTRM_reset(BITSTRM_Obj *bs);
Void			BITSTRM_pack(BITSTRM_Obj *bs);
Void			BITSTRM_remove(BITSTRM_Obj *bs, Int numWords);
Void			BITSTRM_add(BITSTRM_Obj *bs, Int numWords);
BITSTRM_Word *	BITSTRM_readPtr(BITSTRM_Obj *bs);
BITSTRM_Word *	BITSTRM_writePtr(BITSTRM_Obj *bs);
Uns				BITSTRM_numDataWords(const BITSTRM_Obj *bs);
Uns				BITSTRM_numWordsFree(const BITSTRM_Obj *bs);

#endif
