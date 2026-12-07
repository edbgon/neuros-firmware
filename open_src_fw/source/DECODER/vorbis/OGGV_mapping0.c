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

 function: channel mapping 0 implementation

  bobris 2026: ported from Tremor's lowmem branch (mapping0.c) to the
  Neuros (16-bit int, no alloca): at most 2 channels (checked when the
  first header is read), so the per-packet bundles are fixed arrays; the
  floor scratch is the decoder's floormemo (vorbis_dsp_create). Replaces
  OGGV_mapping0.obj of Neuros's closed ogg.lib.

 ********************************************************************/

#include "OGGV_ogg.h"
#include "OGGV_ivorbiscodec.h"
#include "OGGV_mdct.h"
#include "OGGV_codec_internal.h"
#include "OGGV_codebook.h"
#include "OGGV_misc.h"

#define DEC_STACK 1
#define MAXCH 2

#ifndef OGGV_HOST
extern void ogg_couple(ogg_int32_t *M, ogg_int32_t *A, ogg_int16_t n);
#endif

static ogg_int16_t ilog(ogg_uint16_t v){
  ogg_int16_t ret=0;
  if(v)--v;
  while(v){
    ret++;
    v>>=1;
  }
  return(ret);
}

/* also responsible for range checking */
ogg_int16_t mapping_info_unpack(vorbis_info_mapping *info,vorbis_info *vi,
                                oggpack_buffer *opb){
  ogg_int16_t i;
  codec_setup_info     *ci=(codec_setup_info *)vi->codec_setup;
  _ogg_bzero(info,sizeof(*info));

  if(oggpack_read(opb,1))
    info->submaps=(ogg_int16_t)oggpack_read(opb,4)+1;
  else
    info->submaps=1;

  if(oggpack_read(opb,1)){
    info->coupling_steps=(ogg_int16_t)oggpack_read(opb,8)+1;
    info->coupling=
      _ogg_alloc(DEC_STACK,info->coupling_steps*sizeof(*info->coupling));
    if(!info->coupling)goto err_out;

    for(i=0;i<info->coupling_steps;i++){
      ogg_int32_t testM=oggpack_read(opb,ilog(vi->channels));
      ogg_int32_t testA=oggpack_read(opb,ilog(vi->channels));
      info->coupling[i].mag=(ogg_uint16_t)testM;
      info->coupling[i].ang=(ogg_uint16_t)testA;

      if(testM<0 ||
         testA<0 ||
         testM==testA ||
         testM>=vi->channels ||
         testA>=vi->channels) goto err_out;
    }

  }

  if(oggpack_read(opb,2)>0)goto err_out; /* 2,3:reserved */

  if(info->submaps>1){
    info->chmuxlist=_ogg_alloc(DEC_STACK,sizeof(*info->chmuxlist)*vi->channels);
    if(!info->chmuxlist)goto err_out;
    for(i=0;i<vi->channels;i++){
      info->chmuxlist[i]=(ogg_uint16_t)oggpack_read(opb,4);
      if(info->chmuxlist[i]>=info->submaps)goto err_out;
    }
  }

  info->submaplist=_ogg_alloc(DEC_STACK,sizeof(*info->submaplist)*info->submaps);
  if(!info->submaplist)goto err_out;
  for(i=0;i<info->submaps;i++){
    oggpack_read(opb,8);	/* time submap: unused */
    info->submaplist[i].floor=(ogg_int16_t)oggpack_read(opb,8);
    if(info->submaplist[i].floor>=ci->floors)goto err_out;
    info->submaplist[i].residue=(ogg_int16_t)oggpack_read(opb,8);
    if(info->submaplist[i].residue>=ci->residues)goto err_out;
  }

  return 0;

 err_out:
  return -1;
}

ogg_int16_t mapping_inverse(vorbis_dsp_state *vd,vorbis_info_mapping *info){
  vorbis_info          *vi=vd->vi;
  codec_setup_info     *ci=(codec_setup_info *)vi->codec_setup;

  ogg_int16_t           i,j;
  ogg_int16_t           n=(ogg_int16_t)ci->blocksizes[vd->W];

  ogg_int32_t *pcmbundle[MAXCH];
  ogg_int16_t  zerobundle[MAXCH];
  ogg_int16_t  nonzero[MAXCH];
  ogg_int32_t *floormemo[MAXCH];

  /* recover the spectral envelope; store it in the PCM vector for now */
  for(i=0;i<vi->channels;i++){
    ogg_int16_t submap=0;
    ogg_int16_t floorno;

    if(info->submaps>1)
      submap=info->chmuxlist[i];
    floorno=info->submaplist[submap].floor;

    if(ci->floor_type[floorno]){
      /* floor 1 */
      floormemo[i]=floor1_inverse1(vd,ci->floor_param[floorno],vd->floormemo[i]);
    }else{
      /* floor 0 */
      floormemo[i]=floor0_inverse1(vd,ci->floor_param[floorno],vd->floormemo[i]);
    }

    if(floormemo[i])
      nonzero[i]=1;
    else
      nonzero[i]=0;
    _ogg_bzero(vd->work[i],sizeof(*vd->work[i])*(n/2));
  }

  /* channel coupling can 'dirty' the nonzero listing */
  for(i=0;i<info->coupling_steps;i++){
    if(nonzero[info->coupling[i].mag] ||
       nonzero[info->coupling[i].ang]){
      nonzero[info->coupling[i].mag]=1;
      nonzero[info->coupling[i].ang]=1;
    }
  }

  /* recover the residue into our working vectors */
  for(i=0;i<info->submaps;i++){
    ogg_int16_t ch_in_bundle=0;
    for(j=0;j<vi->channels;j++){
      if(!info->chmuxlist || info->chmuxlist[j]==i){
        if(nonzero[j])
          zerobundle[ch_in_bundle]=1;
        else
          zerobundle[ch_in_bundle]=0;
        pcmbundle[ch_in_bundle++]=vd->work[j];
      }
    }

    res_inverse(vd,ci->residue_param+info->submaplist[i].residue,
                pcmbundle,zerobundle,ch_in_bundle);
  }

  /* channel coupling */
  for(i=info->coupling_steps-1;i>=0;i--){
    ogg_int32_t *pcmM=vd->work[info->coupling[i].mag];
    ogg_int32_t *pcmA=vd->work[info->coupling[i].ang];
#ifndef OGGV_HOST
    ogg_couple(pcmM,pcmA,n/2);	/* OGGV_misca.asm, the same */
    continue;
#endif

    for(j=0;j<n/2;j++){
      ogg_int32_t mag=pcmM[j];
      ogg_int32_t ang=pcmA[j];

      if(mag>0)
        if(ang>0){
          pcmM[j]=mag;
          pcmA[j]=mag-ang;
        }else{
          pcmA[j]=mag;
          pcmM[j]=mag+ang;
        }
      else
        if(ang>0){
          pcmM[j]=mag;
          pcmA[j]=mag+ang;
        }else{
          pcmA[j]=mag;
          pcmM[j]=mag-ang;
        }
    }
  }

  /* compute and apply spectral envelope */
  for(i=0;i<vi->channels;i++){
    ogg_int32_t *pcm=vd->work[i];
    ogg_int16_t submap=0;
    ogg_int16_t floorno;

    if(info->submaps>1)
      submap=info->chmuxlist[i];
    floorno=info->submaplist[submap].floor;

    if(ci->floor_type[floorno]){
      /* floor 1 */
      floor1_inverse2(vd,ci->floor_param[floorno],floormemo[i],pcm);
    }else{
      /* floor 0 */
      floor0_inverse2(vd,ci->floor_param[floorno],floormemo[i],pcm);
    }
  }

  /* transform the PCM data; takes PCM vector, vb; modifies PCM vector */
  /* only MDCT right now.... */
  for(i=0;i<vi->channels;i++)
    mdct_backward(n,vd->work[i]);

  /* all done! */
  return(0);
}
