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

 function: miscellaneous math and and support prototypes

 ********************************************************************/

#ifndef _V_RANDOM_H_

#define _V_RANDOM_H_    
#include "OGGV_ivorbiscodec.h"
#include "OGGV_os_types.h"

/* Neuros 2.0 project base support. ----12/08/2003. MG. */
#define _NEUROS20

#ifdef _NEUROS20
#define SWI_DISABLE() 	TSK_disable()
#define SWI_ENABLE()	TSK_enable()
#else
#define SWI_DISABLE() 	SWI_disable()
#define SWI_ENABLE()	SWI_enable()
#endif

#ifndef OGG_HEAP_SIZE		/* tools/sim54 measures with a larger one */
/* bobris: 0x7030 (was 0x6500) makes .ogg_data 0x707E words, just under
   .flac_data (0x7080), so the decoder union in DARAM4_7 does not grow */
#define OGG_HEAP_SIZE         0x7030
#endif

extern void *_ogg_bzero(void *s, ogg_uint32_t n);
extern void *_ogg_alloc(int stack,ogg_uint32_t n);
extern void *_ogg_calloc(int stack,ogg_uint32_t n);
extern void  _ogg_free(void *ptr);
extern void  _ogg_ripcord(int stack);

/* 32 bit multiply variants as efficient as they can be in C; these
   are immediate prime candidates for assembly.  The below versions
   assume a 16 bit multipler in the ALU (16x16->32) */
/* bobris: (x * y) >> 16 exactly, as two 16x16 multiplies the DSP does in
   one cycle each (no run-time helper): with y = 2 * (y >> 1) + (y & 1),
   hi * y = 2 * hi * (y >> 1) (both fit 16 signed bits) + hi if y is odd;
   lo * y unsigned. The doubled product is the _lsmpy intrinsic, so that
   the optimiser cannot fold it back into a 32 x 32 multiply. */
#ifdef OGGV_HOST
#define _lsmpy(a, b)	(((ogg_int32_t)(a) * (b)) * 2)
#endif
static inline ogg_int32_t MULT32x16_s16(ogg_int32_t x, ogg_uint16_t y) {
  ogg_int16_t  hi=(ogg_int16_t)(x>>16);
  ogg_uint16_t lo=(ogg_uint16_t)x;
  /* _lsmpy: one MPY, (a * b) << 1 (saturates only at -32768 * -32768,
     and y >> 1 is never negative) */
  return _lsmpy(hi,(ogg_int16_t)(y>>1)) + (hi & -(ogg_int16_t)(y&1))
       + (ogg_int32_t)(((ogg_uint32_t)lo*(ogg_uint32_t)y)>>16);
}                                                

static inline ogg_int32_t MULT32x32_s16(ogg_int32_t x, ogg_uint32_t y) {
  ogg_int32_t  hix=x>>16;
  ogg_uint32_t lox=x&0xffffUL;
  ogg_uint32_t hiy=y>>16;
  ogg_uint32_t loy=y&0xffffUL;

  y  = (lox * loy) >> 16;
  y += (lox * hiy);

  x  = (hix * loy);
  x += (hix * hiy) << 16;

  return x+y;
}

static inline ogg_int32_t MULT32x32_s32(ogg_int32_t x, ogg_uint32_t y) {
  ogg_int32_t  hix=x>>16;
  ogg_uint32_t lox=x&0xffffUL;
  ogg_uint32_t hiy=y>>16;
  ogg_uint32_t loy=y&0xffffUL;

  y  = (lox * loy) >> 16;
  y += (lox * hiy);

  x  = (hix * loy) >> 16;
  x += (hix * hiy);

  return x+(y>>16);
}

static inline void XPROD31(ogg_int32_t  a, ogg_int32_t  b,
                         ogg_uint16_t t, ogg_uint16_t v,
                         ogg_int32_t *x, ogg_int32_t *y)
{
  *x = MULT32x16_s16(a, t) + MULT32x16_s16(b, v);
  *y = MULT32x16_s16(b, t) - MULT32x16_s16(a, v);
}


static inline void XNPROD31(ogg_int32_t  a, ogg_int32_t  b,
                          ogg_uint16_t t, ogg_uint16_t v,
                          ogg_int32_t *x, ogg_int32_t *y)
{
  *x = MULT32x16_s16(a, t) - MULT32x16_s16(b, v);
  *y = MULT32x16_s16(b, t) + MULT32x16_s16(a, v);
}

static inline ogg_int32_t CLIP_TO_15(ogg_int32_t x) {
  ogg_int16_t ret=x;
  ret-= ((x<=32767)-1)&(x-32767);
  ret-= ((x>=-32768)-1)&(x+32768);
  return(ret);
}


/* 64 bit math for the few ops that actually need it, such as granpos
   tracking */
static ogg_int64_t add64_64(ogg_int64_t a,ogg_int64_t b){
  if(a.lo+b.lo<a.lo)a.hi++;
  a.lo+=b.lo;
  a.hi+=b.hi;
  return a;
} 

static ogg_int32_t ladd64_64(ogg_int64_t a,ogg_int64_t b){
  return (ogg_int32_t)(add64_64(a,b).lo);
} 

static ogg_int64_t set64_int(ogg_int32_t b){
  ogg_int64_t a;
  a.lo=b;
  if(b<0)
    a.hi=-1;
  else
    a.hi=0;
  return a;
} 

static ogg_int64_t add64_int(ogg_int64_t a,ogg_int32_t b){
  ogg_int64_t temp=set64_int(b);
  return add64_64(a,temp);
} 

static ogg_int64_t neg64(ogg_int64_t a){
  a.lo=~a.lo;
  a.hi=~a.hi;
  return add64_int(a,1);
} 


static ogg_int16_t cmp64_64(ogg_int64_t a,ogg_int64_t b){
  if(a.hi<b.hi)return -1;
  if(a.hi>b.hi)return  1;
  if(a.lo<b.lo)return -1;
  if(a.lo>b.lo)return  1;
  return 0;
}

static ogg_int16_t cmp64_64off(ogg_int64_t a,ogg_int32_t offa,
		       ogg_int64_t b,ogg_int32_t offb){
  a=add64_int(a,offa);
  b=add64_int(b,offb);
  return cmp64_64(a,b);
}

static ogg_int16_t cmp64_int(ogg_int64_t a,ogg_int32_t b){
  ogg_int64_t bb=set64_int(b);
  return cmp64_64(a,bb);
}

static ogg_int64_t asr64(ogg_int64_t a, ogg_int16_t b){
  if(b>=32){
    a.lo=a.hi>>(b-32);
    a.hi=a.hi>>31;
  }else{
    a.lo=(a.lo>>b)|(a.hi<<(32-b));
    a.hi=(a.hi>>b);
  }
  return a;
}

static ogg_int64_t asl64(ogg_int64_t a, ogg_int16_t b){
  if(b>=32){
    a.hi=a.lo<<(b-32);
    a.lo=0;
  }else{
    a.hi=(a.hi<<b)|(a.lo>>(32-b));
    a.lo=(a.lo<<b);
  }
  return a;
}

/* simple binary long division using subtractions */
static ogg_int64_t div64_int(ogg_int64_t a, ogg_int32_t b){
  ogg_int16_t sign=0,bit=0;
  ogg_int64_t ret={0,0};

  if(!b)return ret;

  if(a.hi<0){
    sign=1;
    a=neg64(a);
  }
  if(b<0){
    sign= !sign;
    b= -b;
  }

  /* normalize b */
  while(!b&0x40000000L){
    b<<=1;
    bit++;
  }

  /* hi section */
  for(;bit>=0;bit--){
    if(a.hi>=b){
      ret.hi|=(unsigned long)1<<bit;
      a.hi-=b;
    }
    a.hi<<=1;
    a.hi|=a.lo>>31;
    a.lo<<=1;
  }

  /* lo section */
  for(bit=31;bit>=0;bit--){
    if(a.hi>=b){
      ret.lo|= (unsigned long)1<<bit;
      a.hi-=b;
    }
    a.hi<<=1;
    a.hi|=a.lo>>31;
    a.lo<<=1;
  }

  if(sign) return neg64(ret);
  return(ret);
}

/* long multiplication, much like ogg_int32_t division; 32 adds */
static ogg_int64_t mul64_int(ogg_int64_t a, ogg_int32_t b){
  ogg_int16_t sign=0,bit;
  ogg_int64_t ret={0,0};

  if(!b)return ret;

  if(a.hi<0){
    sign=1;
    a=neg64(a);
  }
  if(b<0){
    sign= !sign;
    b= -b;
  }
  
  for(bit=0;bit<31;bit++){
    if(b&1)ret=add64_64(ret,a);
    b>>=1;
    a=asl64(a,1);
  }

  if(sign) return neg64(ret);
  return(ret);
}

#endif




