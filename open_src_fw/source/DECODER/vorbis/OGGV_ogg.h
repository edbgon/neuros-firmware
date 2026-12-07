/********************************************************************
 *                                                                  *
 * THIS FILE IS PART OF THE OggVorbis 'TREMOR' CODEC SOURCE CODE.   *
 *                                                                  *
 * USE, DISTRIBUTION AND REPRODUCTION OF THIS LIBRARY SOURCE IS     *
 * GOVERNED BY A BSD-STYLE SOURCE LICENSE INCLUDED WITH THIS SOURCE *
 * IN 'COPYING'. PLEASE READ THESE TERMS BEFORE DISTRIBUTING.       *
 *                                                                  *
 * THE OggVorbis 'TREMOR' SOURCE CODE IS (C) COPYRIGHT 1994-2003    *
 * BY THE Xiph.Org FOUNDATION http://www.xiph.org/                  *
 *                                                                  *
 ********************************************************************

 function: subsumed libogg includes

 ********************************************************************/
#ifndef _OGG_H
#define _OGG_H

#include "OGGV_os_types.h"

typedef struct ogg_buffer_state{
  struct ogg_buffer    *unused_buffers;
  struct ogg_reference *unused_references;
  ogg_uint16_t          outstanding;
} ogg_buffer_state;

typedef struct ogg_buffer {
  ogg_uint16_t       *data;
  ogg_uint16_t         size; /* byte aligned */
  ogg_int16_t         refcount;
  
  union {
    ogg_buffer_state  *owner;
    struct ogg_buffer *next;
  } ptr;
} ogg_buffer;

typedef struct ogg_reference {
  ogg_buffer    *buffer;
  ogg_uint16_t    begin;  /* byte aligned */
  ogg_uint16_t    length; /* byte aligned */

  struct ogg_reference *next;
} ogg_reference;

typedef struct oggpack_buffer {
  ogg_int32_t    headend;
  ogg_int16_t    headbit;
  ogg_uint16_t  *headptr;  /* bobris: the reference's buffer data (words) */
  ogg_uint16_t   headpos;  /* bobris: byte index into headptr, 2 per word, high first */

  /* memory management */
  ogg_reference *head;
  ogg_reference *tail;

  /* render the byte/bit counter API constant time */
  ogg_int32_t      count; /* doesn't count the tail */
} oggpack_buffer;

typedef struct oggbyte_buffer {
  ogg_reference *baseref;

  ogg_reference *ref;
  ogg_int32_t    pos; /* byte aligned */
  ogg_int32_t    end; /* byte aligned */
} oggbyte_buffer;

typedef struct ogg_sync_state {
  /* decode memory management pool */
  ogg_buffer_state *bufferpool;

  /* stream buffers */
  ogg_reference    *fifo_head;
  ogg_reference    *fifo_tail;
  ogg_int32_t       fifo_fill;

  /* stream sync management */
  ogg_int16_t       unsynced;
  ogg_int16_t       headerbytes;
  ogg_int16_t       bodybytes;
  ogg_uint32_t      bytepos;

} ogg_sync_state;

typedef struct ogg_stream_state {
  ogg_reference *header_head;
  ogg_reference *header_tail;
  ogg_reference *body_head;
  ogg_reference *body_tail;

  ogg_int16_t    e_o_s;    /* set when we have buffered the last
			      packet in the logical bitstream */
  ogg_int16_t    b_o_s;    /* set after we've written the initial page
                              of a logical bitstream */
  ogg_uint32_t   serialno;
  ogg_int32_t    pageno;
  ogg_int64_t    packetno; /* sequence number for decode; the framing
                              knows where there's a hole in the data,
                              but we need coupling so that the codec
                              (which is in a seperate abstraction
                              layer) also knows about the gap */
  ogg_int64_t    granulepos;

  ogg_int16_t    lacing_fill;
  ogg_uint32_t   body_fill;

  /* decode-side state data */
  ogg_int16_t    holeflag;
  ogg_int16_t    spanflag;
  ogg_int16_t    clearflag;
  ogg_int16_t    laceptr;
  ogg_uint32_t   body_fill_next;
  
} ogg_stream_state;

typedef struct {
  ogg_reference *packet;
  ogg_int32_t    bytes;
  ogg_int32_t    b_o_s;
  ogg_int32_t    e_o_s;
  ogg_int64_t    granulepos;
  ogg_int64_t    packetno;     /* sequence number for decode; the framing
                                  knows where there's a hole in the data,
                                  but we need coupling so that the codec
                                  (which is in a seperate abstraction
                                  layer) also knows about the gap */
} ogg_packet;

typedef struct {
  ogg_reference *header;
  ogg_int16_t    header_len;
  ogg_reference *body;
  ogg_int32_t    body_len;
} ogg_page;

/* Ogg BITSTREAM PRIMITIVES: bitstream ************************/

extern void         oggpack_readinit(oggpack_buffer *b,ogg_reference *r);
extern ogg_int32_t  oggpack_look(oggpack_buffer *b,ogg_int16_t bits);
extern void         oggpack_adv(oggpack_buffer *b,ogg_int16_t bits);
extern ogg_int32_t  oggpack_read(oggpack_buffer *b,ogg_int16_t bits);
extern ogg_int32_t  oggpack_bytes(oggpack_buffer *b);
extern ogg_int32_t  oggpack_bits(oggpack_buffer *b);
extern ogg_int16_t  oggpack_eop(oggpack_buffer *b);

/* Ogg BITSTREAM PRIMITIVES: decoding **************************/

extern ogg_sync_state *ogg_sync_create(void);
extern ogg_int16_t     ogg_sync_reset(ogg_sync_state *oy,
				      ogg_uint32_t bytepos);

extern ogg_uint16_t   *ogg_sync_bufferin(ogg_sync_state *oy, 
				       ogg_int32_t words);
extern ogg_int16_t     ogg_sync_wrote(ogg_sync_state *oy, ogg_int32_t bytes);
extern ogg_int32_t     ogg_sync_pageseek(ogg_sync_state *oy,ogg_page *og);
extern ogg_int32_t     ogg_sync_pageout(ogg_sync_state *oy, ogg_page *og);
extern ogg_int16_t     ogg_stream_pagein(ogg_stream_state *os, ogg_page *og);
extern ogg_int16_t     ogg_stream_packetcheck(ogg_stream_state *os);
extern ogg_int16_t     ogg_stream_packetout(ogg_stream_state *os,
					    ogg_packet *op);

/* Ogg BITSTREAM PRIMITIVES: general ***************************/

extern ogg_stream_state *ogg_stream_create(ogg_uint32_t serialno);
extern ogg_int16_t      ogg_stream_reset(ogg_stream_state *os);
extern ogg_int16_t      ogg_stream_reset_serialno(ogg_stream_state *os,
						  ogg_uint32_t serialno);
extern ogg_int16_t      ogg_stream_eos(ogg_stream_state *os);
  
extern ogg_int16_t      ogg_page_checksum_set(ogg_page *og);

extern ogg_int16_t      ogg_page_version(ogg_page *og);
extern ogg_int16_t      ogg_page_continued(ogg_page *og);
extern ogg_int16_t      ogg_page_bos(ogg_page *og);
extern ogg_int16_t      ogg_page_eos(ogg_page *og);
extern ogg_int64_t      ogg_page_granulepos(ogg_page *og);
extern ogg_uint32_t     ogg_page_serialno(ogg_page *og);
extern ogg_uint32_t     ogg_page_pageno(ogg_page *og);
extern ogg_int16_t      ogg_page_packets(ogg_page *og);
extern ogg_int16_t      ogg_page_getbuffer(ogg_page *og, 
					   ogg_uint16_t **buffer);

extern ogg_int16_t      ogg_packet_release(ogg_packet *op);
extern ogg_int16_t      ogg_page_release(ogg_page *og);

extern void             ogg_page_dup(ogg_page *d, ogg_page *s);
extern void             ogg_shutdown();

/* Ogg BITSTREAM PRIMITIVES: return codes ***************************/

#define  OGG_SUCCESS   0

#define  OGG_HOLE     -10
#define  OGG_SPAN     -11
#define  OGG_EVERSION -12
#define  OGG_ESERIAL  -13
#define  OGG_EINVAL   -14
#define  OGG_EEOS     -15



#endif  /* _OGG_H */
