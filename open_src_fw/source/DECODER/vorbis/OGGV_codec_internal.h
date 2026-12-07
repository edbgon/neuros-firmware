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

 function: libvorbis codec headers

 ********************************************************************/

#ifndef _V_CODECI_H_
#define _V_CODECI_H_

#define CHUNKSIZE 1024

#include "OGGV_codebook.h"
#include "OGGV_ivorbiscodec.h"

#define VI_TRANSFORMB 1
#define VI_WINDOWB 1
#define VI_TIMEB 1
#define VI_FLOORB 2
#define VI_RESB 3
#define VI_MAPB 1

typedef void vorbis_info_floor;

/* vorbis_dsp_state buffers the current vorbis audio
   analysis/synthesis state.  The DSP state belongs to a specific
   logical bitstream ****************************************************/
struct vorbis_dsp_state{
  vorbis_info    *vi;
  oggpack_buffer  opb;

  ogg_int32_t    *codetemp;
  ogg_int32_t   **work;
  ogg_int32_t   **mdctright;
  ogg_int32_t    *floormemo[2];  /* bobris: floor scratch per channel (was alloca) */
  ogg_int16_t     out_begin;
  ogg_int16_t     out_end;

  ogg_int32_t lW;
  ogg_int32_t W;

  ogg_int64_t granulepos;
  ogg_int64_t sequence;
  ogg_int64_t sample_count;

};


/* Floor backend generic *****************************************/

extern vorbis_info_floor *floor0_info_unpack(vorbis_info *,oggpack_buffer *);
extern void floor0_free_info(vorbis_info_floor *);
extern ogg_int16_t floor0_memosize(vorbis_info_floor *);
extern ogg_int32_t *floor0_inverse1(struct vorbis_dsp_state *,
				    vorbis_info_floor *,ogg_int32_t *);
extern ogg_int16_t floor0_inverse2 (struct vorbis_dsp_state *,
				    vorbis_info_floor *,
				    ogg_int32_t *buffer,ogg_int32_t *);

extern vorbis_info_floor *floor1_info_unpack(vorbis_info *,oggpack_buffer *);
extern void floor1_free_info(vorbis_info_floor *);
extern ogg_int16_t floor1_memosize(vorbis_info_floor *);
extern ogg_int32_t *floor1_inverse1(struct vorbis_dsp_state *,
				    vorbis_info_floor *,ogg_int32_t *);
extern ogg_int16_t floor1_inverse2 (struct vorbis_dsp_state *,
				    vorbis_info_floor *,
				    ogg_int32_t *buffer,ogg_int32_t *);

typedef struct{
  ogg_int16_t  order;
  ogg_int32_t  rate;
  ogg_int32_t  barkmap;

  ogg_int16_t  ampbits;
  ogg_int16_t  ampdB;

  ogg_int16_t  numbooks; /* <= 16 */
  ogg_int16_t  books[16];

} vorbis_info_floor0;

typedef struct{
  ogg_int16_t  class_dim;        /* 1 to 8 */
  ogg_int16_t  class_subs;       /* 0,1,2,3 (bits: 1<<n poss) */
  ogg_uint16_t class_book;       /* subs ^ dim entries */
  ogg_uint16_t class_subbook[8]; /* [VIF_CLASS][subs] */
} floor1class;  

typedef struct{
  floor1class  *class;          /* [VIF_CLASS] */
  ogg_int16_t  *partitionclass; /* [VIF_PARTS]; 0 to 15 */
  ogg_uint16_t *postlist;       /* [VIF_POSIT+2]; first two implicit */ 
  ogg_int16_t  *forward_index;  /* [VIF_POSIT+2]; */
  ogg_int16_t  *hineighbor;     /* [VIF_POSIT]; */
  ogg_int16_t  *loneighbor;     /* [VIF_POSIT]; */

  ogg_int16_t   partitions;     /* 0 to 31 */
  ogg_int16_t   posts;
  ogg_int16_t   mult;           /* 1 2 3 or 4 */ 

} vorbis_info_floor1;

/* Residue backend generic *****************************************/

typedef struct vorbis_info_residue{
  ogg_int16_t   type;
  ogg_uint16_t *stagemasks;
  ogg_uint16_t *stagebooks;

/* block-partitioned VQ coded straight residue */
  ogg_int32_t begin;
  ogg_int32_t end;

  /* first stage (lossless partitioning) */
  ogg_int16_t  grouping;         /* group n vectors per partition */
  ogg_int16_t  partitions;       /* possible codebooks for a partition */
  ogg_uint16_t groupbook;        /* huffbook for partitioning */
  ogg_int16_t  stages;
} vorbis_info_residue;

extern ogg_int16_t res_unpack(vorbis_info_residue *info,
		      vorbis_info *vi,oggpack_buffer *opb);
extern ogg_int16_t res_inverse(vorbis_dsp_state *,vorbis_info_residue *info,
		       ogg_int32_t **in,ogg_int16_t *nonzero,ogg_int16_t ch);

/* mode ************************************************************/
typedef struct {
  ogg_uint16_t blockflag;
  ogg_uint16_t mapping;
} vorbis_info_mode;

/* Mapping backend generic *****************************************/
typedef struct coupling_step{
  ogg_uint16_t mag;
  ogg_uint16_t ang;
} coupling_step;

typedef struct submap{
  ogg_int16_t floor;
  ogg_int16_t residue;
} submap;

typedef struct vorbis_info_mapping{
  ogg_int16_t    submaps; 
  
  ogg_uint16_t  *chmuxlist;
  submap        *submaplist;

  ogg_int16_t    coupling_steps;
  coupling_step *coupling;
} vorbis_info_mapping;

extern ogg_int16_t mapping_info_unpack(vorbis_info_mapping *,vorbis_info *,
			       oggpack_buffer *);
extern ogg_int16_t mapping_inverse(struct vorbis_dsp_state *,
				   vorbis_info_mapping *);

/* codec_setup_info contains all the setup information specific to the
   specific compression/decompression mode in progress (eg,
   psychoacoustic settings, channel setup, options, codebook
   etc).  
*********************************************************************/

typedef struct codec_setup_info {

  /* Vorbis supports only short and ogg_int32_t blocks, but allows the
     encoder to choose the sizes */

  ogg_int32_t blocksizes[2];

  /* modes are the primary means of supporting on-the-fly different
     blocksizes, different channel mappings (LR or M/A),
     different residue backends, etc.  Each mode consists of a
     blocksize flag and a mapping (aogg_int32_t with the mapping setup */

  ogg_int16_t        modes;
  ogg_int16_t        maps;
  ogg_int16_t        floors;
  ogg_int16_t        residues;
  ogg_int16_t        books;

  vorbis_info_mode       *mode_param;
  vorbis_info_mapping    *map_param;
  ogg_int16_t            *floor_type;
  vorbis_info_floor     **floor_param;
  vorbis_info_residue    *residue_param;
  codebook               *book_param;

} codec_setup_info;

extern vorbis_dsp_state *vorbis_dsp_create(vorbis_info *vi);
extern void             vorbis_shutdown();
extern ogg_int16_t      vorbis_dsp_headerin(vorbis_info *vi,ogg_packet *op);

extern ogg_int16_t      vorbis_dsp_restart(vorbis_dsp_state *v);
extern ogg_int16_t      vorbis_dsp_synthesis(vorbis_dsp_state *vd,
					     ogg_packet *op,
					     ogg_int16_t decodep);
extern ogg_int16_t      vorbis_dsp_pcmout(vorbis_dsp_state *v,
					  ogg_int16_t *pcm,
					  int framesplit,
					  ogg_int16_t samples);
extern ogg_int16_t      vorbis_dsp_read(vorbis_dsp_state *v,
					ogg_int16_t samples);
extern ogg_int32_t      vorbis_packet_blocksize(vorbis_info *vi,
						ogg_packet *op);



#endif
