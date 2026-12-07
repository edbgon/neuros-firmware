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

 function: maintain the info structure, info <-> header packets

  bobris 2026: ported from Tremor's lowmem branch (info.c) to the
  Neuros, with the interface the firmware's glue (OGGV_neuros.c) uses:
  no comment structure (the comment packet is only checked: it can hold
  cover art far larger than the decoder's memory), headerin returns 1
  once all three headers are in, all decoder memory comes from heap
  stack 1 and is given back at once by vorbis_shutdown. Replaces
  OGGV_info.obj of Neuros's closed ogg.lib.

 ********************************************************************/

#include "OGGV_ogg.h"
#include "OGGV_ivorbiscodec.h"
#include "OGGV_codec_internal.h"
#include "OGGV_codebook.h"
#include "OGGV_misc.h"

#define DEC_STACK 1		/* heap stack of the decoder (OGGV_misc.c) */

/* blocksize 0 is guaranteed to be short, 1 is guarantted to be long.
   They may be equal, but short will never ge greater than long */
ogg_int16_t vorbis_info_blocksize(vorbis_info *vi,ogg_int16_t zo){
  codec_setup_info *ci = (codec_setup_info *)vi->codec_setup;
  return ci ? (ogg_int16_t)ci->blocksizes[zo] : -1;
}

/* used by synthesis, which has a full, alloced vi; nonzero = no memory */
int vorbis_info_init(vorbis_info *vi){
  _ogg_bzero(vi,sizeof(*vi));
  vi->codec_setup=(codec_setup_info *)_ogg_calloc(DEC_STACK,sizeof(codec_setup_info));
  return vi->codec_setup ? 0 : -1;
}

/* all decoder memory (setup, books, dsp state) at once */
void vorbis_shutdown(void){
  _ogg_ripcord(DEC_STACK);
}

/* Header packing/unpacking ********************************************/

static ogg_int16_t _vorbis_unpack_info(vorbis_info *vi,oggpack_buffer *opb){
  codec_setup_info     *ci=(codec_setup_info *)vi->codec_setup;
  if(!ci)return(OV_EFAULT);

  vi->version=(ogg_int16_t)oggpack_read(opb,32);
  if(vi->version!=0)return(OV_EVERSION);

  vi->channels=(ogg_int16_t)oggpack_read(opb,8);
  vi->rate=oggpack_read(opb,32);

  vi->bitrate_upper=oggpack_read(opb,32);
  vi->bitrate_nominal=oggpack_read(opb,32);
  vi->bitrate_lower=oggpack_read(opb,32);

  ci->blocksizes[0]=1L<<oggpack_read(opb,4);
  ci->blocksizes[1]=1L<<oggpack_read(opb,4);

  if(vi->rate>=64000 || ci->blocksizes[1]>4096)goto err_out;	/* LIMIT_TO_64kHz */
  if(vi->rate<1)goto err_out;
  if(vi->channels<1 || vi->channels>2)goto err_out;	/* the player is stereo */
  if(ci->blocksizes[0]<64)goto err_out;
  if(ci->blocksizes[1]<ci->blocksizes[0])goto err_out;

  if(oggpack_read(opb,1)!=1)goto err_out; /* EOP check */

  return(0);
 err_out:
  vi->rate=0;
  return(OV_EBADHEADER);
}

/* all of the real encoding details are here.  The modes, books,
   everything */
static ogg_int16_t _vorbis_unpack_books(vorbis_info *vi,oggpack_buffer *opb){
  codec_setup_info     *ci=(codec_setup_info *)vi->codec_setup;
  ogg_int16_t i;
  if(!ci)return(OV_EFAULT);

  /* codebooks */
  ci->books=(ogg_int16_t)oggpack_read(opb,8)+1;
  ci->book_param=(codebook *)_ogg_calloc(DEC_STACK,ci->books*sizeof(*ci->book_param));
  if(!ci->book_param)goto err_out;
  for(i=0;i<ci->books;i++)
    if(vorbis_book_unpack(opb,ci->book_param+i))goto err_out;

  /* time backend settings, not actually used */
  i=(ogg_int16_t)oggpack_read(opb,6);
  for(;i>=0;i--)
    if(oggpack_read(opb,16)!=0)goto err_out;

  /* floor backend settings */
  ci->floors=(ogg_int16_t)oggpack_read(opb,6)+1;
  ci->floor_param=_ogg_alloc(DEC_STACK,sizeof(*ci->floor_param)*ci->floors);
  ci->floor_type=_ogg_alloc(DEC_STACK,sizeof(*ci->floor_type)*ci->floors);
  if(!ci->floor_param || !ci->floor_type)goto err_out;
  for(i=0;i<ci->floors;i++){
    ci->floor_type[i]=(ogg_int16_t)oggpack_read(opb,16);
    if(ci->floor_type[i]<0 || ci->floor_type[i]>=VI_FLOORB)goto err_out;
    if(ci->floor_type[i])
      ci->floor_param[i]=floor1_info_unpack(vi,opb);
    else
      ci->floor_param[i]=floor0_info_unpack(vi,opb);
    if(!ci->floor_param[i])goto err_out;
  }

  /* residue backend settings */
  ci->residues=(ogg_int16_t)oggpack_read(opb,6)+1;
  ci->residue_param=_ogg_alloc(DEC_STACK,sizeof(*ci->residue_param)*ci->residues);
  if(!ci->residue_param)goto err_out;
  for(i=0;i<ci->residues;i++)
    if(res_unpack(ci->residue_param+i,vi,opb))goto err_out;

  /* map backend settings */
  ci->maps=(ogg_int16_t)oggpack_read(opb,6)+1;
  ci->map_param=_ogg_alloc(DEC_STACK,sizeof(*ci->map_param)*ci->maps);
  if(!ci->map_param)goto err_out;
  for(i=0;i<ci->maps;i++){
    if(oggpack_read(opb,16)!=0)goto err_out;
    if(mapping_info_unpack(ci->map_param+i,vi,opb))goto err_out;
  }

  /* mode settings */
  ci->modes=(ogg_int16_t)oggpack_read(opb,6)+1;
  ci->mode_param=
    (vorbis_info_mode *)_ogg_alloc(DEC_STACK,ci->modes*sizeof(*ci->mode_param));
  if(!ci->mode_param)goto err_out;
  for(i=0;i<ci->modes;i++){
    ci->mode_param[i].blockflag=(ogg_uint16_t)oggpack_read(opb,1);
    if(oggpack_read(opb,16))goto err_out;
    if(oggpack_read(opb,16))goto err_out;
    ci->mode_param[i].mapping=(ogg_uint16_t)oggpack_read(opb,8);
    if(ci->mode_param[i].mapping>=ci->maps)goto err_out;
  }

  if(oggpack_read(opb,1)!=1)goto err_out; /* top level EOP check */

  return(1);	/* all three headers in */
 err_out:
  return(OV_EBADHEADER);
}

/* The Vorbis header is in three packets; the initial small packet in
   the first page that identifies basic parameters, a second packet
   with bitstream comments and a third packet that holds the
   codebook. Returns <0 on error, 0 for a header that was taken, 1
   when all are in. */

ogg_int16_t vorbis_dsp_headerin(vorbis_info *vi,ogg_packet *op){
  oggpack_buffer opb;
  static const char vorbis[6]={'v','o','r','b','i','s'};
  ogg_int16_t packtype,i;

  if(!op)return(OV_EBADHEADER);
  oggpack_readinit(&opb,op->packet);

  /* Which of the three types of header is this? */
  /* Also verify header-ness, vorbis */
  packtype=(ogg_int16_t)oggpack_read(&opb,8);
  for(i=0;i<6;i++)
    if(oggpack_read(&opb,8)!=vorbis[i])return(OV_ENOTVORBIS);

  if(packtype==0x01){ /* least significant *bit* is read first */
    if(!op->b_o_s)return(OV_EBADHEADER);	/* not the initial packet */
    if(vi->rate!=0)return(OV_EBADHEADER);	/* info header seen already */
    return(_vorbis_unpack_info(vi,&opb));
  }
  if(packtype==0x03){ /* comments: not kept */
    if(vi->rate==0)return(OV_EBADHEADER);
    return(0);
  }
  if(packtype==0x05){
    if(vi->rate==0)return(OV_EBADHEADER);
    return(_vorbis_unpack_books(vi,&opb));
  }
  return(OV_EBADHEADER);	/* not a valid vorbis header type */
}
