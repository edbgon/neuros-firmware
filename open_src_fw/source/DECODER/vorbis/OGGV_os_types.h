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

 function: #ifdef jail to whip a few platforms into the UNIX ideal.

 ********************************************************************/
#ifndef _OS_TYPES_H
#define _OS_TYPES_H

#ifdef OGGV_HOST
/* bobris: PC test build (tools/oggtest): long is 64 bits there */
#include <stdint.h>
typedef int32_t ogg_int32_t;
typedef uint32_t ogg_uint32_t;
#else
typedef long ogg_int32_t;
typedef unsigned long ogg_uint32_t;
#endif
typedef short ogg_int16_t;
typedef unsigned short ogg_uint16_t;

typedef struct {
  ogg_int32_t hi;
  ogg_uint32_t lo;
} ogg_int64_t;

#endif  /* _OS_TYPES_H */
