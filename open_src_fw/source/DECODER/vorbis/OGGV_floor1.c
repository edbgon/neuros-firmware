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

 function: floor backend 1 implementation

  bobris 2026: ported from Tremor's lowmem branch (floor1.c) to the
  Neuros (16-bit int): sizes spelled out, 32-bit where a product can
  pass 16 bits; the dB curve multiply uses the mantissa/shift table of
  OGGV_tables.c (one 32x16 multiply instead of 32x32 -> 64); setup
  memory from heap stack 1, the sort's temporary from stack 0. Replaces
  OGGV_floor1/OGGV_floora/OGGV_floor_lookup of Neuros's closed ogg.lib.

 ********************************************************************/

#include "OGGV_ogg.h"
#include "OGGV_ivorbiscodec.h"
#include "OGGV_codec_internal.h"
#include "OGGV_codebook.h"
#include "OGGV_misc.h"
#include "OGGV_tables.h"

#define DEC_STACK 1
#define TMP_STACK 0
#define floor1_rangedB 140 /* floor 1 fixed at -140dB to 0dB range */
#define VIF_POSIT 63

/***********************************************/

void floor1_free_info(vorbis_info_floor *i){
  /* the memory goes with the decoder's (vorbis_shutdown) */
}

/* sort index[] by vals[index[]]; n <= 65 */
static ogg_int16_t vorbis_mergesort(ogg_int16_t *index,ogg_uint16_t *vals,ogg_uint16_t n){
  ogg_uint16_t i,j;
  ogg_int16_t *temp,*A=index,*B=_ogg_alloc(TMP_STACK,n*sizeof(*B));
  ogg_int16_t *tmp=B;
  if(!B)return -1;

  for(i=1;i<n;i<<=1){
    for(j=0;j+i<n;){
      ogg_int16_t k1=j;
      ogg_int16_t mid=j+i;
      ogg_int16_t k2=mid;
      ogg_int16_t end=(j+i*2<n?j+i*2:n);
      while(k1<mid && k2<end){
        if(vals[A[k1]]<vals[A[k2]])
          B[j++]=A[k1++];
        else
          B[j++]=A[k2++];
      }
      while(k1<mid) B[j++]=A[k1++];
      while(k2<end) B[j++]=A[k2++];
    }
    for(;j<n;j++)B[j]=A[j];
    temp=A;A=B;B=temp;
  }

  if(B==index){
    for(j=0;j<n;j++)B[j]=A[j];
  }
  _ogg_free(tmp);
  return 0;
}

vorbis_info_floor *floor1_info_unpack (vorbis_info *vi,oggpack_buffer *opb){
  codec_setup_info     *ci=(codec_setup_info *)vi->codec_setup;
  ogg_int16_t j,k,count=0,maxclass=-1,rangebits;

  vorbis_info_floor1 *info=(vorbis_info_floor1 *)_ogg_calloc(DEC_STACK,sizeof(*info));
  if(!info)return(0);
  /* read partitions */
  info->partitions=(ogg_int16_t)oggpack_read(opb,5); /* only 0 to 31 legal */
  info->partitionclass=
    (ogg_int16_t *)_ogg_alloc(DEC_STACK,(info->partitions+1)*sizeof(*info->partitionclass));
  if(!info->partitionclass)goto err_out;
  for(j=0;j<info->partitions;j++){
    info->partitionclass[j]=(ogg_int16_t)oggpack_read(opb,4); /* only 0 to 15 legal */
    if(maxclass<info->partitionclass[j])maxclass=info->partitionclass[j];
  }

  /* read partition classes */
  info->class=
    (floor1class *)_ogg_alloc(DEC_STACK,(maxclass+1)*sizeof(*info->class));
  if(!info->class)goto err_out;
  for(j=0;j<maxclass+1;j++){
    info->class[j].class_dim=(ogg_int16_t)oggpack_read(opb,3)+1; /* 1 to 8 */
    info->class[j].class_subs=(ogg_int16_t)oggpack_read(opb,2); /* 0,1,2,3 bits */
    if(oggpack_eop(opb)<0) goto err_out;
    if(info->class[j].class_subs)
      info->class[j].class_book=(ogg_uint16_t)oggpack_read(opb,8);
    else
      info->class[j].class_book=0;
    if(info->class[j].class_book>=ci->books)goto err_out;
    for(k=0;k<(1<<info->class[j].class_subs);k++){
      info->class[j].class_subbook[k]=(ogg_uint16_t)((oggpack_read(opb,8)-1)&0xff);
      if(info->class[j].class_subbook[k]>=ci->books &&
         info->class[j].class_subbook[k]!=0xff)goto err_out;
    }
  }

  /* read the post list */
  info->mult=(ogg_int16_t)oggpack_read(opb,2)+1;     /* only 1,2,3,4 legal now */
  rangebits=(ogg_int16_t)oggpack_read(opb,4);

  for(j=0,k=0;j<info->partitions;j++)
    count+=info->class[info->partitionclass[j]].class_dim;
  if(count>VIF_POSIT)goto err_out;
  info->postlist=
    (ogg_uint16_t *)_ogg_alloc(DEC_STACK,(count+2)*sizeof(*info->postlist));
  info->forward_index=
    (ogg_int16_t *)_ogg_alloc(DEC_STACK,(count+2)*sizeof(*info->forward_index));
  info->loneighbor=
    (ogg_int16_t *)_ogg_alloc(DEC_STACK,(count+1)*sizeof(*info->loneighbor));
  info->hineighbor=
    (ogg_int16_t *)_ogg_alloc(DEC_STACK,(count+1)*sizeof(*info->hineighbor));
  if(!info->postlist || !info->forward_index || !info->loneighbor || !info->hineighbor)
    goto err_out;

  count=0;
  for(j=0,k=0;j<info->partitions;j++){
    count+=info->class[info->partitionclass[j]].class_dim;
    if(count>VIF_POSIT)goto err_out;
    for(;k<count;k++){
      ogg_int32_t t=info->postlist[k+2]=(ogg_uint16_t)oggpack_read(opb,rangebits);
      if(t>=(1L<<rangebits))goto err_out;
    }
  }
  if(oggpack_eop(opb))goto err_out;
  info->postlist[0]=0;
  info->postlist[1]=(ogg_uint16_t)(1L<<rangebits);
  info->posts=count+2;

  /* also store a sorted position index */
  for(j=0;j<info->posts;j++)info->forward_index[j]=j;
  if(vorbis_mergesort(info->forward_index,info->postlist,info->posts))goto err_out;

  /* discover our neighbors for decode where we don't use fit flags
     (that would push the neighbors outward) */
  for(j=0;j<info->posts-2;j++){
    ogg_int16_t  lo=0;
    ogg_int16_t  hi=1;
    ogg_uint16_t lx=0;
    ogg_uint16_t hx=info->postlist[1];
    ogg_uint16_t currentx=info->postlist[j+2];
    for(k=0;k<j+2;k++){
      ogg_uint16_t x=info->postlist[k];
      if(x>lx && x<currentx){
        lo=k;
        lx=x;
      }
      if(x<hx && x>currentx){
        hi=k;
        hx=x;
      }
    }
    info->loneighbor[j]=lo;
    info->hineighbor[j]=hi;
  }

  return(info);

 err_out:
  return(0);
}

/* positions run to 1<<15: 32-bit here */
static ogg_int16_t render_point(ogg_int32_t x0,ogg_int32_t x1,ogg_int32_t y0,
                                ogg_int32_t y1,ogg_int32_t x){
  y0&=0x7fff; /* mask off flag */
  y1&=0x7fff;

  {
    ogg_int32_t dy=y1-y0;
    ogg_int32_t adx=x1-x0;
    ogg_int32_t ady=dy<0?-dy:dy;
    ogg_int32_t err=ady*(x-x0);
    ogg_int32_t off=0;

    /* bobris: x0 < x < x1, so err/adx < ady (at most 15 bits): shift and
       subtract instead of a 32-bit division */
    if(adx>0 && err>=0 && ady<32768L && x>x0 && x<x1){
      ogg_int32_t t=adx;	/* adx << k, k from the top bit of ady down */
      ogg_uint16_t bit=1;
      while(bit<=(ogg_uint16_t)ady && bit<0x8000u){bit<<=1; t<<=1;}
      while(bit){
        if(err>=t){err-=t; off+=bit;}
        t>>=1;
        bit>>=1;
      }
    }else
      off=err/adx;
    if(dy<0)return(ogg_int16_t)(y0-off);
    return(ogg_int16_t)(y0+off);
  }
}

/* (d * fromdB[y]) >> 15, fromdB = m * 2^(s-1): the 48-bit product d * m
   shifted by s - 16, exactly (floor); d = hi * 2^16 + lo */
static ogg_int32_t FROMDB(ogg_int32_t d, ogg_int16_t y){
  ogg_int16_t  hi=(ogg_int16_t)(d>>16);
  ogg_uint16_t lo=(ogg_uint16_t)d;
  ogg_uint16_t m=FLOOR_m[y];
  ogg_int16_t  sh=FLOOR_s[y];
  /* hi * m and lo * m as 16x16 products (see MULT32x16_s16) */
  ogg_int32_t  him=_lsmpy(hi,(ogg_int16_t)(m>>1)) + (hi & -(ogg_int16_t)(m&1));
  ogg_uint32_t lom;
  lom=(ogg_uint32_t)lo*(ogg_uint32_t)m;
  if(sh<0)  return (him + (ogg_int32_t)(lom>>16)) >> -sh;
  if(sh<=16)return (ogg_int32_t)(((ogg_uint32_t)him<<sh) + (lom>>(16-sh)));
  return (ogg_int32_t)(((ogg_uint32_t)him<<sh) + (lom<<(sh-16)));
}

#ifndef OGGV_HOST
/* OGGV_deca.asm: count samples of a floor line */
typedef struct {
  ogg_int32_t err, ady, adx;
  ogg_int16_t y, base, sy;
} flparm;
extern void ogg_floor_line(ogg_int32_t *d, ogg_int16_t count, flparm *p);
#endif

static void render_line(ogg_int32_t n,ogg_int32_t x0,ogg_int32_t x1,
                        ogg_int16_t y0,ogg_int16_t y1,ogg_int32_t *d){
  ogg_int32_t dy=y1-y0;
  ogg_int32_t adx=x1-x0;
  ogg_int32_t ady=dy<0?-dy:dy;
  ogg_int32_t base=dy/adx;
  ogg_int32_t sy=(dy<0?base-1:base+1);
  ogg_int32_t x=x0;
  ogg_int16_t y=y0;
  ogg_int32_t err=0;
  ogg_int32_t ba=base*adx;

  if(n>x1)n=x1;
  ady-=(ba<0?-ba:ba);

#ifndef OGGV_HOST
  if(x<n){	/* the loop in assembly (OGGV_deca.asm), the same arithmetic */
    flparm p;
    p.err=0; p.ady=ady; p.adx=adx;
    p.y=y; p.base=(ogg_int16_t)base; p.sy=(ogg_int16_t)sy;
    ogg_floor_line(d+x,(ogg_int16_t)(n-x),&p);
  }
  return;
#endif

  if(x<n)
    d[x]= FROMDB(d[x],y);

  while(++x<n){
    err=err+ady;
    if(err>=adx){
      err-=adx;
      y+=(ogg_int16_t)sy;
    }else{
      y+=(ogg_int16_t)base;
    }
    d[x]= FROMDB(d[x],y);
  }
}

ogg_int16_t floor1_memosize(vorbis_info_floor *i){
  vorbis_info_floor1 *info=(vorbis_info_floor1 *)i;
  return info->posts;
}

static const ogg_int16_t quant_look[4]={256,128,86,64};

ogg_int32_t *floor1_inverse1(vorbis_dsp_state *vd,vorbis_info_floor *in,
                             ogg_int32_t *fit_value){
  vorbis_info_floor1 *info=(vorbis_info_floor1 *)in;
  codec_setup_info   *ci=(codec_setup_info *)vd->vi->codec_setup;

  ogg_int16_t i,j,k;
  codebook *books=ci->book_param;
  ogg_int16_t quant_q=quant_look[info->mult-1];

  /* unpack wrapped/predicted values from stream */
  if(oggpack_read(&vd->opb,1)==1){
    fit_value[0]=oggpack_read(&vd->opb,_ilog(quant_q-1));
    fit_value[1]=oggpack_read(&vd->opb,_ilog(quant_q-1));

    /* partition by partition */
    for(i=0,j=2;i<info->partitions;i++){
      ogg_int16_t classv=info->partitionclass[i];
      ogg_int16_t cdim=info->class[classv].class_dim;
      ogg_int16_t csubbits=info->class[classv].class_subs;
      ogg_int16_t csub=1<<csubbits;
      ogg_int32_t cval=0;

      /* decode the partition's first stage cascade value */
      if(csubbits){
        cval=vorbis_book_decode(books+info->class[classv].class_book,&vd->opb);

        if(cval==-1)goto eop;
      }

      for(k=0;k<cdim;k++){
        ogg_uint16_t book=info->class[classv].class_subbook[cval&(csub-1)];
        cval>>=csubbits;
        if(book!=0xff){
          if((fit_value[j+k]=vorbis_book_decode(books+book,&vd->opb))==-1)
            goto eop;
        }else{
          fit_value[j+k]=0;
        }
      }
      j+=cdim;
    }

    /* unwrap positive values and reconsitute via linear interpolation */
    for(i=2;i<info->posts;i++){
      ogg_int16_t predicted=render_point(info->postlist[info->loneighbor[i-2]],
                                         info->postlist[info->hineighbor[i-2]],
                                         fit_value[info->loneighbor[i-2]],
                                         fit_value[info->hineighbor[i-2]],
                                         info->postlist[i]);
      ogg_int16_t hiroom=quant_q-predicted;
      ogg_int16_t loroom=predicted;
      ogg_int32_t room=(ogg_int32_t)(hiroom<loroom?hiroom:loroom)<<1;
      ogg_int32_t val=fit_value[i];

      if(val){
        if(val>=room){
          if(hiroom>loroom){
            val = val-loroom;
          }else{
            val = -1-(val-hiroom);
          }
        }else{
          if(val&1){
            val= -((val+1)>>1);
          }else{
            val>>=1;
          }
        }

        fit_value[i]=val+predicted;
        fit_value[info->loneighbor[i-2]]&=0x7fff;
        fit_value[info->hineighbor[i-2]]&=0x7fff;

      }else{
        fit_value[i]=predicted|0x8000;
      }

    }

    return(fit_value);
  }
 eop:
  return(0);
}

ogg_int16_t floor1_inverse2(vorbis_dsp_state *vd,vorbis_info_floor *in,
                            ogg_int32_t *fit_value,ogg_int32_t *out){
  vorbis_info_floor1 *info=(vorbis_info_floor1 *)in;

  codec_setup_info   *ci=(codec_setup_info *)vd->vi->codec_setup;
  ogg_int16_t          n=(ogg_int16_t)(ci->blocksizes[vd->W]/2);
  ogg_int32_t j;

  if(fit_value){
    /* render the lines */
    ogg_int32_t hx=0;
    ogg_int32_t lx=0;
    ogg_int16_t ly=(ogg_int16_t)(fit_value[0]*info->mult);
    for(j=1;j<info->posts;j++){
      ogg_int16_t current=info->forward_index[j];
      ogg_int16_t hy=(ogg_int16_t)(fit_value[current]&0x7fff);
      if(hy==fit_value[current]){

        hy*=info->mult;
        hx=info->postlist[current];

        render_line(n,lx,hx,ly,hy,out);

        lx=hx;
        ly=hy;
      }
    }
    for(j=hx;j<n;j++)out[j]*=ly; /* be certain */
    return(1);
  }
  _ogg_bzero(out,sizeof(*out)*n);
  return(0);
}
