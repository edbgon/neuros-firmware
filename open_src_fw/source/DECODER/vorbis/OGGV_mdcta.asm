;******************************************************************************
;   OGGV_mdcta.asm - bobris: the inner loops of our Vorbis MDCT
;   (OGGV_mdct.c) in assembly; the same arithmetic as the C, bit for bit.
;
;   Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
;
;   M(r, t) = (r * t) >> 16 for a 32-bit r and an unsigned Q16 table value
;   t, exactly as MULT32x16_s16 (OGGV_misc.h):
;       MPYU  rL * t (unsigned), >> 16, then MACSU + rH * t (signed x
;       unsigned): 4 instructions.
;   r values are kept as longs (high word first, even address); the
;   XPROD/XNPROD rotations read two of them through AR2/AR3 and the two
;   table values through AR4 (t) and AR5 (v).
;
;   Mode: OVM = FRCT = C16 = 0, SXM = 0 (all sums are taken modulo 2^32
;   as the C does, and the table compares are unsigned); the caller's four
;   bits come back at the end. Far mode; uses AR0, AR2-AR5, T, A, B; AR6
;   and AR7 saved.
;******************************************************************************
	.mmregs
	.c_mode
	.def	_mdct_butterfly_generic, _mdct_presymmetry, _mdct_step7, _mdct_step8d
	.def	_ogg_lapA, _ogg_lapB, _mdct_bitreverse
	.ref	_sincos_lookup1
	.ref	_sincos_lookup0
	.sect	".ogg_code"

; acc = M(*rp, *tp)
MQ	.macro	acc, rp, tp
		LD		*:tp:, T
		MPYU	*:rp:(1), :acc:
		SFTL	:acc:, -16
		MACSU	*:tp:, *:rp:, :acc:
	.endm

; XPROD31(a=*AR2, b=*AR3, t=*tp, v=*vp): x = M(a,t) + M(b,v), y = M(b,t) - M(a,v)
XPROD	.macro	xdst, ydst, tp, vp
		MQ		A, AR2, :tp:
		MQ		B, AR3, :vp:
		ADD		B, A
		DST		A, :xdst:
		MQ		A, AR3, :tp:
		MQ		B, AR2, :vp:
		SUB		B, A
		DST		A, :ydst:
	.endm

; XNPROD31: x = M(a,t) - M(b,v), y = M(b,t) + M(a,v)
XNPROD	.macro	xdst, ydst, tp, vp
		MQ		A, AR2, :tp:
		MQ		B, AR3, :vp:
		SUB		B, A
		DST		A, :xdst:
		MQ		A, AR3, :tp:
		MQ		B, AR2, :vp:
		ADD		B, A
		DST		A, :ydst:
	.endm

;------------------------------------------------------------------------------
; void mdct_butterfly_generic(ogg_int32_t *x, ogg_int16_t points, ogg_int16_t step)
; Stack after 3 pushes and FRAME -11: SP(0..7) r0..r3, SP(8) end of the
; table walk, SP(9) its start, SP(10) scratch, SP(11) caller's ST1,
; SP(16) points, SP(17) step.
; AR6 = x1, AR7 = x2 (longs: 2 words each), AR0 = step.
;------------------------------------------------------------------------------
_mdct_butterfly_generic:
		PSHM	AR6
		PSHM	AR7
		PSHM	ST1
		FRAME	#-11
		RSBX	OVM
		RSBX	FRCT
		RSBX	C16
		RSBX	SXM
		STL		A, *SP(10)			; x
		; x1 = x + points - 4, x2 = x + points/2 - 4 (longs)
		LD		*SP(16), B
		SUB		#4, B
		SFTL	B, 1
		ADD		*SP(10), B
		STLM	B, AR6
		LD		*SP(16), B
		SFTL	B, -1
		SUB		#4, B
		SFTL	B, 1
		ADD		*SP(10), B
		STLM	B, AR7
		LD		*SP(17), B
		STLM	B, AR0
		ST		#_sincos_lookup0 + 1024, *SP(8)
		ST		#_sincos_lookup0, *SP(9)
		STM		#_sincos_lookup0, AR4
		STM		#_sincos_lookup0 + 1, AR5
		; r slots for the first rotation: a = r1, b = r0
		MVMM	SP, AR3
		MVMM	SP, AR2
		NOP
		NOP
		MAR		*+AR2(2)

bfg_loop1:
		; r0 = x1[0]-x1[1]; x1[0] += x1[1]
		DLD		*AR6, A
		DLD		*AR6(2), B
		SUB		B, A
		DST		A, *SP(0)
		DLD		*AR6, A
		ADD		B, A
		DST		A, *AR6
		; r1 = x1[3]-x1[2]; x1[2] += x1[3]
		DLD		*AR6(6), A
		DLD		*AR6(4), B
		SUB		B, A
		DST		A, *SP(2)
		DLD		*AR6(6), A
		ADD		B, A
		DST		A, *AR6(4)
		; r2 = x2[1]-x2[0]; x1[1] = x2[1]+x2[0]
		DLD		*AR7(2), A
		DLD		*AR7, B
		SUB		B, A
		DST		A, *SP(4)
		DLD		*AR7(2), A
		ADD		B, A
		DST		A, *AR6(2)
		; r3 = x2[3]-x2[2]; x1[3] = x2[3]+x2[2]
		DLD		*AR7(6), A
		DLD		*AR7(4), B
		SUB		B, A
		DST		A, *SP(6)
		DLD		*AR7(6), A
		ADD		B, A
		DST		A, *AR6(6)
		; XPROD31(r1, r0, T[0], T[1], &x2[0], &x2[2])
		XPROD	*AR7, *AR7(4), AR4, AR5
		; XPROD31(r2, r3, T[0], T[1], &x2[1], &x2[3])
		MAR		*+AR2(2)			; r2
		MAR		*+AR3(6)			; r3
		XPROD	*AR7(2), *AR7(6), AR4, AR5
		MAR		*+AR2(-2)			; back to r1
		MAR		*+AR3(-6)			; back to r0
		; T += step; x1 -= 4; x2 -= 4
		MAR		*AR4+0
		MAR		*AR5+0
		MAR		*+AR6(-8)
		MAR		*+AR7(-8)
		LDM		AR4, A
		SUB		*SP(8), A
		BC		bfg_loop1, ALT

		; second half: a = r0, b = r1 first
		MAR		*+AR2(-2)			; r0
		MAR		*+AR3(2)			; r1
bfg_loop2:
		; r0 = x1[0]-x1[1]; x1[0] += x1[1]
		DLD		*AR6, A
		DLD		*AR6(2), B
		SUB		B, A
		DST		A, *SP(0)
		DLD		*AR6, A
		ADD		B, A
		DST		A, *AR6
		; r1 = x1[2]-x1[3]; x1[2] += x1[3]
		DLD		*AR6(4), A
		DLD		*AR6(6), B
		SUB		B, A
		DST		A, *SP(2)
		DLD		*AR6(4), A
		ADD		B, A
		DST		A, *AR6(4)
		; r2 = x2[0]-x2[1]; x1[1] = x2[1]+x2[0]
		DLD		*AR7, A
		DLD		*AR7(2), B
		SUB		B, A
		DST		A, *SP(4)
		DLD		*AR7, A
		ADD		B, A
		DST		A, *AR6(2)
		; r3 = x2[3]-x2[2]; x1[3] = x2[3]+x2[2]
		DLD		*AR7(6), A
		DLD		*AR7(4), B
		SUB		B, A
		DST		A, *SP(6)
		DLD		*AR7(6), A
		ADD		B, A
		DST		A, *AR6(6)
		; XNPROD31(r0, r1, T[0], T[1], &x2[0], &x2[2])
		XNPROD	*AR7, *AR7(4), AR4, AR5
		; XNPROD31(r3, r2, T[0], T[1], &x2[1], &x2[3])
		MAR		*+AR2(6)			; r3
		MAR		*+AR3(2)			; r2
		XNPROD	*AR7(2), *AR7(6), AR4, AR5
		MAR		*+AR2(-6)			; back to r0
		MAR		*+AR3(-2)			; back to r1
		; T -= step; x1 -= 4; x2 -= 4
		MAR		*AR4-0
		MAR		*AR5-0
		MAR		*+AR6(-8)
		MAR		*+AR7(-8)
		LDM		AR4, A
		SUB		*SP(9), A
		BC		bfg_loop2, AGT

		; give back the caller's OVM, SXM, C16, FRCT (ST1 bits 9..6)
		LDM		ST1, B
		AND		#0FC3Fh, B
		STL		B, *SP(10)
		LD		*SP(11), B
		AND		#03C0h, B
		OR		*SP(10), B
		STLM	B, ST1
		FRAME	#12					; the frame and the pushed ST1
		NOP
		POPM	AR7
		POPM	AR6
		FRET

; give back the caller's OVM, SXM, C16, FRCT (ST1 bits 9..6)
MODEBACK	.macro	scratch, saved
		LDM		ST1, B
		AND		#0FC3Fh, B
		STL		B, :scratch:
		LD		:saved:, B
		AND		#03C0h, B
		OR		:scratch:, B
		STLM	B, ST1
	.endm

MODESET	.macro
		RSBX	OVM
		RSBX	FRCT
		RSBX	C16
		SSBX	SXM
	.endm

;------------------------------------------------------------------------------
; void mdct_presymmetry(ogg_int32_t *in, ogg_int16_t n2, ogg_int16_t step)
; Tremor's presymmetry: three passes of n2/8 rotations each.
; Stack after 4 pushes and FRAME -12: SP(0..7) four longs, SP(8) scratch,
; SP(9) in, SP(10) passes - 1, SP(12) caller's ST1, SP(18) n2, SP(19) step.
;------------------------------------------------------------------------------
_mdct_presymmetry:
		PSHM	AR1
		PSHM	AR6
		PSHM	AR7
		PSHM	ST1
		FRAME	#-12
		MODESET
		STL		A, *SP(9)
		LD		*SP(19), B
		STLM	B, AR0
		LD		*SP(18), B
		SFTL	B, -3
		SUB		#1, B
		STL		B, *SP(10)
		LD		*SP(18), B			; aX = in + n2 - 3
		SUB		#3, B
		SFTL	B, 1
		ADD		*SP(9), B
		STLM	B, AR6
		STM		#_sincos_lookup0, AR4
		STM		#_sincos_lookup0 + 1, AR5
		MVMM	SP, AR2				; a = slot 0
		MVMM	SP, AR3
		MVDK	*SP(10), AR1
		NOP
		NOP
		MAR		*+AR3(2)			; b = slot 1
ps_l1:	; XPROD31(aX[0], aX[2], T[0], T[1], &aX[0], &aX[2]); T += step
		DLD		*AR6, A
		DST		A, *SP(0)
		DLD		*AR6(4), A
		DST		A, *SP(2)
		XPROD	*AR6, *AR6(4), AR4, AR5
		MAR		*AR4+0
		MAR		*AR5+0
		MAR		*+AR6(-8)
		BANZ	ps_l1, *AR1-
		MVDK	*SP(10), AR1
		NOP
		NOP
ps_l2:	; XPROD31(aX[0], aX[2], T[1], T[0], ...); T -= step
		DLD		*AR6, A
		DST		A, *SP(0)
		DLD		*AR6(4), A
		DST		A, *SP(2)
		XPROD	*AR6, *AR6(4), AR5, AR4
		MAR		*AR4-0
		MAR		*AR5-0
		MAR		*+AR6(-8)
		BANZ	ps_l2, *AR1-
		LD		*SP(18), B			; aX = in + n2 - 4, bX = in, T = table
		SUB		#4, B
		SFTL	B, 1
		ADD		*SP(9), B
		STLM	B, AR6
		MVDK	*SP(9), AR7
		STM		#_sincos_lookup0, AR4
		STM		#_sincos_lookup0 + 1, AR5
		MVDK	*SP(10), AR1
		MAR		*+AR2(6)			; a = slot 3 (ro2)
		MAR		*+AR3(2)			; b = slot 2 (ro0)
		NOP
ps_l3:	; ri0, ri2 = aX[0], aX[2]; ro0, ro2 = bX[0], bX[2]
		DLD		*AR6, A
		DST		A, *SP(0)
		DLD		*AR6(4), A
		DST		A, *SP(2)
		DLD		*AR7, A
		DST		A, *SP(4)
		DLD		*AR7(4), A
		DST		A, *SP(6)
		; XNPROD31(ro2, ro0, T[1], T[0], &aX[0], &aX[2]); T += step
		XNPROD	*AR6, *AR6(4), AR5, AR4
		MAR		*AR4+0
		MAR		*AR5+0
		; XNPROD31(ri2, ri0, T[0], T[1], &bX[0], &bX[2])
		MAR		*+AR2(-4)			; slot 1 (ri2)
		MAR		*+AR3(-4)			; slot 0 (ri0)
		XNPROD	*AR7, *AR7(4), AR4, AR5
		MAR		*+AR2(4)
		MAR		*+AR3(4)
		MAR		*+AR6(-8)
		MAR		*+AR7(8)
		BANZ	ps_l3, *AR1-
		MODEBACK *SP(8), *SP(12)
		FRAME	#13
		NOP
		POPM	AR7
		POPM	AR6
		POPM	AR1
		FRET

;------------------------------------------------------------------------------
; void mdct_step7(ogg_int32_t *x, ogg_int16_t n, ogg_int16_t step)
; Stack after 3 pushes and FRAME -13: SP(0,2,4,6) r0..r3, SP(8,10) the two
; halved sums, SP(12) end of the table walk, SP(13) caller's ST1,
; SP(18) n, SP(19) step. AR6 = w0, AR7 = w1.
;------------------------------------------------------------------------------
; MULT32(r, t) = M(r, t) >> 1
S7OUT	.macro
		DLD		*AR6(2), A			; (w0[1] + w1[1]) >> 1
		DADD	*AR7(2), A
		SFTA	A, -1
		DST		A, *SP(8)
		DLD		*AR6, A				; (w0[0] - w1[0]) >> 1
		DSUB	*AR7, A
		SFTA	A, -1
		DST		A, *SP(10)
		DLD		*SP(8), A			; w0[0] = r0 + r2
		DADD	*SP(4), A
		DST		A, *AR6
		DLD		*SP(10), A			; w0[1] = r1 + r3
		DADD	*SP(6), A
		DST		A, *AR6(2)
		DLD		*SP(8), A			; w1[0] = r0 - r2
		DSUB	*SP(4), A
		DST		A, *AR7
		DLD		*SP(6), A			; w1[1] = r3 - r1
		DSUB	*SP(10), A
		DST		A, *AR7(2)
	.endm

S7IN	.macro
		MAR		*+AR7(-4)			; w1 -= 2
		DLD		*AR6, A				; r0 = w0[0] + w1[0]
		DADD	*AR7, A
		DST		A, *SP(0)
		DLD		*AR7(2), A			; r1 = w1[1] - w0[1]
		DSUB	*AR6(2), A
		DST		A, *SP(2)
	.endm


_mdct_step7:
		PSHM	AR6
		PSHM	AR7
		PSHM	ST1
		FRAME	#-13
		MODESET
		STLM	A, AR6				; w0 = x
		LD		*SP(18), B			; w1 = x + n/2 (longs)
		ADD		A, B
		STLM	B, AR7
		LD		*SP(19), B
		STLM	B, AR0
		LD		*SP(19), B			; T: step >= 4: lookup0 + step/2, else lookup1
		SUB		#4, B
		BC		s7ta, BGEQ
		STM		#_sincos_lookup1, AR4
		B		s7tb
s7ta:
		LD		*SP(19), B
		SFTA	B, -1
		ADD		#_sincos_lookup0, B
		STLM	B, AR4
s7tb:
		NOP
		NOP
		LDM		AR4, B
		ADD		#1, B
		STLM	B, AR5
		LDM		AR4, B
		ADD		#1024, B
		STL		B, *SP(12)
		MVMM	SP, AR2				; r0
		MVMM	SP, AR3
		NOP
		NOP
		MAR		*+AR3(2)			; r1
s7_l1:
		S7IN
		MQ		A, AR2, AR5			; r2 = MULT32(r0,T[1]) + MULT32(r1,T[0])
		SFTA	A, -1
		MQ		B, AR3, AR4
		SFTA	B, -1
		ADD		B, A
		DST		A, *SP(4)
		MQ		A, AR3, AR5			; r3 = MULT32(r1,T[1]) - MULT32(r0,T[0])
		SFTA	A, -1
		MQ		B, AR2, AR4
		SFTA	B, -1
		SUB		B, A
		DST		A, *SP(6)
		MAR		*AR4+0
		MAR		*AR5+0
		S7OUT
		MAR		*+AR6(4)			; w0 += 2
		LDM		AR4, A
		SUB		*SP(12), A
		BC		s7_l1, ALT
s7_l2:
		S7IN
		MAR		*AR4-0				; T -= step
		MAR		*AR5-0
		MQ		A, AR2, AR4			; r2 = MULT32(r0,T[0]) + MULT32(r1,T[1])
		SFTA	A, -1
		MQ		B, AR3, AR5
		SFTA	B, -1
		ADD		B, A
		DST		A, *SP(4)
		MQ		A, AR3, AR4			; r3 = MULT32(r1,T[0]) - MULT32(r0,T[1])
		SFTA	A, -1
		MQ		B, AR2, AR5
		SFTA	B, -1
		SUB		B, A
		DST		A, *SP(6)
		S7OUT
		MAR		*+AR6(4)
		LDM		AR6, A				; while w0 < w1
		LDM		AR7, B
		SUB		B, A
		BC		s7_l2, ALT
		MODEBACK *SP(8), *SP(13)
		FRAME	#14
		NOP
		POPM	AR7
		POPM	AR6
		FRET

;------------------------------------------------------------------------------
; void mdct_step8d(ogg_int32_t *x, ogg_int16_t n, ogg_int16_t step)
; Tremor's mdct_step8 for step (already >> 2) > 1:
;   do { XPROD31(x[0], -x[1], T[0], T[1], x, x+1); T += step; x += 2; } while (x < x + n/2)
; Stack after 2 pushes and FRAME -6: SP(0,2) the two longs, SP(4) end,
; SP(5) scratch, SP(6) caller's ST1, SP(10) n, SP(11) step.
;------------------------------------------------------------------------------
_mdct_step8d:
		PSHM	AR6
		PSHM	ST1
		FRAME	#-6
		MODESET
		STLM	A, AR6
		LD		*SP(10), B
		ADD		A, B
		STL		B, *SP(4)			; end = x + n/2 longs
		LD		*SP(11), B
		STLM	B, AR0
		LD		*SP(11), B			; T: step >= 4: lookup0 + step/2, else lookup1
		SUB		#4, B
		BC		s8ta, BGEQ
		STM		#_sincos_lookup1, AR4
		B		s8tb
s8ta:
		LD		*SP(11), B
		SFTA	B, -1
		ADD		#_sincos_lookup0, B
		STLM	B, AR4
s8tb:
		NOP
		NOP
		LDM		AR4, B
		ADD		#1, B
		STLM	B, AR5
		MVMM	SP, AR2
		MVMM	SP, AR3
		NOP
		NOP
		MAR		*+AR3(2)
s8_l:
		DLD		*AR6, A
		DST		A, *SP(0)
		DLD		*AR6(2), A
		NEG		A
		DST		A, *SP(2)
		XPROD	*AR6, *AR6(2), AR4, AR5
		MAR		*AR4+0
		MAR		*AR5+0
		MAR		*+AR6(4)
		LDM		AR6, A
		LDU		*SP(4), B
		SUB		B, A
		BC		s8_l, ALT
		MODEBACK *SP(5), *SP(6)
		FRAME	#7
		NOP
		POPM	AR6
		FRET

;------------------------------------------------------------------------------
; The cross-lap loops of mdct_unroll_lap (OGGV_mdct.c), n samples each:
; void ogg_lapA(ogg_int32_t *r, ogg_int32_t *l, const ogg_uint16_t *wR,
;               const ogg_uint16_t *wL, ogg_int16_t *out, ogg_int16_t n)
;   l -= 2; *out++ = CLIP_TO_15((M(*--r, *--wR) + M(*l, *wL++)) >> 9)
; void ogg_lapB(...same...)
;   *out++ = CLIP_TO_15((M(*r++, *--wR) - M(*l, *wL++)) >> 9); l += 2
; The clip: << 7 and saturate to 32 bits, then the high word.
; Stack after 3 pushes and FRAME -1: SP(0) scratch, SP(1) caller's ST1,
; SP(6) l, SP(7) wR, SP(8) wL, SP(9) out, SP(10) n.
; AR2 = r, AR3 = l, AR4 = wR, AR5 = wL, AR6 = out, AR7 = count.
;------------------------------------------------------------------------------
LAPSET	.macro
		STLM	A, AR2
		MVDK	*SP(6), AR3
		MVDK	*SP(7), AR4
		MVDK	*SP(8), AR5
		MVDK	*SP(9), AR6
		MODESET
	.endm

_ogg_lapA:
		PSHM	AR6
		PSHM	AR7
		PSHM	ST1
		FRAME	#-1
		NOP
		LD		*SP(10), B
		BC		la_done, BLEQ
		SUB		#1, B
		STLM	B, AR7
		LAPSET
la_l:
		MAR		*+AR2(-2)
		MAR		*AR4-
		MAR		*+AR3(-4)
		MQ		A, AR2, AR4
		MQ		B, AR3, AR5
		ADD		B, A
		SFTA	A, 7
		SAT		A
		STH		A, *AR6+
		MAR		*AR5+
		BANZ	la_l, *AR7-
la_done:
		MODEBACK *SP(0), *SP(1)
		FRAME	#2
		NOP
		POPM	AR7
		POPM	AR6
		FRET

_ogg_lapB:
		PSHM	AR6
		PSHM	AR7
		PSHM	ST1
		FRAME	#-1
		NOP
		LD		*SP(10), B
		BC		lb_done, BLEQ
		SUB		#1, B
		STLM	B, AR7
		LAPSET
lb_l:
		MAR		*AR4-
		MQ		A, AR2, AR4
		MQ		B, AR3, AR5
		SUB		B, A
		SFTA	A, 7
		SAT		A
		STH		A, *AR6+
		MAR		*+AR2(2)
		MAR		*+AR3(4)
		MAR		*AR5+
		BANZ	lb_l, *AR7-
lb_done:
		MODEBACK *SP(0), *SP(1)
		FRAME	#2
		NOP
		POPM	AR7
		POPM	AR6
		FRET

;------------------------------------------------------------------------------
; void mdct_bitreverse(ogg_int32_t *x, ogg_int16_t n, ogg_int16_t shift)
;   bit = 0; w = x + n/2 (longs)
;   do { b = bitrev12(bit++); xx = x + (b >> shift); w -= 2;
;        if(w > xx) { swap xx[0], w[0]; swap xx[1], w[1]; } } while(w > x);
;   bitrev12 from three 4-bit reversals (br_tab).
; Stack after 3 pushes and FRAME -5: SP(0) bit, SP(1) b, SP(2) -shift,
; SP(3) x, SP(4) scratch, SP(5) caller's ST1, SP(10) n, SP(11) shift.
; AR6 = w, AR2 = xx.
;------------------------------------------------------------------------------
	.sect	".ogg_tables"
br_tab:	.word	0, 8, 4, 12, 2, 10, 6, 14, 1, 9, 5, 13, 3, 11, 7, 15
	.sect	".ogg_code"

BRNIB	.macro	shiftin, shiftout
		LD		*SP(0), :shiftin:, B		; nibble of bit
		AND		#0Fh, B
		ADD		#br_tab, B
		STLM	B, AR3
		NOP
		NOP
		LD		*AR3, :shiftout:, B
		OR		B, A
	.endm

_mdct_bitreverse:
		PSHM	AR6
		PSHM	AR7
		PSHM	ST1
		FRAME	#-5
		RSBX	OVM
		RSBX	FRCT
		RSBX	C16
		RSBX	SXM					; indices are unsigned
		STL		A, *SP(3)			; x
		LD		*SP(10), B			; w = x + n words
		ADD		A, B
		STLM	B, AR6
		LD		*SP(11), B
		NEG		B
		STL		B, *SP(2)
		ST		#0, *SP(0)
br_loop:
		LD		#0, A				; b = bitrev12(bit)
		BRNIB	-8, 0				; bits 8..11 -> 0..3
		BRNIB	-4, 4				; bits 4..7 -> 4..7
		BRNIB	0, 8				; bits 0..3 -> 8..11
		ADDM	#1, *SP(0)			; bit++
		LD		*SP(2), ASM			; b >> shift
		NOP
		LD		A, ASM, A
		SFTL	A, 1				; longs -> words
		ADD		*SP(3), A
		STLM	A, AR2				; xx
		MAR		*+AR6(-4)			; w -= 2
		LDM		AR6, B
		SUB		A, B				; w > xx: swap
		BC		br_next, BLEQ
		DLD		*AR2, A
		DLD		*AR6, B
		DST		B, *AR2
		DST		A, *AR6
		DLD		*AR2(2), A
		DLD		*AR6(2), B
		DST		B, *AR2(2)
		DST		A, *AR6(2)
br_next:
		LDM		AR6, A				; while w > x
		SUB		*SP(3), A
		BC		br_loop, AGT
		LDM		ST1, B				; give back OVM, SXM, C16, FRCT
		AND		#0FC3Fh, B
		STL		B, *SP(4)
		LD		*SP(5), B
		AND		#03C0h, B
		OR		*SP(4), B
		STLM	B, ST1
		FRAME	#6
		NOP
		POPM	AR7
		POPM	AR6
		FRET
