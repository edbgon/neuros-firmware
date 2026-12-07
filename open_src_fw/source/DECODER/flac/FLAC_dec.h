/*****************************************************************************
 * FLAC_dec.h -- bobris: small FLAC decoder for the Neuros (TMS320C54x).
 *
 * Written for a 16-bit DSP: input is a stream of 16-bit words with the
 * first byte of the file in the high half (as the Neuros media code reads
 * files), all arithmetic is done in 32 bits with explicit casts, and no
 * byte (char) access is used. The same code builds on a PC for testing.
 *
 * Supports the FLAC "subset": up to 2 channels, block size up to
 * FLAC_MAXBLOCK, 8-24 bits per sample. Output is 16-bit.
 *****************************************************************************/
#ifndef _FLAC_DEC_H
#define _FLAC_DEC_H

#if defined(_TMS320C5XX) || defined(__TMS320C54X__)
typedef unsigned int	fl_u16;
typedef int				fl_s16;
typedef unsigned long	fl_u32;
typedef long			fl_s32;
#else
#include <stdint.h>
typedef uint16_t		fl_u16;
typedef int16_t			fl_s16;
typedef uint32_t		fl_u32;
typedef int32_t			fl_s32;
#endif

#define FLAC_MAXBLOCK	4608		/* largest block size in the FLAC subset */
#define FLAC_MAXCH		2

/* return codes */
#define FLAC_OK			0
#define FLAC_NEED_MORE	1			/* not enough input; call again with more */
#define FLAC_LAST		2			/* metadata: that was the last block */
#define FLAC_ERROR		(-1)		/* bad data at this position */
#define FLAC_UNSUPPORTED (-2)		/* valid FLAC this decoder can't play */

typedef struct
{
	fl_u32	sampleRate;
	fl_u16	channels;
	fl_u16	bps;					/* bits per sample */
	fl_u16	minBlock, maxBlock;
	fl_u32	minFrame, maxFrame;		/* bytes, 0 = unknown */
	fl_u32	totalSamples;			/* per channel, 0 = unknown (36-bit field, low 32 bits) */
	fl_u16	md5[8];					/* MD5 of the decoded audio, as 16-bit words */
} FLAC_Info;

typedef struct
{
	FLAC_Info	info;
	fl_u16		blockSize;			/* of the last decoded frame */
	fl_u32		sampleRate;			/* of the last decoded frame */
	fl_u16		channels;
	fl_u16		bps;
	fl_u32		frameNumber;		/* sample or frame number from the frame header */
	fl_u16		blockingVariable;
	fl_s32		buf[FLAC_MAXCH][FLAC_MAXBLOCK];	/* decoded samples, full precision */
} FLAC_Dec;

/*
 * Byte positions: the input is passed as a word pointer plus the byte index
 * into it (so a frame may start in the low half of a word).
 */

/* Build the CRC and bit-count tables and clear d->info. Call once before use. */
void FLAC_init(FLAC_Dec *d);

/* "fLaC" at byte 0? */
int FLAC_isMarker(const fl_u16 *w, fl_u32 byteOfs, fl_u32 availBytes);

/* One metadata block at byteOfs. STREAMINFO fills d->info. *consume is the
 * size of the whole block (header + body): skip that many bytes. Returns
 * FLAC_OK, FLAC_LAST (no more metadata), FLAC_NEED_MORE or FLAC_ERROR. */
int FLAC_readMeta(FLAC_Dec *d, const fl_u16 *w, fl_u32 byteOfs, fl_u32 availBytes, fl_u32 *consume);

/* Decode one frame starting exactly at byteOfs. On FLAC_OK, *consumed is
 * the frame length in bytes, d->blockSize the number of samples per
 * channel, written to outL/outR as 16 bits (both get the same samples for a
 * mono stream); pass outL = NULL to leave them in d->buf only. The caller's buffer must have
 * at least 4 readable words past availBytes (they are read, not used). */
int FLAC_decodeFrame(FLAC_Dec *d, const fl_u16 *w, fl_u32 byteOfs, fl_u32 availBytes,
					 fl_s16 *outL, fl_s16 *outR, fl_u32 *consumed);

/* Byte offset (>= byteOfs) of the next position that holds a frame header
 * with a valid CRC-8, or availBytes if none. */
fl_u32 FLAC_findSync(FLAC_Dec *d, const fl_u16 *w, fl_u32 byteOfs, fl_u32 availBytes);

#endif
