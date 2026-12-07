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

 function: residue backend 0, 1 and 2 implementation

  bobris 2026: ported from Tremor's lowmem branch (res012.c) to the
  Neuros (16-bit int, no alloca): the per-packet partition words come
  from heap stack 0 and go back at the end of the packet (nothing else
  takes stack 0 memory while audio decodes); the divisors that split a
  partition word into digits are kept apart as 32-bit values; the
  codebook scratch vector is the decoder's codetemp. Replaces
  OGGV_res012.obj of Neuros's closed ogg.lib.

 ********************************************************************/

#include "OGGV_ogg.h"
#include "OGGV_ivorbiscodec.h"
#include "OGGV_codec_internal.h"
#include "OGGV_codebook.h"
#include "OGGV_misc.h"

#define DEC_STACK 1
#define TMP_STACK 0

/* vorbis_info is for range checking */
ogg_int16_t res_unpack(vorbis_info_residue *info,
                       vorbis_info *vi,oggpack_buffer *opb){
  ogg_int16_t j,k;
  codec_setup_info     *ci=(codec_setup_info *)vi->codec_setup;
  _ogg_bzero(info,sizeof(*info));

  info->type=(ogg_int16_t)oggpack_read(opb,16);
  if(info->type>2 || info->type<0)goto errout;
  info->begin=oggpack_read(opb,24);
  info->end=oggpack_read(opb,24);
  info->grouping=(ogg_int16_t)oggpack_read(opb,24)+1;
  info->partitions=(ogg_int16_t)oggpack_read(opb,6)+1;
  info->groupbook=(ogg_uint16_t)oggpack_read(opb,8);
  if(info->groupbook>=ci->books)goto errout;
  if(info->grouping<1)goto errout;

  info->stagemasks=_ogg_alloc(DEC_STACK,info->partitions*sizeof(*info->stagemasks));
  info->stagebooks=_ogg_alloc(DEC_STACK,info->partitions*8*sizeof(*info->stagebooks));
  if(!info->stagemasks || !info->stagebooks)goto errout;

  for(j=0;j<info->partitions;j++){
    ogg_uint16_t cascade=(ogg_uint16_t)oggpack_read(opb,3);
    if(oggpack_read(opb,1))
      cascade|=(ogg_uint16_t)(oggpack_read(opb,5)<<3);
    info->stagemasks[j]=cascade;
  }

  for(j=0;j<info->partitions;j++){
    for(k=0;k<8;k++){
      if((info->stagemasks[j]>>k)&1){
        ogg_uint16_t book=(ogg_uint16_t)oggpack_read(opb,8);
        if(book>=ci->books)goto errout;
        info->stagebooks[j*8+k]=book;
        if(k+1>info->stages)info->stages=k+1;
      }else
        info->stagebooks[j*8+k]=0xff;
    }
  }

  if(oggpack_eop(opb))goto errout;

  return 0;
 errout:
  return 1;
}

/* the digits of one partition word: value -> base-'partitions' digits */
static void split_word(ogg_int32_t temp,ogg_int16_t *digits,
                       const ogg_uint32_t *div,ogg_int16_t n){
  ogg_int16_t k;
  if(temp>=0 && temp<65536L){	/* bobris: 16-bit divisions (no run-time helper) */
    ogg_uint16_t t=(ogg_uint16_t)temp;
    for(k=0;k<n;k++){
      ogg_uint16_t d=0;
      if(div[k]<=t){
        ogg_uint16_t dv=(ogg_uint16_t)div[k];
        d=t/dv;
        t-=d*dv;
      }
      digits[k]=(ogg_int16_t)d;
    }
    return;
  }
  for(k=0;k<n;k++){
    ogg_int16_t d=(ogg_int16_t)(temp/div[k]);
    digits[k]=d;
    temp-=(ogg_int32_t)d*div[k];
  }
}

ogg_int16_t res_inverse(vorbis_dsp_state *vd,vorbis_info_residue *info,
                        ogg_int32_t **in,ogg_int16_t *nonzero,ogg_int16_t ch){

  ogg_int16_t i,j,k,s,used=0;
  codec_setup_info     *ci=(codec_setup_info *)vd->vi->codec_setup;
  codebook *phrasebook=ci->book_param+info->groupbook;
  ogg_int16_t samples_per_partition=info->grouping;
  ogg_int16_t partitions_per_word=(ogg_int16_t)phrasebook->dim;
  ogg_int32_t pcmend=ci->blocksizes[vd->W];
  ogg_uint32_t *div=0;
  ogg_int16_t *partword=0;
  ogg_int32_t *v=vd->codetemp;

  if(info->type<2){
    ogg_int32_t max=pcmend>>1;
    ogg_int32_t end=(info->end<max?info->end:max);
    ogg_int32_t n=end-info->begin;

    if(n>0){
      ogg_int16_t partvals=(ogg_int16_t)(n/samples_per_partition);
      ogg_int16_t partwords=(partvals+partitions_per_word-1)/partitions_per_word;
      ogg_int16_t rowlen=partwords*partitions_per_word;

      for(i=0;i<ch;i++)
        if(nonzero[i])
          in[used++]=in[i];
      ch=used;

      if(used){
        div=_ogg_alloc(TMP_STACK,partitions_per_word*sizeof(*div)+
                       ch*rowlen*sizeof(*partword));
        if(!div)return 0;
        partword=(ogg_int16_t *)(div+partitions_per_word);
        div[partitions_per_word-1]=1;
        for(k=partitions_per_word-2;k>=0;k--)
          div[k]=div[k+1]*info->partitions;

        for(s=0;s<info->stages;s++){

          for(i=0;i<partvals;){
            if(s==0){
              /* fetch the partition word for each channel */
              for(j=0;j<ch;j++){
                ogg_int32_t temp=vorbis_book_decode(phrasebook,&vd->opb);
                if(temp==-1)goto eopbreak;
                split_word(temp,partword+j*rowlen+i,div,partitions_per_word);
              }
            }

            /* now we decode residual values for the partitions */
            for(k=0;k<partitions_per_word && i<partvals;k++,i++)
              for(j=0;j<ch;j++){
                ogg_int32_t offset=info->begin+(ogg_int32_t)i*samples_per_partition;
                ogg_int16_t pw=partword[j*rowlen+i];
                if(pw<info->partitions && (info->stagemasks[pw]&(1<<s))){
                  codebook *stagebook=ci->book_param+
                    info->stagebooks[(pw<<3)+s];
                  if(info->type){
                    if(vorbis_book_decodev_add(stagebook,in[j]+offset,&vd->opb,
                                               samples_per_partition,-8,v)==-1)
                      goto eopbreak;
                  }else{
                    if(vorbis_book_decodevs_add(stagebook,in[j]+offset,&vd->opb,
                                                samples_per_partition,-8,v)==-1)
                      goto eopbreak;
                  }
                }
              }
          }
        }
      }
    }
  }else{
    ogg_int32_t max=(pcmend*ch)>>1;
    ogg_int32_t end=(info->end<max?info->end:max);
    ogg_int32_t n=end-info->begin;

    if(n>0){
      ogg_int16_t partvals=(ogg_int16_t)(n/samples_per_partition);
      ogg_int16_t partwords=(partvals+partitions_per_word-1)/partitions_per_word;
      ogg_int32_t beginoff=info->begin/ch;

      for(i=0;i<ch;i++)if(nonzero[i])break;
      if(i==ch)return(0); /* no nonzero vectors */

      div=_ogg_alloc(TMP_STACK,partitions_per_word*sizeof(*div)+
                     partwords*partitions_per_word*sizeof(*partword));
      if(!div)return 0;
      partword=(ogg_int16_t *)(div+partitions_per_word);
      div[partitions_per_word-1]=1;
      for(k=partitions_per_word-2;k>=0;k--)
        div[k]=div[k+1]*info->partitions;

      samples_per_partition/=ch;

      for(s=0;s<info->stages;s++){
        for(i=0;i<partvals;){

          if(s==0){
            /* fetch the partition word */
            ogg_int32_t temp=vorbis_book_decode(phrasebook,&vd->opb);
            if(temp==-1)goto eopbreak;
            split_word(temp,partword+i,div,partitions_per_word);
          }

          /* now we decode residual values for the partitions */
          for(k=0;k<partitions_per_word && i<partvals;k++,i++)
            if(partword[i]<info->partitions && (info->stagemasks[partword[i]]&(1<<s))){
              codebook *stagebook=ci->book_param+
                info->stagebooks[(partword[i]<<3)+s];
              if(vorbis_book_decodevv_add(stagebook,in,
                                          (ogg_int32_t)i*samples_per_partition+beginoff,ch,
                                          &vd->opb,
                                          samples_per_partition,-8,v)==-1)
                goto eopbreak;
            }
        }
      }
    }
  }
 eopbreak:
  _ogg_free(div);

  return 0;
}
