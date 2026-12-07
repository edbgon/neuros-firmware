/* OGGV_stream.h -- streaming Ogg page/packet parser for the Neuros (bobris).
 *
 * Replaces the Tremor-lowmem framing layer (OGGV_framing.obj in ogg.lib).
 * See OGGV_stream.c for the design.  Producer side (media task): bufferin,
 * wrote, parse, page_accept/page_skip, reset.  Consumer side (coder task):
 * packetout, packet_release.
 */
#ifndef _OGGV_STREAM_H
#define _OGGV_STREAM_H

#include "OGGV_os_types.h"
#include "OGGV_ogg.h"

/* Sizes in 16-bit words.  The packet ring must hold the Vorbis setup header
   (typically 3-4 KB) plus whatever audio packets are queued. */
#ifndef OGGS_IN_WORDS
#define OGGS_IN_WORDS		512
#endif
#ifndef OGGS_RING_WORDS
#define OGGS_RING_WORDS		3072
#endif
#ifndef OGGS_MAXQ
#define OGGS_MAXQ			24
#endif

/* oggs_parse() results */
#define OGGS_NEED_DATA		0	/* all buffered input consumed */
#define OGGS_PAGE			1	/* a page header was parsed; call accept or skip */
#define OGGS_FULL			2	/* packet ring/queue full; let the decoder drain */
#define OGGS_ERR_BIG		(-1)	/* a packet is bigger than the packet ring */

typedef struct {
  ogg_int64_t   granulepos;
  ogg_uint32_t  serialno;
  ogg_uint32_t  pageno;
  ogg_uint32_t  pos;		/* stream byte offset of the capture pattern */
  ogg_uint32_t  size;		/* header + body bytes */
  ogg_int16_t   bos;
  ogg_int16_t   eos;
  ogg_int16_t   continued;
} oggs_page_info;

/* Allocates all parser memory from heap stack 0.  0 = ok, -1 = no memory. */
extern ogg_int16_t   oggs_init(void);
/* Drop input, partial and queued packets; next byte read is at bytepos. */
extern void          oggs_reset(ogg_uint32_t bytepos);
/* Drop queued (complete) packets only. */
extern void          oggs_drop_packets(void);
/* bobris gapless: continue with the next file (input dropped, bytepos 0). */
extern void          oggs_newfile(void);

extern ogg_uint16_t *oggs_bufferin(ogg_int16_t *words);
extern void          oggs_wrote(ogg_int16_t words);
extern ogg_int16_t   oggs_parse(oggs_page_info *pi);
extern void          oggs_page_accept(void);
extern void          oggs_page_skip(void);
extern ogg_int16_t   oggs_queued(void);
extern ogg_uint32_t  oggs_bytepos(void);
extern ogg_uint32_t  oggs_skippable(void);
extern void          oggs_jump(ogg_uint32_t bytes);

extern ogg_int16_t   oggs_packetout(ogg_packet *op);
extern void          oggs_packet_release(ogg_packet *op);

#endif /* _OGGV_STREAM_H */
