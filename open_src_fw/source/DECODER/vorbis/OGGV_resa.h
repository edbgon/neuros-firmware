/* OGGV_resa.h - bobris: parameters of the residue loop in assembly
   (OGGV_resa.asm; the C side in OGGV_codebook.c). Offsets in words on
   the DSP, checked in OGGV_codebook.c.
   Copyright (c) 2026 bobris. Same licence as the rest of the firmware. */
#ifndef OGGV_RESA_H
#define OGGV_RESA_H
#include "OGGV_ogg.h"
typedef struct {
  ogg_uint16_t *t;              /* 0  decode table (16/16) */
  ogg_int16_t   read;           /* 1  longest codeword */
  ogg_int16_t   dim;            /* 2 */
  ogg_int16_t   nqb;            /* 3  -q_bits */
  ogg_uint16_t  qmask;          /* 4  (1 << q_bits) - 1 */
  ogg_uint16_t  qL, qH;         /* 5, 6  dequantising (see dq_setup) */
  ogg_int16_t   big, nsh;       /* 7, 8 */
  ogg_int16_t   ch;             /* 9 */
  ogg_int32_t   add;            /* 10 */
  ogg_int32_t  *p0, *p1;        /* 12, 13  where the next values go */
  ogg_int16_t   chptr, rem;     /* 14, 15  channel next, additions left */
  ogg_uint16_t  vtmp[8];        /* 16 */
  ogg_uint16_t  zero;           /* 24 */
} vvparm;
#endif
