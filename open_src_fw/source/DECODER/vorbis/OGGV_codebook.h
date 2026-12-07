/********************************************************************
 *                                                                  *
 * THIS FILE IS PART OF THE OggVorbis 'TREMOR' CODEC SOURCE CODE.   *
 *                                                                  *
 * USE, DISTRIBUTION AND REPRODUCTION OF THIS LIBRARY SOURCE IS     *
 * GOVERNED BY A BSD-STYLE SOURCE LICENSE INCLUDED WITH THIS SOURCE *
 * IN 'COPYING'. PLEASE READ THESE TERMS BEFORE DISTRIBUTING.       *
 *                                                                  *
 * THE OggVorbis 'TREMOR' SOURCE CODE IS (C) COPYRIGHT 1994-2002    *
 * BY THE Xiph.Org FOUNDATION http://www.xiph.org/                  *
 *                                                                  *
 ********************************************************************

 function: basic shared codebook operations

 ********************************************************************/

#ifndef _V_CODEBOOK_H_
#define _V_CODEBOOK_H_

#include "OGGV_ogg.h"

typedef struct codebook{
  ogg_int32_t  dim;             /* codebook dimensions (elements per vector) */
  ogg_int32_t  entries;         /* codebook entries */
  ogg_int32_t  used_entries;    /* populated codebook entries */

  ogg_int16_t  dec_maxlength;
  void        *dec_table;
  ogg_int16_t  dec_nodeb;      
  ogg_int16_t  dec_leafw;      
  ogg_int16_t  dec_type;        /* 0 = entry number
			    1 = packed vector of values
			    2 = packed vector of column offsets, maptype 1 
			    3 = scalar offset into value array,  maptype 2  */

  ogg_int32_t   q_min;  
  ogg_int16_t   q_minp;  
  ogg_int32_t   q_del;
  ogg_int16_t   q_delp;
  ogg_int16_t   q_seq;
  ogg_int16_t   q_bits;
  ogg_int16_t   q_pack;   /* bobris: as lowmem: bits per column offset (type 2),
                             values per entry (type 3) */
  ogg_uint16_t *q_val;    /* bobris: always 16-bit values */

  /* bobris: dequantising parameters for the last 'point' (decode_map) */
  ogg_int16_t   dq_point;  /* 0x7fff: none yet */
  ogg_int16_t   dq_sh;     /* right shift after the multiply (0..) */
  ogg_int32_t   dq_add;
  ogg_uint16_t  dq_qL, dq_qH;

} codebook;

extern void vorbis_book_clear(codebook *b);
extern ogg_int16_t vorbis_book_unpack(oggpack_buffer *b,codebook *c);

extern ogg_int32_t vorbis_book_decode(codebook *book, oggpack_buffer *b);
extern ogg_int32_t vorbis_book_decodevs_add(codebook *book, ogg_int32_t *a, 
					    oggpack_buffer *b,ogg_int16_t n,
					    ogg_int16_t point,
					    ogg_int32_t *v);
extern ogg_int32_t vorbis_book_decodev_set(codebook *book, ogg_int32_t *a, 
					   oggpack_buffer *b,ogg_int16_t n,
					   ogg_int16_t point,
					   ogg_int32_t *v);
extern ogg_int32_t vorbis_book_decodev_add(codebook *book, ogg_int32_t *a, 
					   oggpack_buffer *b,ogg_int16_t n,
					   ogg_int16_t point,
					   ogg_int32_t *v);
extern ogg_int32_t vorbis_book_decodevv_add(codebook *book, ogg_int32_t **a,
					    ogg_int32_t off,ogg_int16_t ch, 
					    oggpack_buffer *b,ogg_int16_t n,
					    ogg_int16_t point,
					    ogg_int32_t *v);

extern ogg_int16_t _ilog(ogg_uint32_t v);


#endif
