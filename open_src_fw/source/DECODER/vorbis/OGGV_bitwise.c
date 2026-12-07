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

  function: packing variable sized words into an octet stream

  bobris 2026: ported from Tremor's lowmem branch (bitwise.c, reader
  only) to the Neuros: packet bytes are packed two to a 16-bit word,
  the first in the high half; a position is a word pointer plus a byte
  index (headptr, headpos). int is 16 bits here, so the sizes are
  spelled out. Replaces OGGV_bitwise/OGGV_bitasm of Neuros's closed
  ogg.lib.

 ********************************************************************/

/* We're 'LSb' endian; if we write a word but read individual bits,
   then we'll read the lsb first */

#include "OGGV_misc.h"
#include "OGGV_ogg.h"

/* byte i of a word-packed buffer */
#define BYTE(p, i)	((ogg_uint32_t)(((i) & 1) ? ((p)[(i) >> 1] & 0xff) : ((p)[(i) >> 1] >> 8)))

/* spans forward, skipping as many bytes as headend is negative; if
   headend is zero, simply finds next byte.  If we're up to the end
   of the buffer, leaves headend at zero.  If we've read past the end,
   halt the decode process. */

static void _span(oggpack_buffer *b){
  while(b->headend-(b->headbit>>3)<1){
    b->headend-=b->headbit>>3;
    b->headbit&=0x7;

    if(b->head->next){
      b->count+=b->head->length;
      b->head=b->head->next;

      if(b->headend+b->head->length>0){
        b->headptr=b->head->buffer->data;
        b->headpos=(ogg_uint16_t)(b->head->begin-b->headend);
      }

      b->headend+=b->head->length;
    }else{
      /* we've either met the end of decode, or gone past it. halt
         only if we're past */
      if(b->headend*8<b->headbit)
        /* read has fallen off the end */
        b->headend=-1;
      break;
    }
  }
}

void oggpack_readinit(oggpack_buffer *b,ogg_reference *r){
  _ogg_bzero(b,sizeof(*b));

  b->tail=b->head=r;
  b->count=0;
  b->headptr=b->head->buffer->data;
  b->headpos=b->head->begin;
  b->headend=b->head->length;
  _span(b);
}

#ifndef OGGV_HOST
/* the usual case is OGGV_bita.asm (oggpack_look), which reads these fields
   at fixed offsets and comes here for the rest */
#include <stddef.h>
typedef char oggpack_offsets_ok[(offsetof(oggpack_buffer,headend)==0 &&
  offsetof(oggpack_buffer,headbit)==2 && offsetof(oggpack_buffer,headptr)==3 &&
  offsetof(oggpack_buffer,headpos)==4) ? 1 : -1];
#define oggpack_look oggpack_look_slow
#endif

/* Read in bits without advancing the bitptr; bits <= 32 */
ogg_int32_t oggpack_look(oggpack_buffer *b,ogg_int16_t bits){
  ogg_uint32_t m=(bits>=32)?0xffffffffUL:((1UL<<bits)-1);
  ogg_uint32_t ret;
  ogg_int16_t  hb=b->headbit;

  bits+=hb;

  if(bits >= b->headend*8){
    /* near the end of this reference: go byte by byte, across into
       the next one if there is one */
    ogg_int32_t    end=b->headend;
    ogg_uint16_t  *ptr=b->headptr;
    ogg_uint16_t   pos=b->headpos;
    ogg_reference *head=b->head;
    ogg_int16_t    got;

    if(end<0)return -1;
    if(!bits)return 0;

    ret=0;
    for(got=0;got<bits;got+=8){
      while(!end){
        head=head->next;
        if(!head) return -1;
        ptr=head->buffer->data;
        pos=head->begin;
        end=head->length;
      }
      if(got)ret|=BYTE(ptr,pos)<<(got-hb);
      else   ret =BYTE(ptr,pos)>>hb;
      pos++;
      end--;
    }
  }else{
    ogg_uint16_t pos=b->headpos;
    ogg_uint16_t *p=b->headptr;
    ret=BYTE(p,pos)>>hb;
    if(bits>8){
      ret|=BYTE(p,pos+1)<<(8-hb);
      if(bits>16){
        ret|=BYTE(p,pos+2)<<(16-hb);
        if(bits>24){
          ret|=BYTE(p,pos+3)<<(24-hb);
          if(bits>32 && hb)
            ret|=BYTE(p,pos+4)<<(32-hb);
        }
      }
    }
  }

  return (ogg_int32_t)(ret&m);
}
#ifndef OGGV_HOST
#undef oggpack_look
#endif

/* limited to 32 at a time */
void oggpack_adv(oggpack_buffer *b,ogg_int16_t bits){
  bits+=b->headbit;
  b->headbit=bits&7;
  b->headend-=(bits>>3);
  b->headpos+=(bits>>3);
  if(b->headend<1)_span(b);
}

ogg_int16_t oggpack_eop(oggpack_buffer *b){
  if(b->headend<0)return -1;
  return 0;
}

/* bits <= 32 */
ogg_int32_t oggpack_read(oggpack_buffer *b,ogg_int16_t bits){
  ogg_int32_t ret=oggpack_look(b,bits);
  oggpack_adv(b,bits);
  return(ret);
}

ogg_int32_t oggpack_bytes(oggpack_buffer *b){
  if(b->headend<0)return b->count+b->head->length;
  return b->count + b->head->length-b->headend +
    (b->headbit+7)/8;
}

ogg_int32_t oggpack_bits(oggpack_buffer *b){
  if(b->headend<0)return (b->count+b->head->length)*8;
  return (b->count + b->head->length-b->headend)*8 +
    b->headbit;
}
