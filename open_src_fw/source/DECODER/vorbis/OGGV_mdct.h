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

 function: modified discrete cosine transform prototypes

 ********************************************************************/

#ifndef _OGG_mdct_H_
#define _OGG_mdct_H_

#include "OGGV_ivorbiscodec.h"
#include "OGGV_misc.h"

#define DATA_TYPE ogg_int32_t
#define REG_TYPE  register ogg_int32_t

extern void mdct_backward(ogg_int16_t n, DATA_TYPE *in);
extern void mdct_shift_right(ogg_int16_t n, DATA_TYPE *in, DATA_TYPE *right);
extern void mdct_unroll_lap(ogg_int16_t n0,ogg_int16_t n1,
			    ogg_int16_t lW,ogg_int16_t W,
			    ogg_int32_t *in,
			    ogg_int32_t *right,
			    const ogg_uint16_t *w0,
			    const ogg_uint16_t *w1,
			    ogg_int16_t *out,
			    ogg_int16_t start, /* samples, this frame */
			    ogg_int16_t end    /* samples, this frame */);


#endif













