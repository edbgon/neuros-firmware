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

 function: floor backend 0 implementation (LSP)

  bobris 2026: ported from Tremor's lowmem branch (floor0.c) to the
  Neuros (16-bit int): every variable has its size spelled out and
  products that can pass 16 bits are done in 32 bits; Tremor's 64-bit
  MULT32/MULT31 are an exact high-word multiply (mul32hi); the curve
  multiply uses floor 1's mantissa/shift form of the dB table
  (OGGV_tables.c) instead of the 32-bit table; the LSP cosines are a
  temporary on heap stack 0 (was alloca); barklook is padded so the
  lookups past its end that Tremor does for very high rates stay in it.
  Floor 0 is used by Vorbis encoders from before 1.0 (2001).

 ********************************************************************/

#include "OGGV_ogg.h"
#include "OGGV_ivorbiscodec.h"
#include "OGGV_codec_internal.h"
#include "OGGV_codebook.h"
#include "OGGV_misc.h"
#include "OGGV_tables.h"
#include "OGGV_lsp_lookup.h"

#define DEC_STACK 1
#define TMP_STACK 0
#define LSP_FRACBITS 14

/*************** 32-bit helpers ********************/

/* (x * y) >> 32 of the 64-bit product, exactly (Tremor's MULT32) */
static ogg_int32_t mul32hi(ogg_int32_t x, ogg_int32_t y){
  ogg_int16_t  neg=(ogg_int16_t)((x<0)!=(y<0));
  ogg_uint32_t u=x<0?(ogg_uint32_t)0-(ogg_uint32_t)x:(ogg_uint32_t)x;
  ogg_uint32_t v=y<0?(ogg_uint32_t)0-(ogg_uint32_t)y:(ogg_uint32_t)y;
  ogg_uint32_t a=u>>16,b=u&0xffffUL,c=v>>16,d=v&0xffffUL;
  ogg_uint32_t bd=b*d,ad=a*d,bc=b*c,ac=a*c;
  ogg_uint32_t mid=(bd>>16)+(ad&0xffffUL)+(bc&0xffffUL);
  ogg_uint32_t lo=(mid<<16)|(bd&0xffffUL);
  ogg_uint32_t hi=ac+(ad>>16)+(bc>>16)+(mid>>16);
  if(neg){
    lo=~lo+1;
    hi=~hi+(lo==0);
  }
  return (ogg_int32_t)hi;
}

#define MULT32(x,y) mul32hi((x),(y))
#define MULT31(x,y) (mul32hi((x),(y))<<1)

/* (d * fromdB[y]) >> 15 with the dB table as mantissa and shift (the same
   as FROMDB in OGGV_floor1.c) */
static ogg_int32_t fromdb_mul(ogg_int32_t d, ogg_int16_t y){
  ogg_int16_t  hi=(ogg_int16_t)(d>>16);
  ogg_uint16_t lo=(ogg_uint16_t)d;
  ogg_uint16_t m=FLOOR_m[y];
  ogg_int16_t  sh=FLOOR_s[y];
  ogg_int32_t  him=_lsmpy(hi,(ogg_int16_t)(m>>1)) + (hi & -(ogg_int16_t)(m&1));
  ogg_uint32_t lom=(ogg_uint32_t)lo*(ogg_uint32_t)m;
  if(sh<0)  return (him + (ogg_int32_t)(lom>>16)) >> -sh;
  if(sh<=16)return (ogg_int32_t)(((ogg_uint32_t)him<<sh) + (lom>>(16-sh)));
  return (ogg_int32_t)(((ogg_uint32_t)him<<sh) + (lom<<(sh-16)));
}

/*************** LSP decode ********************/

/* interpolated 1./sqrt(p) where .5 <= a < 1. (.100000... to .111111...) in
   16.16 format; returns in m.8 format */
static const ogg_int32_t ADJUST_SQRT2[2]={8192,5792};
static ogg_int32_t vorbis_invsqlook_i(ogg_int32_t a,ogg_int32_t e){
  ogg_int16_t i=(ogg_int16_t)((a&0x7fff)>>(INVSQ_LOOKUP_I_SHIFT-1));
  ogg_int32_t d=a&INVSQ_LOOKUP_I_MASK;                       /*  0.10 */
  ogg_int32_t val=INVSQ_LOOKUP_I[i]-                         /*  1.16 */
    (((ogg_int32_t)INVSQ_LOOKUP_IDel[i]*d)>>INVSQ_LOOKUP_I_SHIFT);
  val*=ADJUST_SQRT2[e&1];
  e=(e>>1)+21;
  return(val>>e);
}

/* the dB lookup as an index into the dB table: -1 for silence */
static ogg_int16_t vorbis_fromdBindex(ogg_int32_t a){
  if(a>0) return 255;                  /* 0x7fffffff, the last entry */
  if(a<-(140L<<12)) return -1;
  return (ogg_int16_t)(((a+(140L<<12))*467)>>20);
}

/* interpolated lookup based cos function, domain 0 to PI only */
/* a is in 0.16 format, where 0==0, 2^^16-1==PI, return 0.14 */
static ogg_int32_t vorbis_coslook_i(ogg_int32_t a){
  ogg_int16_t i=(ogg_int16_t)(a>>COS_LOOKUP_I_SHIFT);
  ogg_int32_t d=a&COS_LOOKUP_I_MASK;
  return COS_LOOKUP_I[i]- ((d*(COS_LOOKUP_I[i]-COS_LOOKUP_I[i+1]))>>
                           COS_LOOKUP_I_SHIFT);
}

/* interpolated half-wave lookup based cos function */
/* a is in 0.16 format, where 0==0, 2^^16==PI, return .LSP_FRACBITS */
static ogg_int32_t vorbis_coslook2_i(ogg_int32_t a){
  ogg_int16_t i=(ogg_int16_t)(a>>COS_LOOKUP_I_SHIFT);
  ogg_int32_t d=a&COS_LOOKUP_I_MASK;
  return ((COS_LOOKUP_I[i]<<COS_LOOKUP_I_SHIFT)-
          d*(COS_LOOKUP_I[i]-COS_LOOKUP_I[i+1]))>>
    (COS_LOOKUP_I_SHIFT-LSP_FRACBITS+14);
}

static const ogg_uint16_t barklook[54+2]={
  0,51,102,154,            206,258,311,365,
  420,477,535,594,         656,719,785,854,
  926,1002,1082,1166,      1256,1352,1454,1564,
  1683,1812,1953,2107,     2276,2463,2670,2900,
  3155,3440,3756,4106,     4493,4919,5387,5901,
  6466,7094,7798,8599,     9528,10623,11935,13524,
  15453,17775,20517,23667, 27183,31004,
  31004,31004   /* bobris: padding, see above */
};

/* used in init only; interpolate the long way */
static ogg_int32_t toBARK(ogg_int32_t n){
  ogg_int16_t i;
  for(i=0;i<54;i++)
    if(n>=barklook[i] && n<barklook[i+1])break;

  if(i==54){
    return 54L<<14;
  }else{
    return ((ogg_int32_t)i<<14)+(ogg_int32_t)(((ogg_uint32_t)(n-barklook[i])*
                     ((1UL<<31)/(ogg_uint32_t)(barklook[i+1]-barklook[i])))>>17);
  }
}

static const unsigned char MLOOP_1[64]={
   0,10,11,11, 12,12,12,12, 13,13,13,13, 13,13,13,13,
  14,14,14,14, 14,14,14,14, 14,14,14,14, 14,14,14,14,
  15,15,15,15, 15,15,15,15, 15,15,15,15, 15,15,15,15,
  15,15,15,15, 15,15,15,15, 15,15,15,15, 15,15,15,15,
};

static const unsigned char MLOOP_2[64]={
  0,4,5,5, 6,6,6,6, 7,7,7,7, 7,7,7,7,
  8,8,8,8, 8,8,8,8, 8,8,8,8, 8,8,8,8,
  9,9,9,9, 9,9,9,9, 9,9,9,9, 9,9,9,9,
  9,9,9,9, 9,9,9,9, 9,9,9,9, 9,9,9,9,
};

static const unsigned char MLOOP_3[8]={0,1,2,2,3,3,3,3};

static ogg_int16_t mloop(ogg_uint32_t x){
  ogg_int16_t shift;
  if(!(shift=MLOOP_1[(ogg_int16_t)(x>>25)]))
    if(!(shift=MLOOP_2[(ogg_int16_t)(x>>19)]))
      shift=MLOOP_3[(ogg_int16_t)(x>>16)];
  return shift;
}

static ogg_int32_t labs32(ogg_int32_t x){
  return x<0?-x:x;
}

static void vorbis_lsp_to_curve(ogg_int32_t *curve,ogg_int32_t n,ogg_int32_t ln,
                                ogg_int32_t *lsp,ogg_int16_t m,
                                ogg_int32_t amp,
                                ogg_int32_t ampoffset,
                                ogg_int32_t nyq){

  /* 0 <= m < 256 */

  /* set up for using all int later */
  ogg_int32_t i;
  ogg_int32_t ampoffseti=ampoffset*4096;
  ogg_int32_t ampi=amp;
  /* two spare entries: Tremor reads ilsp[1] and ilsp[2] for order 1 */
  ogg_int32_t *ilsp=(ogg_int32_t *)_ogg_calloc(TMP_STACK,(m+2)*sizeof(*ilsp));

  ogg_uint32_t imap= (1UL<<31) / (ogg_uint32_t)ln;
  ogg_uint32_t tBnyq1 = (ogg_uint32_t)toBARK(nyq)<<1;

  /* Besenham for frequency scale to avoid a division */
  ogg_int32_t f=0;
  ogg_int32_t fdx=n;
  ogg_int32_t fbase=nyq/fdx;
  ogg_int32_t ferr=0;
  ogg_int32_t fdy=nyq-fbase*fdx;
  ogg_int32_t map=0;

  ogg_uint32_t nextbark=(ogg_uint32_t)MULT31((ogg_int32_t)(imap>>1),(ogg_int32_t)tBnyq1);
  ogg_int32_t nextf=barklook[nextbark>>14]+(ogg_int32_t)(((nextbark&0x3fff)*
            (ogg_uint32_t)(barklook[(nextbark>>14)+1]-barklook[nextbark>>14]))>>14);

  if(!ilsp){
    _ogg_bzero(curve,sizeof(*curve)*n);
    return;
  }

  /* lsp is in 8.24, range 0 to PI; coslook wants it in .16 0 to 1*/
  for(i=0;i<m;i++){
    ogg_int32_t val=MULT32(lsp[i],0x517cc2);

    /* safeguard against a malicious stream */
    if(val<0 || (val>>COS_LOOKUP_I_SHIFT)>=COS_LOOKUP_I_SZ){
      _ogg_bzero(curve,sizeof(*curve)*n);
      _ogg_free(ilsp);
      return;
    }

    ilsp[i]=vorbis_coslook_i(val);
  }

  i=0;
  while(i<n){
    ogg_int16_t j;
    ogg_uint32_t pi=46341; /* 2**-.5 in 0.16 */
    ogg_uint32_t qi=46341;
    ogg_int32_t qexp=0;
    ogg_int16_t shift;
    ogg_int32_t wi;
    ogg_int16_t db;

    wi=vorbis_coslook2_i((ogg_int32_t)(((ogg_uint32_t)map*imap)>>15));

    qi*=(ogg_uint32_t)labs32(ilsp[0]-wi);
    pi*=(ogg_uint32_t)labs32(ilsp[1]-wi);

    for(j=3;j<m;j+=2){
      shift=mloop(pi|qi);
      qi=(qi>>shift)*(ogg_uint32_t)labs32(ilsp[j-1]-wi);
      pi=(pi>>shift)*(ogg_uint32_t)labs32(ilsp[j]-wi);
      qexp+=shift;
    }
    shift=mloop(pi|qi);

    /* pi,qi normalized collectively, both tracked using qexp */

    if(m&1){
      /* odd order filter; slightly assymetric */
      /* the last coefficient */
      qi=(qi>>shift)*(ogg_uint32_t)labs32(ilsp[j-1]-wi);
      pi=(pi>>shift)<<14;
      qexp+=shift;

      shift=mloop(pi|qi);

      pi>>=shift;
      qi>>=shift;
      qexp+=shift-14*((m+1)>>1);

      pi=((pi*pi)>>16);
      qi=((qi*qi)>>16);
      qexp=qexp*2+m;

      pi*=(ogg_uint32_t)((1L<<14)-((wi*wi)>>14));
      qi+=pi>>14;

    }else{
      /* even order filter; still symmetric */

      /* p*=p(1-w), q*=q(1+w), let normalization drift because it isn't
         worth tracking step by step */

      pi>>=shift;
      qi>>=shift;
      qexp+=shift-7*(ogg_int32_t)m;

      pi=((pi*pi)>>16);
      qi=((qi*qi)>>16);
      qexp=qexp*2+m;

      pi*=(ogg_uint32_t)((1L<<14)-wi);
      qi*=(ogg_uint32_t)((1L<<14)+wi);
      qi=(qi+pi)>>14;

    }

    /* we've let the normalization drift because it wasn't important;
       however, for the lookup, things must be normalized again.  We
       need at most one right shift or a number of left shifts */

    if(qi&0xffff0000UL){ /* checks for 1.xxxxxxxxxxxxxxxx */
      qi>>=1; qexp++;
    }else
      while(qi && !(qi&0x8000)){ /* checks for 0.0xxxxxxxxxxxxxxx or less*/
        qi<<=1; qexp--;
      }

    db=vorbis_fromdBindex(ampi*                       /*  n.4         */
                          vorbis_invsqlook_i((ogg_int32_t)qi,qexp)-
                                                      /*  m.8, m+n<=8 */
                          ampoffseti);                /*  8.12[0]     */

    curve[i]= db<0?0:fromdb_mul(curve[i],db);

    while(++i<n){

      /* line plot to get new f */
      ferr+=fdy;
      if(ferr>=fdx){
        ferr-=fdx;
        f++;
      }
      f+=fbase;

      if(f>=nextf)break;

      curve[i]= db<0?0:fromdb_mul(curve[i],db);
    }

    while(1){
      map++;

      if(map+1<ln){
        nextbark=(ogg_uint32_t)MULT31((ogg_int32_t)((map+1)*(ogg_int32_t)(imap>>1)),
                                      (ogg_int32_t)tBnyq1);
        nextf=barklook[nextbark>>14]+
          (ogg_int32_t)(((nextbark&0x3fff)*
            (ogg_uint32_t)(barklook[(nextbark>>14)+1]-barklook[nextbark>>14]))>>14);
        if(f<=nextf)break;

      }else{
        nextf=9999999L;
        break;
      }
    }
    if(map>=ln){
      map=ln-1; /* guard against the approximation */
      nextf=9999999L;
    }
  }
  _ogg_free(ilsp);
}

/*************** vorbis decode glue ************/

void floor0_free_info(vorbis_info_floor *i){
  /* the memory goes with the decoder's (vorbis_shutdown) */
}

vorbis_info_floor *floor0_info_unpack (vorbis_info *vi,oggpack_buffer *opb){
  codec_setup_info     *ci=(codec_setup_info *)vi->codec_setup;
  ogg_int16_t j;

  vorbis_info_floor0 *info=(vorbis_info_floor0 *)_ogg_calloc(DEC_STACK,sizeof(*info));
  if(!info)return(0);
  info->order=(ogg_int16_t)oggpack_read(opb,8);
  info->rate=oggpack_read(opb,16);
  info->barkmap=oggpack_read(opb,16);
  info->ampbits=(ogg_int16_t)oggpack_read(opb,6);
  info->ampdB=(ogg_int16_t)oggpack_read(opb,8);
  info->numbooks=(ogg_int16_t)(oggpack_read(opb,4)+1);

  if(info->order<1)goto err_out;
  if(info->rate<1)goto err_out;
  if(info->barkmap<1)goto err_out;

  for(j=0;j<info->numbooks;j++){
    info->books[j]=(ogg_int16_t)oggpack_read(opb,8);
    if(info->books[j]<0 || info->books[j]>=ci->books)goto err_out;
  }

  if(oggpack_eop(opb))goto err_out;
  return(info);

 err_out:
  floor0_free_info(info);
  return(0);
}

ogg_int16_t floor0_memosize(vorbis_info_floor *i){
  vorbis_info_floor0 *info=(vorbis_info_floor0 *)i;
  return (ogg_int16_t)(info->order+1);
}

ogg_int32_t *floor0_inverse1(vorbis_dsp_state *vd,vorbis_info_floor *i,
                             ogg_int32_t *lsp){
  vorbis_info_floor0 *info=(vorbis_info_floor0 *)i;
  ogg_int16_t j,k;

  ogg_int32_t ampraw=oggpack_read(&vd->opb,info->ampbits);
  if(ampraw>0){ /* also handles the -1 out of data case */
    ogg_int32_t maxval=(ogg_int32_t)((1UL<<info->ampbits)-1);
    ogg_int32_t amp=((ampraw*info->ampdB)<<4)/maxval;
    ogg_int32_t booknum=oggpack_read(&vd->opb,_ilog(info->numbooks));

    if(booknum!=-1 && booknum<info->numbooks){ /* be paranoid */
      codec_setup_info  *ci=(codec_setup_info *)vd->vi->codec_setup;
      codebook *b=ci->book_param+info->books[booknum];
      ogg_int32_t last=0;

      if(vorbis_book_decodev_set(b,lsp,&vd->opb,info->order,-24,vd->codetemp)==-1)goto eop;
      for(j=0;j<info->order;){
        for(k=0;j<info->order && k<b->dim;k++,j++)lsp[j]+=last;
        last=lsp[j-1];
      }

      lsp[info->order]=amp;
      return(lsp);
    }
  }
 eop:
  return(0);
}

ogg_int16_t floor0_inverse2(vorbis_dsp_state *vd,vorbis_info_floor *i,
                            ogg_int32_t *lsp,ogg_int32_t *out){
  vorbis_info_floor0 *info=(vorbis_info_floor0 *)i;
  codec_setup_info  *ci=(codec_setup_info *)vd->vi->codec_setup;
  ogg_int32_t n=ci->blocksizes[vd->W]/2;

  if(lsp){
    ogg_int32_t amp=lsp[info->order];

    /* take the coefficients back to a spectral envelope curve */
    vorbis_lsp_to_curve(out,n,info->barkmap,
                        lsp,info->order,amp,info->ampdB,
                        info->rate>>1);
    return(1);
  }
  _ogg_bzero(out,sizeof(*out)*n);
  return(0);
}
