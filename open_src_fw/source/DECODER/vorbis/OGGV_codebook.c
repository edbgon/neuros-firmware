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

 function: basic codebook pack/unpack/code/decode operations

  bobris 2026: ported from Tremor's lowmem branch (codebook.c) to the
  Neuros (16-bit int and char, no alloca):
  - decode tables use 16- or 32-bit nodes only (a char is a word here,
    so byte nodes would save nothing);
  - quantized values are always kept as 16 bits;
  - temporaries (length list, the tree before repacking, values for
    decode type 1) come from heap stack 0 and are given back in
    reverse order (nothing else takes stack 0 memory during header
    decode); what the book keeps comes from stack 1;
  - callers pass a dim-sized scratch vector v (was alloca).
  Replaces OGGV_codebook.obj and OGGV_decodepacked.obj of Neuros's
  closed ogg.lib.

 ********************************************************************/

#include "OGGV_ogg.h"
#include "OGGV_ivorbiscodec.h"
#include "OGGV_codebook.h"
#include "OGGV_misc.h"

#define DEC_STACK	1		/* kept with the decoder */
#define TMP_STACK	0		/* temporaries, given back at once */

/**** pack/unpack helpers ******************************************/
ogg_int16_t _ilog(ogg_uint32_t v){
  ogg_int16_t ret=0;
  while(v){
    ret++;
    v>>=1;
  }
  return(ret);
}

static ogg_uint32_t decpack(ogg_int32_t entry,ogg_int32_t used_entry,
                            ogg_int32_t quantvals,codebook *b,
                            oggpack_buffer *opb,ogg_int16_t maptype){
  ogg_uint32_t ret=0;
  ogg_int16_t j;

  if(b->dec_type==0)
    return (ogg_uint32_t)entry;

  if(b->dec_type==1){
    if(maptype==1){
      /* vals are already read into temporary column vector here */
      for(j=0;j<b->dim;j++){
        ogg_uint32_t off=entry%quantvals;
        entry/=quantvals;
        ret|=(ogg_uint32_t)b->q_val[off]<<(b->q_bits*j);
      }
    }else{
      for(j=0;j<b->dim;j++)
        ret|=(ogg_uint32_t)oggpack_read(opb,b->q_bits)<<(b->q_bits*j);
    }
    return ret;
  }

  if(b->dec_type==2){
    for(j=0;j<b->dim;j++){
      ogg_uint32_t off=entry%quantvals;
      entry/=quantvals;
      ret|=off<<(b->q_pack*j);
    }
    return ret;
  }

  return (ogg_uint32_t)used_entry;	/* dec_type 3 */
}

/* 32 bit float (not IEEE; nonnormalized mantissa +
   biased exponent) : neeeeeee eeemmmmm mmmmmmmm mmmmmmmm
   Why not IEEE?  It's just not that important here. */

static ogg_int32_t _float32_unpack(ogg_int32_t val,ogg_int16_t *point){
  ogg_int32_t mant=val&0x1fffffL;
  ogg_int16_t sign=(val&0x80000000UL)!=0;

  *point=(ogg_int16_t)(((val&0x7fe00000L)>>21)-788);

  if(mant){
    while(!(mant&0x40000000L)){
      mant<<=1;
      *point-=1;
    }
    if(sign)mant= -mant;
  }else{
    *point=-9999;
  }
  return mant;
}

/* choose the smallest supported node size that fits our decode table.
   Legal sizes here: 16/16, 16/32, 32/32 (bytes 2 or 4) */
static ogg_int16_t _determine_node_bytes(ogg_int32_t used, ogg_int16_t leafwidth){

  /* special case small books to size 4 to avoid multiple special
     cases in repack */
  if(used<2)
    return 4;

  if(leafwidth==3)leafwidth=4;
  if(_ilog(3*used-6)+1 <= leafwidth*4)
    leafwidth=leafwidth/2;
  return leafwidth>2?leafwidth:2;	/* no byte nodes */
}

/* convenience/clarity; leaves are specified as multiple of node word
   size (1 or 2) */
static ogg_int16_t _determine_leaf_words(ogg_int16_t nodeb, ogg_int16_t leafwidth){
  if(leafwidth>nodeb)return 2;
  return 1;
}

/* bobris: the tree in 32-bit words (leaf flag in bit 31), or with w16 in
   16-bit words (flag in bit 15): what the 16/16 repack would make of the
   32-bit one, so those books need no 32-bit temporary (up to 16K words
   for a 4096-entry book; the heap had no room for it) */
#define RGET(i)		(w16 ? (ogg_uint32_t)((ogg_uint16_t *)r)[i] : ((ogg_uint32_t *)r)[i])
#define RSET(i,v)	do{ if(w16) ((ogg_uint16_t *)r)[i]=(ogg_uint16_t)(v); \
					    else ((ogg_uint32_t *)r)[i]=(v); }while(0)
#define LEAF		(w16 ? 0x8000UL : 0x80000000UL)

/* given a list of word lengths, number of used entries, and byte
   width of a leaf, generate the decode table */
static ogg_int16_t _make_words(ogg_int16_t *l,ogg_int32_t n,void *r,ogg_int16_t w16,
                               ogg_int32_t quantvals,codebook *b,
                               oggpack_buffer *opb,ogg_int16_t maptype){
  ogg_int32_t i,j,count=0;
  ogg_int32_t top=0;
  ogg_uint32_t marker[33];

  if(n<2){
    RSET(0,LEAF);
  }else{
    for(i=0;i<33;i++)marker[i]=0;

    for(i=0;i<n;i++){
      ogg_int16_t length=l[i];
      if(length){
        ogg_uint32_t entry=marker[length];
        ogg_int32_t chase=0;
        if(count && !entry)return -1; /* overpopulated tree! */

        /* chase the tree as far as it's already populated, fill in past */
        for(j=0;j<length-1;j++){
          ogg_int16_t bit=(ogg_int16_t)((entry>>(length-j-1))&1);
          if(chase>=top){
            top++;
            RSET(chase*2,top);
            RSET(chase*2+1,0);
          }else
            if(!RGET(chase*2+bit))
              RSET(chase*2+bit,top);
          chase=RGET(chase*2+bit);
        }
        {
          ogg_int16_t bit=(ogg_int16_t)((entry>>(length-j-1))&1);
          if(chase>=top){
            top++;
            RSET(chase*2+1,0);
          }
          RSET(chase*2+bit, decpack(i,count++,quantvals,b,opb,maptype) |
               LEAF);
        }

        /* Look to see if the next shorter marker points to the node
           above. if so, update it and repeat.  */
        for(j=length;j>0;j--){
          if(marker[j]&1){
            marker[j]=marker[j-1]<<1;
            break;
          }
          marker[j]++;
        }

        /* prune the tree; the implicit invariant says all the longer
           markers were dangling from our just-taken node.  Dangle them
           from our *new* node. */
        for(j=length+1;j<33;j++)
          if((marker[j]>>1) == entry){
            entry=marker[j];
            marker[j]=marker[j-1]<<1;
          }else
            break;
      }
    }
  }

  return 0;
}

static ogg_int16_t _make_decode_table(codebook *s,ogg_int16_t *lengthlist,
                                      ogg_int32_t quantvals,
                                      oggpack_buffer *opb,ogg_int16_t maptype){
  ogg_int32_t i;
  ogg_uint32_t *work;

  if(s->dec_nodeb==4){
    s->dec_table=_ogg_alloc(DEC_STACK,(s->used_entries*2+1)*sizeof(ogg_uint32_t));
    if(!s->dec_table)return 1;
    /* +1 (rather than -2) is to accommodate 0 and 1 sized books,
       which are specialcased to nodeb==4 */
    if(_make_words(lengthlist,s->entries,
                   s->dec_table,0,quantvals,s,opb,maptype))return 1;

    return 0;
  }

  /* 16-bit nodes. One-word leaves: the tree straight into the table */
  s->dec_table=_ogg_alloc(DEC_STACK,(s->used_entries*(s->dec_leafw+1)-2)*
                          sizeof(ogg_uint16_t));
  if(!s->dec_table)return 1;
  if(s->dec_leafw==1)
    return _make_words(lengthlist,s->entries,s->dec_table,1,quantvals,s,opb,maptype)?1:0;

  /* two-word leaves: build the tree in 32 bits first, then repack. The
     table is taken first: the temporary goes back before anything
     else of stack 0 */
  work=_ogg_alloc(TMP_STACK,(s->used_entries*2-2)*sizeof(*work));
  if(!work){
    _ogg_free(work);
    return 1;
  }
  if(_make_words(lengthlist,s->entries,work,0,quantvals,s,opb,maptype)){
    _ogg_free(work);
    return 1;
  }

  {
    /* a two-pass repack that updates the node indexing. */
    ogg_int32_t top=s->used_entries*3-2;
    ogg_uint16_t *out=(ogg_uint16_t *)s->dec_table;
    for(i=s->used_entries*2-4;i>=0;i-=2){
      if(work[i]&0x80000000UL){
        if(work[i+1]&0x80000000UL){
          top-=4;
          out[top]=(ogg_uint16_t)((work[i]>>16 & 0x7fff)|0x8000);
          out[top+1]=(ogg_uint16_t)((work[i+1]>>16 & 0x7fff)|0x8000);
          out[top+2]=(ogg_uint16_t)(work[i] & 0xffff);
          out[top+3]=(ogg_uint16_t)(work[i+1] & 0xffff);
        }else{
          top-=3;
          out[top]=(ogg_uint16_t)((work[i]>>16 & 0x7fff)|0x8000);
          out[top+1]=(ogg_uint16_t)work[work[i+1]*2];
          out[top+2]=(ogg_uint16_t)(work[i] & 0xffff);
        }
      }else{
        if(work[i+1]&0x80000000UL){
          top-=3;
          out[top]=(ogg_uint16_t)work[work[i]*2];
          out[top+1]=(ogg_uint16_t)((work[i+1]>>16 & 0x7fff)|0x8000);
          out[top+2]=(ogg_uint16_t)(work[i+1] & 0xffff);
        }else{
          top-=2;
          out[top]=(ogg_uint16_t)work[work[i]*2];
          out[top+1]=(ogg_uint16_t)work[work[i+1]*2];
        }
      }
      work[i]=top;
    }
  }

  _ogg_free(work);
  return 0;
}

/* most of the time, entries%dimensions == 0, but we need to be
   well defined.  We define that the possible vales at each
   scalar is values == entries/dim.  If entries%dim != 0, we'll
   have 'too few' values (values*dim<entries), which means that
   we'll have 'left over' entries; left over entries use zeroed
   values (and are wasted).  So don't generate codebooks like
   that */
/* there might be a straightforward one-line way to do the below
   that's portable and totally safe against roundoff, but I haven't
   thought of it.  Therefore, we opt on the side of caution */
static ogg_int32_t _book_maptype1_quantvals(codebook *b){
  /* get us a starting hint, we'll polish it below */
  ogg_int16_t bits=_ilog(b->entries);
  ogg_int32_t vals=b->entries>>((bits-1)*(b->dim-1)/b->dim);

  while(1){
    ogg_int32_t acc=1;
    ogg_int32_t acc1=1;
    ogg_int16_t i;
    for(i=0;i<b->dim;i++){
      acc*=vals;
      acc1*=vals+1;
    }
    if(acc<=b->entries && acc1>b->entries){
      return(vals);
    }else{
      if(acc>b->entries){
        vals--;
      }else{
        vals++;
      }
    }
  }
}

void vorbis_book_clear(codebook *b){
  /* the memory goes with the decoder's (vorbis_shutdown) */
  _ogg_bzero(b,sizeof(*b));
}

ogg_int16_t vorbis_book_unpack(oggpack_buffer *opb,codebook *s){
  ogg_int16_t  *lengthlist=0;
  ogg_uint16_t *qtmp=0;
  ogg_int32_t   quantvals=0;
  ogg_int32_t   i,j;
  ogg_int16_t   maptype;

  _ogg_bzero(s,sizeof(*s));
  s->dq_point=0x7fff;

  /* make sure alignment is correct */
  if(oggpack_read(opb,24)!=0x564342L)goto _eofout;

  /* first the basic parameters */
  s->dim=oggpack_read(opb,16);
  s->entries=oggpack_read(opb,24);
  if(s->entries<=0 || s->dim<=0)goto _eofout;

  lengthlist=(ogg_int16_t *)_ogg_alloc(TMP_STACK,sizeof(*lengthlist)*s->entries);
  if(!lengthlist)goto _errout;

  /* codeword ordering.... length ordered or unordered? */
  if(oggpack_read(opb,1)==0){
    /* unordered */

    /* allocated but unused entries? */
    if(oggpack_read(opb,1)){
      /* yes, unused entries */

      for(i=0;i<s->entries;i++){
        if(oggpack_read(opb,1)){
          ogg_int32_t num=oggpack_read(opb,5);
          if(num==-1)goto _eofout;
          lengthlist[i]=(ogg_int16_t)(num+1);
          s->used_entries++;
          if(num+1>s->dec_maxlength)s->dec_maxlength=(ogg_int16_t)(num+1);
        }else
          lengthlist[i]=0;
      }
    }else{
      /* all entries used; no tagging */
      s->used_entries=s->entries;
      for(i=0;i<s->entries;i++){
        ogg_int32_t num=oggpack_read(opb,5);
        if(num==-1)goto _eofout;
        lengthlist[i]=(ogg_int16_t)(num+1);
        if(num+1>s->dec_maxlength)s->dec_maxlength=(ogg_int16_t)(num+1);
      }
    }
  }else{
    /* ordered */
    ogg_int32_t length=oggpack_read(opb,5)+1;

    s->used_entries=s->entries;

    for(i=0;i<s->entries;){
      ogg_int32_t num=oggpack_read(opb,_ilog(s->entries-i));
      if(num==-1)goto _eofout;
      for(j=0;j<num && i<s->entries;j++,i++)
        lengthlist[i]=(ogg_int16_t)length;
      s->dec_maxlength=(ogg_int16_t)length;
      length++;
    }
  }
  if(oggpack_eop(opb))goto _eofout;

  /* Do we have a mapping to unpack? */

  if((maptype=(ogg_int16_t)oggpack_read(opb,4))>0){
    s->q_min=_float32_unpack(oggpack_read(opb,32),&s->q_minp);
    s->q_del=_float32_unpack(oggpack_read(opb,32),&s->q_delp);
    s->q_bits=(ogg_int16_t)oggpack_read(opb,4)+1;
    s->q_seq=(ogg_int16_t)oggpack_read(opb,1);

    s->q_del>>=s->q_bits;
    s->q_delp+=s->q_bits;
  }

  if(maptype==0){

    /* no mapping; decode type 0 */

    /* how many bytes for the indexing? */
    /* this is the correct boundary here; we lose one bit to
       node/leaf mark */
    s->dec_nodeb=_determine_node_bytes(s->used_entries,_ilog(s->entries)/8+1);
    s->dec_leafw=_determine_leaf_words(s->dec_nodeb,_ilog(s->entries)/8+1);
    s->dec_type=0;

    if(_make_decode_table(s,lengthlist,quantvals,opb,maptype)) goto _errout;

  }else if(maptype==1){

    /* mapping type 1; implicit values by lattice  position */
    quantvals=_book_maptype1_quantvals(s);

    /* dec_type choices here are 1,2; 3 doesn't make sense */
    {
      /* packed values */
      ogg_int32_t total1=(s->q_bits*s->dim+8)/8; /* remember flag bit */
      /* vector of column offsets; remember flag bit */
      ogg_int32_t total2=(_ilog(quantvals-1)*s->dim+8)/8+(s->q_bits+7)/8;

      if(total1<=4 && total1<=total2){
        /* use dec_type 1: vector of packed values */

        /* need quantized values before (temporary) */
        qtmp=(ogg_uint16_t *)_ogg_alloc(TMP_STACK,sizeof(*qtmp)*quantvals);
        if(!qtmp)goto _errout;
        for(i=0;i<quantvals;i++)
          qtmp[i]=(ogg_uint16_t)oggpack_read(opb,s->q_bits);
        if(oggpack_eop(opb))goto _eofout;

        s->q_val=qtmp;
        s->dec_type=1;
        s->dec_nodeb=_determine_node_bytes(s->used_entries,
                                           (s->q_bits*s->dim+8)/8);
        s->dec_leafw=_determine_leaf_words(s->dec_nodeb,
                                           (s->q_bits*s->dim+8)/8);
        if(_make_decode_table(s,lengthlist,quantvals,opb,maptype))goto _errout;
        s->q_val=0;	/* only needed to build the table */

      }else{
        /* use dec_type 2: packed vector of column offsets */

        /* need quantized values before */
        s->q_val=(ogg_uint16_t *)_ogg_alloc(DEC_STACK,sizeof(*s->q_val)*quantvals);
        if(!s->q_val)goto _errout;
        for(i=0;i<quantvals;i++)
          s->q_val[i]=(ogg_uint16_t)oggpack_read(opb,s->q_bits);

        if(oggpack_eop(opb))goto _eofout;

        s->q_pack=_ilog(quantvals-1);
        s->dec_type=2;
        s->dec_nodeb=_determine_node_bytes(s->used_entries,
                                           (_ilog(quantvals-1)*s->dim+8)/8);
        s->dec_leafw=_determine_leaf_words(s->dec_nodeb,
                                           (_ilog(quantvals-1)*s->dim+8)/8);
        if(_make_decode_table(s,lengthlist,quantvals,opb,maptype))goto _errout;

      }
    }

  }else if(maptype==2){

    /* mapping type 2; explicit array of values */
    quantvals=s->entries*s->dim;
    /* dec_type choices here are 1,3; 2 is not possible */

    if( (s->q_bits*s->dim+8)/8 <=4){ /* remember flag bit */
      /* use dec_type 1: vector of packed values */

      s->dec_type=1;
      s->dec_nodeb=_determine_node_bytes(s->used_entries,(s->q_bits*s->dim+8)/8);
      s->dec_leafw=_determine_leaf_words(s->dec_nodeb,(s->q_bits*s->dim+8)/8);
      if(_make_decode_table(s,lengthlist,quantvals,opb,maptype))goto _errout;

    }else{
      /* use dec_type 3: scalar offset into packed value array */

      s->dec_type=3;
      s->dec_nodeb=_determine_node_bytes(s->used_entries,_ilog(s->used_entries-1)/8+1);
      s->dec_leafw=_determine_leaf_words(s->dec_nodeb,_ilog(s->used_entries-1)/8+1);
      if(_make_decode_table(s,lengthlist,quantvals,opb,maptype))goto _errout;

      /* get the vals & pack them */
      s->q_pack=(ogg_int16_t)s->dim;	/* values per entry */
      s->q_val=(ogg_uint16_t *)_ogg_alloc(DEC_STACK,
                                          sizeof(*s->q_val)*s->used_entries*s->dim);
      if(!s->q_val)goto _errout;
      for(i=0;i<s->used_entries*s->dim;i++)
        s->q_val[i]=(ogg_uint16_t)oggpack_read(opb,s->q_bits);
    }

  }else{
    goto _errout;
  }

  if(oggpack_eop(opb))goto _eofout;

  _ogg_free(qtmp);
  _ogg_free(lengthlist);
  return 0;
 _errout:
 _eofout:
  _ogg_free(qtmp);
  _ogg_free(lengthlist);
  vorbis_book_clear(s);
  return -1;
}

static ogg_uint32_t decode_packed_entry_number(codebook *book,
                                               oggpack_buffer *b){
  ogg_uint32_t chase=0;
  ogg_int16_t  read=book->dec_maxlength;
  ogg_int32_t  lok = oggpack_look(b,read);
  ogg_int16_t  i;

  while(lok<0 && read>1)
    lok = oggpack_look(b, --read);

  if(lok<0){
    oggpack_adv(b,1); /* force eop */
    return 0xffffffffUL;
  }

  /* chase the tree with the bits we got (bobris: the bits are taken off
     the bottom of lok one by one: constant shifts only, which the DSP
     does inline) */
  {
  ogg_uint32_t bits=(ogg_uint32_t)lok;
  if(book->dec_nodeb==2){
    ogg_uint16_t *t=(ogg_uint16_t *)book->dec_table;
    if(book->dec_leafw==1){

      /* 16/16 */
      ogg_uint16_t c=0;
      for(i=0;i<read;i++){
        c=t[c*2+((ogg_uint16_t)bits&1)];
        bits>>=1;
        if(c&0x8000)break;
      }
      chase=c&0x7fffU;

    }else{

      /* 16/32 */
      ogg_uint16_t c=0;
      for(i=0;i<read;i++){
        ogg_uint16_t bit=(ogg_uint16_t)bits&1;
        ogg_uint16_t next=t[c+bit];
        bits>>=1;
        if(next&0x8000){
          chase= ((ogg_uint32_t)next<<16) | t[c+bit+1+(!bit || t[c]&0x8000)];
          break;
        }
        c=next;
      }
      if(i>=read)chase=c;
      chase&=0x7fffffffUL;
    }

  }else{

    for(i=0;i<read;i++){
      chase=((ogg_uint32_t *)(book->dec_table))[chase*2+((ogg_uint16_t)bits&1)];
      bits>>=1;
      if(chase&0x80000000UL)break;
    }
    chase&=0x7fffffffUL;

  }
  }

  if(i<read){
    oggpack_adv(b,i+1);
    return chase;
  }
  oggpack_adv(b,read+1);
  return 0xffffffffUL;
}

/* returns the [original, not compacted] entry number or -1 on eof *********/
#ifndef OGGV_HOST
extern ogg_int32_t ogg_entry_fast(const ogg_uint16_t *t, ogg_int16_t read,
                                  oggpack_buffer *b, const ogg_uint16_t *zero);
static const ogg_uint16_t entry_zero=0;
#endif
ogg_int32_t vorbis_book_decode(codebook *book, oggpack_buffer *b){
  if(book->dec_type)return -1;
#ifndef OGGV_HOST
  if(book->dec_nodeb==2 && book->dec_leafw==1 && book->dec_maxlength<=24){
    ogg_int32_t r=ogg_entry_fast((const ogg_uint16_t *)book->dec_table,
                                 book->dec_maxlength,b,&entry_zero);
    if(r!=-3)return r;	/* -3: the C does it */
  }
#endif
  return (ogg_int32_t)decode_packed_entry_number(book,b);
}

#ifndef OGGV_HOST
/* OGGV_deca.asm: v[i] = add + ((v[i] * (qH:qL)) mod 2^32 >> shift) */
typedef struct {
  ogg_int32_t  add;
  ogg_uint16_t qL, qH;
  ogg_int16_t  big;	/* shift >= 16: 16 of it first */
  ogg_int16_t  nsh;	/* - the rest of the shift (for ASM) */
} dqparm;
extern void ogg_dequant(ogg_int32_t *v, ogg_int16_t dim, const dqparm *p);
#endif

/* the dequantising parameters for 'point' (see decode_map) */
static void dq_setup(codebook *s, ogg_int16_t point){
  ogg_int16_t shiftM=point-s->q_delp;
  ogg_int32_t add=point-s->q_minp;
  ogg_uint32_t qd=(ogg_uint32_t)s->q_del;
  if(add>0)
    add= s->q_min >> add;
  else
    add= s->q_min << -add;
  if(shiftM<=0){
    qd<<=-shiftM;	/* (v*q)<<s == v*(q<<s) modulo 2^32 */
    shiftM=0;
  }
  s->dq_add=add;
  s->dq_qL=(ogg_uint16_t)qd; s->dq_qH=(ogg_uint16_t)(qd>>16);
  s->dq_sh=shiftM;
  s->dq_point=point;
}

static ogg_int16_t decode_map(codebook *s, oggpack_buffer *b, ogg_int32_t *v,
                              ogg_int16_t point){
  ogg_uint32_t entry = decode_packed_entry_number(s,b);
  ogg_int16_t i;
  if(oggpack_eop(b))return(-1);

  /* according to decode type */
  if(s->dec_type==1){
    /* packed vector of values */
    ogg_uint32_t mask=(1UL<<s->q_bits)-1;
    for(i=0;i<s->dim;i++){
      v[i]=(ogg_int32_t)(entry&mask);
      entry>>=s->q_bits;
    }
  }else if(s->dec_type==2){
    /* packed vector of column offsets */
    ogg_uint32_t mask=(1UL<<s->q_pack)-1;
    for(i=0;i<s->dim;i++){
      v[i]=s->q_val[entry&mask];
      entry>>=s->q_pack;
    }
  }else if(s->dec_type==3){
    /* offset into array */
    ogg_uint16_t *ptr=s->q_val+entry*s->q_pack;
    for(i=0;i<s->dim;i++)
      v[i]=ptr[i];
  }else{
    return -1;
  }

  /* we have the unpacked multiplicands; compute final vals
     (bobris: v[i] is at most 16 bits, so v * q_del modulo 2^32 is two
     16x16 products; a left shift is folded into q_del once; the
     parameters are kept in the book for the last 'point') */
  {
    ogg_int16_t shiftM;
    ogg_int32_t add;
    ogg_uint16_t qL,qH;
    if(s->dq_point!=point)dq_setup(s,point);
    shiftM=s->dq_sh; add=s->dq_add; qL=s->dq_qL; qH=s->dq_qH;
#ifndef OGGV_HOST
    if(shiftM<=31){	/* the loop in assembly (OGGV_deca.asm) */
      dqparm dq;
      dq.add=add; dq.qL=qL; dq.qH=qH;
      dq.big=shiftM>=16;
      dq.nsh=-(shiftM-(dq.big?16:0));
      ogg_dequant(v,(ogg_int16_t)s->dim,&dq);
    }else
#endif
    for(i=0;i<s->dim;i++){
      ogg_uint16_t vv=(ogg_uint16_t)v[i];
      ogg_uint32_t p=(ogg_uint32_t)vv*qL + ((ogg_uint32_t)(ogg_uint16_t)(vv*qH)<<16);
      v[i]= add + (shiftM ? (ogg_int32_t)p >> shiftM : (ogg_int32_t)p);
    }

    if(s->q_seq)
      for(i=1;i<s->dim;i++)
        v[i]+=v[i-1];
  }

  return 0;
}

#if !defined(OGGV_HOST) || defined(OGGV_VVMODEL)
/* bobris: the residue loop in assembly (OGGV_resa.asm) for the usual
   books; vectors it hands back are done here, one at a time. */
#include <stddef.h>
#include "OGGV_resa.h"
#ifndef OGGV_HOST
typedef char vvparm_offsets_ok[(offsetof(vvparm,read)==1 && offsetof(vvparm,qL)==5 &&
  offsetof(vvparm,ch)==9 && offsetof(vvparm,add)==10 && offsetof(vvparm,p0)==12 &&
  offsetof(vvparm,chptr)==14 && offsetof(vvparm,rem)==15 && offsetof(vvparm,vtmp)==16 &&
  offsetof(vvparm,zero)==24) ? 1 : -1];
#endif
extern ogg_int16_t ogg_vv_fast(vvparm *P, oggpack_buffer *b);	/* PC: tools/oggtest/vvmodel.c */

/* n positions of ch (1 or 2) interleaved channels from 'offset';
   -1: not this way (the caller does it in C), -2: end of packet */
static ogg_int16_t vv_fast(codebook *book,ogg_int32_t **a,ogg_int32_t offset,
                           ogg_int16_t ch,oggpack_buffer *b,ogg_int16_t n,
                           ogg_int16_t point,ogg_int32_t *v){
  vvparm P;
  ogg_int16_t j;
  if(book->dec_type!=1 || book->dec_nodeb!=2 || book->dec_leafw!=1 || book->dim>8 ||
     book->q_seq || book->dec_maxlength>24 || ch<1 || ch>2 || n<=0)return -1;
  if(book->dq_point!=point)dq_setup(book,point);
  if(book->dq_sh>31)return -1;
  P.t=(ogg_uint16_t *)book->dec_table;
  P.read=book->dec_maxlength;
  P.dim=(ogg_int16_t)book->dim;
  P.nqb=-book->q_bits;
  P.qmask=(ogg_uint16_t)((1UL<<book->q_bits)-1);
  P.qL=book->dq_qL; P.qH=book->dq_qH;
  P.big=book->dq_sh>=16;
  P.nsh=-(book->dq_sh-(P.big?16:0));
  P.ch=ch;
  P.add=book->dq_add;
  P.p0=a[0]+offset;
  P.p1=(ch>1)?a[1]+offset:0;
  P.chptr=0;
  P.rem=n*ch;
  P.zero=0;
  while(ogg_vv_fast(&P,b)){
    /* one vector in C */
    if(decode_map(book,b,v,point))return -2;
    for(j=0;j<book->dim && P.rem>0;j++){
      if(P.chptr==0){
        *P.p0+=v[j];
        if(ch==2)P.chptr=1; else P.p0++;
      }else{
        *P.p1+=v[j];
        P.chptr=0; P.p0++; P.p1++;
      }
      P.rem--;
    }
    if(P.rem<=0)break;
  }
  return 0;
}
#endif

/* returns 0 on OK or -1 on eof *************************************/
/* decode vector / dim granularity guarding is done in the upper layer */
ogg_int32_t vorbis_book_decodevs_add(codebook *book,ogg_int32_t *a,
                                     oggpack_buffer *b,ogg_int16_t n,
                                     ogg_int16_t point,ogg_int32_t *v){
  if(book->used_entries>0){
    ogg_int16_t step=(ogg_int16_t)(n/book->dim);
    ogg_int16_t i,j,o;

    for (j=0;j<step;j++){
      if(decode_map(book,b,v,point))return -1;
      for(i=0,o=j;i<book->dim;i++,o+=step)
        a[o]+=v[i];
    }
  }
  return 0;
}

/* decode vector / dim granularity guarding is done in the upper layer */
/* the C loops (with vv_fast below: what it hands back, and the shadow test) */
static ogg_int32_t v_add_c(codebook *book,ogg_int32_t *a,
                           oggpack_buffer *b,ogg_int16_t n,
                           ogg_int16_t point,ogg_int32_t *v){
  if(book->used_entries>0){
    ogg_int16_t i,j;

    for(i=0;i<n;){
      if(decode_map(book,b,v,point))return -1;
      for (j=0;i<n && j<book->dim;j++)
        a[i++]+=v[j];
    }
  }
  return 0;
}

/* unlike the others, we guard against n not being an integer number
 * of <dim> internally rather than in the upper layer (called only by
 * floor0) */
ogg_int32_t vorbis_book_decodev_set(codebook *book,ogg_int32_t *a,
                                    oggpack_buffer *b,ogg_int16_t n,
                                    ogg_int16_t point,ogg_int32_t *v){
  if(book->used_entries>0){
    ogg_int16_t i,j;

    for(i=0;i<n;){
      if(decode_map(book,b,v,point))return -1;
      for (j=0;i<n && j<book->dim;j++)
        a[i++]=v[j];
    }
  }else{
    ogg_int16_t i;

    for(i=0;i<n;){
      a[i++]=0;
    }
  }

  return 0;
}


/* decode vector / dim granularity guarding is done in the upper layer */
static ogg_int32_t vv_add_c(codebook *book,ogg_int32_t **a,
                            ogg_int32_t offset,ogg_int16_t ch,
                            oggpack_buffer *b,ogg_int16_t n,
                            ogg_int16_t point,ogg_int32_t *v){
  if(book->used_entries>0){
    ogg_int32_t i,j;
    ogg_int16_t chptr=0;
    ogg_int32_t m=offset+n;

    for(i=offset;i<m;){
      if(decode_map(book,b,v,point))return -1;
      for (j=0;i<m && j<book->dim;j++){
        a[chptr++][i]+=v[j];
        if(chptr==ch){
          chptr=0;
          i++;
        }
      }
    }
  }

  return 0;
}

#if !defined(OGGV_HOST) || defined(OGGV_VVMODEL)
#ifdef OGG_SHADOW
/* test build (TEST=oggshadow): the assembly loop and the C side by side on
   every call; the C result is kept. HiSi LED on (and stays on) at the first
   difference; the keypad LED blinks while the comparison runs. */
#ifdef OGGV_HOST
long shadow_bad, shadow_calls;	/* the PC test: counts instead of lights */
#define SHADOW_BAD()	shadow_bad++
#define SHADOW_TICK()	shadow_calls++
#else
#include "../../system/sys_led.h"
#define SHADOW_BAD()	SYS_onOffLEDs(HISI_LED, LED_ON)
#define SHADOW_TICK()	if(((++shadowCount)&255)==0)SYS_onOffLEDs(KBD_LED, (shadowCount&256)?LED_ON:LED_OFF)
#endif
#define SHADOW_MAX 256
static ogg_int32_t shadowOrig[2][SHADOW_MAX], shadowFast[2][SHADOW_MAX];
static ogg_uint16_t shadowCount;
static ogg_int32_t shadow(codebook *book,ogg_int32_t **a,ogg_int32_t offset,
                          ogg_int16_t ch,oggpack_buffer *b,ogg_int16_t n,
                          ogg_int16_t point,ogg_int32_t *v){
  oggpack_buffer bs=*b;
  ogg_int16_t c,i,bad=0,r;
  ogg_int32_t rc;
  if(n>SHADOW_MAX || ch>2)return -3;	/* not compared */
  for(c=0;c<ch;c++)for(i=0;i<n;i++)shadowOrig[c][i]=a[c][offset+i];
  r=vv_fast(book,a,offset,ch,b,n,point,v);
  if(r==-1)return -3;
  for(c=0;c<ch;c++)for(i=0;i<n;i++){shadowFast[c][i]=a[c][offset+i]; a[c][offset+i]=shadowOrig[c][i];}
  rc=vv_add_c(book,a,offset,ch,&bs,n,point,v);
  if((r==0)!=(rc==0))bad=1;
  if(rc==0){
    for(c=0;c<ch;c++)for(i=0;i<n;i++)if(shadowFast[c][i]!=a[c][offset+i])bad=1;
    if(bs.headend!=b->headend || bs.headbit!=b->headbit || bs.headptr!=b->headptr ||
       bs.headpos!=b->headpos || bs.head!=b->head || bs.count!=b->count)bad=1;
  }
  if(bad)SHADOW_BAD();
  SHADOW_TICK();
  *b=bs;
  return rc;
}
#endif
#endif

ogg_int32_t vorbis_book_decodev_add(codebook *book,ogg_int32_t *a,
                                    oggpack_buffer *b,ogg_int16_t n,
                                    ogg_int16_t point,ogg_int32_t *v){
#if !defined(OGGV_HOST) || defined(OGGV_VVMODEL)
  if(book->used_entries>0){
    ogg_int16_t r;
#ifdef OGG_SHADOW
    ogg_int32_t rs=shadow(book,&a,0,1,b,n,point,v);
    if(rs!=-3)return rs;
#endif
    r=vv_fast(book,&a,0,1,b,n,point,v);
    if(r==0)return 0;
    if(r==-2)return -1;
  }
#endif
  return v_add_c(book,a,b,n,point,v);
}

ogg_int32_t vorbis_book_decodevv_add(codebook *book,ogg_int32_t **a,
                                     ogg_int32_t offset,ogg_int16_t ch,
                                     oggpack_buffer *b,ogg_int16_t n,
                                     ogg_int16_t point,ogg_int32_t *v){
#if !defined(OGGV_HOST) || defined(OGGV_VVMODEL)
  if(book->used_entries>0){
    ogg_int16_t r;
#ifdef OGG_SHADOW
    ogg_int32_t rs=shadow(book,a,offset,ch,b,n,point,v);
    if(rs!=-3)return rs;
#endif
    r=vv_fast(book,a,offset,ch,b,n,point,v);
    if(r==0)return 0;
    if(r==-2)return -1;
  }
#endif
  return vv_add_c(book,a,offset,ch,b,n,point,v);
}
