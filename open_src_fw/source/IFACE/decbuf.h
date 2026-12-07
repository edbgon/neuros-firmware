/*****************************************************************************
    decbuf.h - bobris: decoder input buffer sizes, in words (replaces the
    size part of TI's dectask.h).

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
 *****************************************************************************/
#ifndef IFACE_DECBUF_H
#define IFACE_DECBUF_H

#define MAX_INPUT_FRAME_SIZE		0x0800		/* largest MP3 frame kept whole */
#define INPUT_BUFFER_SIZE			(MAX_INPUT_FRAME_SIZE + 0x2C00)		/* + read-ahead */
#define WAV_INPUT_BUFFER_SIZE		(INPUT_BUFFER_SIZE + 0x2000)
#define WMA_MAX_INPUT_FRAME_SIZE	0x0600
#ifdef WMA_OWN		/* our decoder: in IDATA, where the closed library's tables were */
#define WMA_INPUT_BUFFER_SIZE		0x0800
#else
#define WMA_INPUT_BUFFER_SIZE		(WMA_MAX_INPUT_FRAME_SIZE + 0x0C00)
#endif

#endif
