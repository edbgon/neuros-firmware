/*****************************************************************************
    mp3enc.h - bobris: data shared with the closed MP3 encoder library
    (replaces TI's paencode.h and mmdrv.h).

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.

    The encoder reads PCM through EncoderInputBitstream (eib), writes MP3
    words through EncoderOutputBitstream (eob) and keeps its state and
    output buffer in EncoderSideInfo (Encoder.encode). The library reads
    these structures directly, so field order and sizes are fixed.
 *****************************************************************************/
#ifndef IFACE_MP3ENC_H
#define IFACE_MP3ENC_H

#define OUTPUT_BUFFER_SIZE		1200		/* words of MP3 output in EncoderSideInfo */
#define MAX_PACKET				420			/* largest output packet, words */
#define MMDRV_NUM_TXBUF_SAMPLES	64

typedef volatile struct EncoderSideInfoTag {
	int		nested;
	int		posted;
	int		initialized;
	int		pipeAllocated;
	int		play;
	int		flush_len;
	int		test;
	int		data_start;			/* first unsent output word */
	int		data_len;			/* output words waiting */
	int		data_new;
	int		req_pending;
	int		record_file_open;
	int		record_file_closed;
	int		close_record_file;
	struct {
		int		avail;
		int		sample_rate;
		long	bit_rate;
		int		frame_size;
		int		no_of_channels;
	} bsi;						/* stream parameters */
	struct {
		int		buf[15];
	} warn;
	int		src_in_buf_size;
	int		decode_out_buf_size;
	int		fastfwd_chunk_size;
	int		tx_buf_size;
	int		quality;
	short	data[OUTPUT_BUFFER_SIZE];
} EncoderSideInfo;

typedef volatile struct EncoderInputBitstreamTag {
	void *			inputWord;			/* PCM in */
	unsigned short	numberOfInputWords;
	unsigned short	numberOfChannels;
	int				consumedInput;
} EncoderInputBitstream;

typedef volatile struct EncoderOutputBitstreamTag {
	void *			outputWord;			/* MP3 out */
	unsigned short	wordsProduced;
	int				isErrorFree;
} EncoderOutputBitstream;

#endif
