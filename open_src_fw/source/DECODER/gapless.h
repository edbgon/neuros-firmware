/*****************************************************************************
 * gapless.h -- bobris: gapless playback between Ogg tracks.
 *
 * The state lives in on-chip IDATA because the UI task (which owns the play
 * queue, in external SRAM data) and the media/coder tasks (which see on-chip
 * RAM at the same addresses) both use it. The UI copies the next track's
 * File into it; the Ogg demux switches files at the end of the current one
 * and the decoder switches streams at the new stream's first packet, without
 * stopping the audio.
 *
 *   IDLE      -> REQUESTED  media: < 64 KB left, sends SGAPLESSNEXT
 *   REQUESTED -> ARMED      UI: next track is Ogg, File copied (else NONE)
 *   ARMED     -> SWITCHED   media: whole file read, Audio.file = next
 *   SWITCHED  -> BOSQUEUED  media: new stream's BOS page accepted
 *   BOSQUEUED -> HEADERS    coder: BOS packet, Vorbis re-initialised
 *   HEADERS   -> IDLE       coder: decoder ready, sends SGAPLESSTRACK
 *
 * OGGV_first sets IDLE at every normal track start.
 *****************************************************************************/
#ifndef _GAPLESS_H
#define _GAPLESS_H

#include "../fat/fat.h"

#define GAP_IDLE		0
#define GAP_REQUESTED	1
#define GAP_ARMED		2
#define GAP_SWITCHED	3
#define GAP_BOSQUEUED	4
#define GAP_HEADERS		5
#define GAP_NONE		6	/* no gapless successor for this track */

#define GAP_REQUEST_WORDS	32768UL	/* ask for the next track 64 KB before the end */

typedef struct
{
	File			file;		/* next track's file, copied by the UI */
	unsigned long	duration;	/* its duration in seconds */
	unsigned short	state;
} st_GAPLESS;

extern st_GAPLESS Gapless;

void GAPLESS_arm(File * file, unsigned long duration);	/* UI task */
void GAPLESS_none(void);								/* UI task: no successor */
void GAPLESS_disarm(void);								/* UI task: queue changed / manual skip */

#endif
