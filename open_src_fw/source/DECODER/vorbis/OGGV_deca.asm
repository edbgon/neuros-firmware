;******************************************************************************
;   OGGV_deca.asm - bobris: two per-value loops of our Vorbis decoder in
;   assembly, the same arithmetic as the C (OGGV_codebook.c decode_map,
;   OGGV_floor1.c render_line).
;
;   Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
;
;   Variable shifts of longs are run-time helper calls in C; here they are
;   one instruction (LD acc, ASM, acc).
;   Mode inside: OVM = FRCT = C16 = 0, SXM = 1; the caller's bits come back.
;******************************************************************************
	.mmregs
	.c_mode
	.def	_ogg_dequant, _ogg_floor_line
	.ref	_FLOOR_m, _FLOOR_s
	.sect	".ogg_code"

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
; void ogg_dequant(ogg_int32_t *v, ogg_int16_t dim, const dqparm *p)
;   p: add (long, offset 0), qL 2, qH 3, big 4, nsh 5
;   v[i] = add + ((ogg_int32_t)(v * (qH:qL) mod 2^32) >> shift), v = the
;   low word of v[i] (16 bits); shift = (big ? 16 : 0) - nsh, nsh <= 0.
; Stack after the pushed ST1 and FRAME -1: SP(0) scratch, SP(1) caller's
; ST1, SP(4) dim, SP(5) p.
;------------------------------------------------------------------------------
_ogg_dequant:
		PSHM	ST1
		FRAME	#-1
		NOP
		STLM	A, AR2				; v
		MVDK	*SP(5), AR3			; p
		LD		*SP(4), B
		SUB		#1, B
		BC		dq_done, BLT
		STLM	B, AR4				; count - 1
		MODESET
		LD		*AR3(5), ASM		; - remaining shift
		BITF	*AR3(4), #1
		BC		dq_big, TC
dq_small:
		LD		*AR2(1), T			; v
		MPYU	*AR3(2), A			; v * qL
		MPYU	*AR3(3), B			; v * qH, low 16 bits << 16
		SFTL	B, 15			; << 16, low 32 bits
		SFTL	B, 1
		ADD		B, A
		SFTA	A, 8				; modulo 2^32, signed
		SFTA	A, -8
		LD		A, ASM, A			; >> shift
		DADD	*AR3, A				; + add
		DST		A, *AR2+
		BANZ	dq_small, *AR4-
		B		dq_done
dq_big:
		LD		*AR2(1), T
		MPYU	*AR3(2), A
		MPYU	*AR3(3), B
		SFTL	B, 15			; << 16, low 32 bits
		SFTL	B, 1
		ADD		B, A
		SFTA	A, 8
		SFTA	A, -8
		SFTA	A, -16				; the first 16 of the shift
		LD		A, ASM, A
		DADD	*AR3, A
		DST		A, *AR2+
		BANZ	dq_big, *AR4-
dq_done:
		MODEBACK *SP(0), *SP(1)
		FRAME	#2
		NOP
		FRET

;------------------------------------------------------------------------------
; void ogg_floor_line(ogg_int32_t *d, ogg_int16_t count, flparm *p)
;   p: err (long, 0), ady (long, 2), adx (long, 4), y 6, base 7, sy 8
;   count samples from d: d[x] = FROMDB(d[x], y), then the line steps:
;   err += ady; if(err >= adx) { err -= adx; y += sy; } else y += base.
;   FROMDB(d, y) = (d * fromdB[y]) >> 15 with fromdB = m * 2^(s-1)
;   (m = FLOOR_m[y], s = FLOOR_s[y]), exactly as OGGV_floor1.c:
;     him = dH * m (signed), lom = dL * m (unsigned)
;     s < 0:   (him + (lom >> 16)) >> -s
;     s >= 0:  (him << s) + (lom >> (16 - s))   (modulo 2^32; s <= 17)
; Stack after 2 pushes and FRAME -2: SP(0) scratch, SP(1) shift for ASM,
; SP(2) caller's ST1, SP(6) count, SP(7) p.
; AR2 = d, AR3 = p, AR4 = &FLOOR_m[y], AR5 = &FLOOR_s[y], AR7 = count.
;------------------------------------------------------------------------------
_ogg_floor_line:
		PSHM	AR7
		PSHM	ST1
		FRAME	#-2
		NOP
		STLM	A, AR2
		MVDK	*SP(7), AR3
		LD		*SP(6), B
		SUB		#1, B
		BC		fl_done, BLT
		STLM	B, AR7
		MODESET
fl_loop:
		LD		*AR3(6), B			; table pointers for y
		ADD		#_FLOOR_m, B
		STLM	B, AR4
		LD		*AR3(6), B
		ADD		#_FLOOR_s, B
		STLM	B, AR5
		NOP
		NOP
		LD		*AR4, T				; m
		MPYU	*AR2(1), B			; lom = dL * m
		LD		*AR5, A				; s
		BC		fl_neg, ALT
		; s >= 0: B = lom >> (16 - s), A = him << s
		SUB		#16, A
		STL		A, *SP(1)			; s - 16 (-16 .. 1)
		LD		*SP(1), ASM
		NOP
		LD		B, ASM, B
		LD		#0, A
		MACSU	*AR4, *AR2, A		; him = dH * m
		BITF	*AR5, #0010h		; s >= 16 (s is at most 17)
		BC		fl_big, TC
		LD		*AR5, ASM
		NOP
		LD		A, ASM, A
		B		fl_sum
fl_big:
		SFTA	A, 15				; << 16, then << s - 16 (ASM still holds it)
		SFTA	A, 1
		LD		A, ASM, A
fl_sum:
		ADD		B, A
		DST		A, *AR2
		B		fl_step
fl_neg:	; s < 0: (him + (lom >> 16)) >> -s
		STL		A, *SP(1)
		SFTL	B, -16
		LD		#0, A
		MACSU	*AR4, *AR2, A
		ADD		B, A
		LD		*SP(1), ASM
		NOP
		LD		A, ASM, A
		DST		A, *AR2
fl_step:	; the next sample on the line
		MAR		*+AR2(2)
		DLD		*AR3, A				; err + ady - adx
		DADD	*AR3(2), A
		DSUB	*AR3(4), A
		BC		fl_ge, AGEQ
		DADD	*AR3(4), A			; err += ady; y += base
		DST		A, *AR3
		LD		*AR3(6), A
		ADD		*AR3(7), A
		STL		A, *AR3(6)
		B		fl_next
fl_ge:	; err += ady - adx; y += sy
		DST		A, *AR3
		LD		*AR3(6), A
		ADD		*AR3(8), A
		STL		A, *AR3(6)
fl_next:
		BANZ	fl_loop, *AR7-
fl_done:
		MODEBACK *SP(0), *SP(2)
		FRAME	#3
		NOP
		POPM	AR7
		FRET
