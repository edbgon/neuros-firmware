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

 function: PCM data vector blocking, windowing and dis/reassembly

  bobris 2026: ported from Tremor's lowmem branch (dsp.c) to the Neuros,
  with the interface of the firmware's glue (OGGV_neuros.c):
  - vorbis_dsp_pcmout(v, pcm, framesplit, samples) writes planar
    output, left at pcm[0..], right at pcm[framesplit..]; a mono stream
    goes to both (the pipe is always stereo);
  - 64-bit positions are hi/lo pairs (OGGV_misc.h);
  - memory from heap stack 1, including the per-channel floor scratch
    and the codebook scratch vector (sized by the setup).
  Replaces OGGV_dsp.obj of Neuros's closed ogg.lib.

 ********************************************************************/

#include "OGGV_ogg.h"
#include "OGGV_mdct.h"
#include "OGGV_ivorbiscodec.h"
#include "OGGV_codec_internal.h"
#include "OGGV_misc.h"
#include "OGGV_tables.h"

#define DEC_STACK 1

static ogg_int16_t is_unset(ogg_int64_t a){	/* == -1 */
  return a.hi==-1 && a.lo==0xffffffffUL;
}

ogg_int16_t vorbis_dsp_restart(vorbis_dsp_state *v){
  if(!v)return -1;
  {
    vorbis_info *vi=v->vi;
    codec_setup_info *ci;

    if(!vi)return -1;
    ci=vi->codec_setup;
    if(!ci)return -1;

    v->out_end=-1;
    v->out_begin=-1;

    v->granulepos=set64_int(-1);
    v->sequence=set64_int(-1);
    v->sample_count=set64_int(-1);
  }
  return 0;
}

vorbis_dsp_state *vorbis_dsp_create(vorbis_info *vi){
  ogg_int16_t i,maxdim=1,maxmemo=1;

  vorbis_dsp_state *v=_ogg_calloc(DEC_STACK,sizeof(*v));
  codec_setup_info *ci=(codec_setup_info *)vi->codec_setup;
  if(!v || !ci)return 0;

  v->vi=vi;

  /* scratch sizes: the largest codebook dimension, the largest floor */
  for(i=0;i<ci->books;i++)
    if(ci->book_param[i].dim>maxdim)maxdim=(ogg_int16_t)ci->book_param[i].dim;
  for(i=0;i<ci->floors;i++){
    ogg_int16_t m=ci->floor_type[i]?floor1_memosize(ci->floor_param[i])
                                   :floor0_memosize(ci->floor_param[i]);
    if(m>maxmemo)maxmemo=m;
  }
  v->codetemp=_ogg_alloc(DEC_STACK,maxdim*sizeof(*v->codetemp));

  v->work=(ogg_int32_t **)_ogg_alloc(DEC_STACK,vi->channels*sizeof(*v->work));
  v->mdctright=(ogg_int32_t **)_ogg_alloc(DEC_STACK,vi->channels*sizeof(*v->mdctright));
  if(!v->codetemp || !v->work || !v->mdctright)return 0;
  for(i=0;i<vi->channels;i++){
    v->work[i]=(ogg_int32_t *)_ogg_calloc(DEC_STACK,(ci->blocksizes[1]>>1)*
                                          sizeof(*v->work[i]));
    v->mdctright[i]=(ogg_int32_t *)_ogg_calloc(DEC_STACK,(ci->blocksizes[1]>>2)*
                                               sizeof(*v->mdctright[i]));
    v->floormemo[i]=(ogg_int32_t *)_ogg_alloc(DEC_STACK,maxmemo*sizeof(*v->floormemo[i]));
    if(!v->work[i] || !v->mdctright[i] || !v->floormemo[i])return 0;
  }

  v->lW=0; /* previous window size */
  v->W=0;  /* current window size */

  vorbis_dsp_restart(v);
  return v;
}

static const ogg_uint16_t *_vorbis_window(ogg_int32_t left){
  if(left==32)  return vwin64;
  if(left==64)  return vwin128;
  if(left==128) return vwin256;
  if(left==256) return vwin512;
  if(left==512) return vwin1024;
  if(left==1024)return vwin2048;
  if(left==2048)return vwin4096;
  return(0);
}

/* pcm==0 indicates we just want the pending samples, no more */
ogg_int16_t vorbis_dsp_pcmout(vorbis_dsp_state *v,ogg_int16_t *pcm,
                              int framesplit,ogg_int16_t samples){
  vorbis_info *vi=v->vi;
  codec_setup_info *ci=(codec_setup_info *)vi->codec_setup;
  if(v->out_begin>-1 && v->out_begin<v->out_end){
    ogg_int16_t n=v->out_end-v->out_begin;
    if(pcm){
      ogg_int16_t i;
      if(n>samples)n=samples;
      for(i=0;i<vi->channels;i++)
        mdct_unroll_lap((ogg_int16_t)ci->blocksizes[0],(ogg_int16_t)ci->blocksizes[1],
                        (ogg_int16_t)v->lW,(ogg_int16_t)v->W,v->work[i],v->mdctright[i],
                        _vorbis_window(ci->blocksizes[0]>>1),
                        _vorbis_window(ci->blocksizes[1]>>1),
                        pcm+i*framesplit,
                        v->out_begin,v->out_begin+n);
      if(vi->channels==1)
        for(i=0;i<n;i++)pcm[framesplit+i]=pcm[i];
    }
    return(n);
  }
  return(0);
}

ogg_int16_t vorbis_dsp_read(vorbis_dsp_state *v,ogg_int16_t s){
  if(s && v->out_begin+s>v->out_end)return(OV_EINVAL);
  v->out_begin+=s;
  return(0);
}

ogg_int32_t vorbis_packet_blocksize(vorbis_info *vi,ogg_packet *op){
  codec_setup_info     *ci=(codec_setup_info *)vi->codec_setup;
  oggpack_buffer       opb;
  ogg_int32_t          mode;
  ogg_int16_t          modebits=0;
  ogg_int16_t          v=ci->modes;

  oggpack_readinit(&opb,op->packet);

  /* Check the packet type */
  if(oggpack_read(&opb,1)!=0){
    /* Oops.  This is not an audio data packet */
    return(OV_ENOTAUDIO);
  }

  while(v>1){
    modebits++;
    v>>=1;
  }

  /* read our mode and pre/post windowsize */
  mode=oggpack_read(&opb,modebits);
  if(mode==-1)return(OV_EBADPACKET);
  return(ci->blocksizes[ci->mode_param[mode].blockflag]);
}


static ogg_int16_t ilog(ogg_uint32_t v){
  ogg_int16_t ret=0;
  if(v)--v;
  while(v){
    ret++;
    v>>=1;
  }
  return(ret);
}

ogg_int16_t vorbis_dsp_synthesis(vorbis_dsp_state *vd,ogg_packet *op,
                                 ogg_int16_t decodep){
  vorbis_info          *vi=vd->vi;
  codec_setup_info     *ci=(codec_setup_info *)vi->codec_setup;
  ogg_int32_t           mode;
  ogg_int16_t           i;
  ogg_int32_t           step;

  oggpack_readinit(&vd->opb,op->packet);

  /* Check the packet type */
  if(oggpack_read(&vd->opb,1)!=0){
    /* Oops.  This is not an audio data packet */
    return OV_ENOTAUDIO ;
  }

  /* read our mode and pre/post windowsize */
  mode=oggpack_read(&vd->opb,ilog(ci->modes));
  if(mode==-1 || mode>=ci->modes) return OV_EBADPACKET;

  /* shift information we still need from last window */
  vd->lW=vd->W;
  vd->W=ci->mode_param[mode].blockflag;
  for(i=0;i<vi->channels;i++)
    mdct_shift_right((ogg_int16_t)ci->blocksizes[vd->lW],vd->work[i],vd->mdctright[i]);

  if(vd->W){
    ogg_int32_t temp;
    oggpack_read(&vd->opb,1);
    temp=oggpack_read(&vd->opb,1);
    if(temp==-1) return OV_EBADPACKET;
  }

  step=ci->blocksizes[vd->lW]/4+ci->blocksizes[vd->W]/4;

  /* packet decode and portions of synthesis that rely on only this block */
  if(decodep){
    mapping_inverse(vd,ci->map_param+ci->mode_param[mode].mapping);

    if(vd->out_begin==-1){
      vd->out_begin=0;
      vd->out_end=0;
    }else{
      vd->out_begin=0;
      vd->out_end=(ogg_int16_t)step;
    }
  }

  /* track the frame number... This is for convenience, but also
     making sure our last packet doesn't end with added padding.

     This is not foolproof!  It will be confused if we begin
     decoding at the last page after a seek or hole.  In that case,
     we don't have a starting point to judge where the last frame
     is.  For this reason, vorbisfile will always try to make sure
     it reads the last two marked pages in proper sequence */

  /* if we're out of sequence, dump granpos tracking until we sync back up */
  if(is_unset(vd->sequence) || cmp64_64(add64_int(vd->sequence,4),op->packetno)){
    /* out of sequence; lose count */
    vd->granulepos=set64_int(-1);
    vd->sample_count=set64_int(-1);
  }

  vd->sequence=add64_int(op->packetno,-3);

  if(is_unset(vd->sample_count)){
    vd->sample_count=set64_int(0);
  }else{
    vd->sample_count=add64_int(vd->sample_count,step);
  }

  if(is_unset(vd->granulepos)){
    if(!is_unset(op->granulepos)){ /* only set if we have a
                                      position to set to */

      vd->granulepos=op->granulepos;

      /* is this a short page? */
      if(cmp64_64(vd->sample_count,vd->granulepos)>0){
        ogg_int32_t extra=(ogg_int32_t)(vd->sample_count.lo-vd->granulepos.lo);
        /* corner case; if this is both the first and last audio page,
           then spec says the end is cut, not beginning */
        if(op->e_o_s){
          /* trim the end */
          /* no preceeding granulepos; assume we started at zero (we'd
             have to in a short single-page stream) */
          /* granulepos could be -1 due to a seek, but that would result
             in a long coun t, not short count */

          vd->out_end-=(ogg_int16_t)extra;
        }else{
          /* trim the beginning */
          vd->out_begin+=(ogg_int16_t)extra;
          if(vd->out_begin>vd->out_end)
            vd->out_begin=vd->out_end;
        }

      }

    }
  }else{
    vd->granulepos=add64_int(vd->granulepos,step);
    if(!is_unset(op->granulepos) && cmp64_64(vd->granulepos,op->granulepos)){

      if(cmp64_64(vd->granulepos,op->granulepos)>0){
        ogg_int32_t extra=(ogg_int32_t)(vd->granulepos.lo-op->granulepos.lo);

        if(extra)
          if(op->e_o_s){
            /* partial last frame.  Strip the extra samples off */
            vd->out_end-=(ogg_int16_t)extra;
          } /* else {Shouldn't happen *unless* the bitstream is out of
               spec.  Either way, believe the bitstream } */
      } /* else {Shouldn't happen *unless* the bitstream is out of
           spec.  Either way, believe the bitstream } */
      vd->granulepos=op->granulepos;
    }
  }

  return(0);
}
