;******************************************************************************
;   OGGV_misca.asm - bobris: small per-sample loops of our Vorbis decoder in
;   assembly, the same results as the C they replace:
;     _ogg_bzero        (OGGV_misc.c)      clear memory
;     ogg_couple        (OGGV_mapping0.c)  channel decoupling
;     mdct_shift_right  (OGGV_mdct.c)      keep the right half for the lap
;     ogg_entry_fast    (OGGV_codebook.c)  one codebook entry, 16/16 trees
;
;   Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
;
;   Far mode; each routine says what it uses. The ones that change mode
;   bits give the caller's OVM, SXM, C16, FRCT back.
;******************************************************************************
	.mmregs
	.c_mode
	.def	__ogg_bzero, _ogg_couple, _mdct_shift_right, _ogg_entry_fast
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

;------------------------------------------------------------------------------
; void *_ogg_bzero(void *s, ogg_uint32_t n): n words of 0 from s; returns s.
; In pieces of at most 32768 words (one RPT each).
; Stack after FRAME -2: SP(0) repeat count, SP(4..5) n.
; Uses A, B, AR2, AR3.
;------------------------------------------------------------------------------
__ogg_bzero:
		FRAME	#-2
		NOP
		STLM	A, AR2				; where
		STLM	A, AR3				; returned
		DLD		*SP(4), B			; words left
bz_loop:
		BC		bz_done, BLEQ
		LD		B, -15, A			; 32768 or more left? (n is positive)
		BC		bz_last, AEQ
		ST		#07FFFh, *SP(0)		; a full piece of 32768
		RPT		*SP(0)
		ST		#0, *AR2+
		SUB		#4000h, 1, B		; - 32768
		B		bz_loop
bz_last:
		SUB		#1, B
		STL		B, *SP(0)
		RPT		*SP(0)
		ST		#0, *AR2+
bz_done:
		LDM		AR3, A
		FRAME	#2
		NOP
		FRET

;------------------------------------------------------------------------------
; void ogg_couple(ogg_int32_t *M, ogg_int32_t *A, ogg_int16_t n)
; for j < n: mag = M[j], ang = A[j];
;   mag > 0: ang > 0: A = mag - ang          else: A = mag, M = mag + ang
;   else:    ang > 0: A = mag + ang          else: A = mag, M = mag - ang
; Stack after 2 pushes and FRAME -2: SP(0) scratch, SP(1) n - 1,
; SP(2) caller's ST1, SP(6) A, SP(7) n. AR2 = M, AR3 = A, AR1 count.
;------------------------------------------------------------------------------
_ogg_couple:
		PSHM	AR1
		PSHM	ST1
		FRAME	#-2
		NOP
		STLM	A, AR2
		MVDK	*SP(6), AR3
		LD		*SP(7), B
		SUB		#1, B
		BC		cp_done, BLT
		STLM	B, AR1
		RSBX	OVM
		RSBX	FRCT
		RSBX	C16
		SSBX	SXM
cp_loop:
		DLD		*AR2, A				; mag
		DLD		*AR3, B				; ang
		BC		cp_mneg, ALEQ
		BC		cp_m1, BLEQ
		SUB		B, A				; mag > 0, ang > 0: A = mag - ang
		DST		A, *AR3
		B		cp_next
cp_m1:	DST		A, *AR3				; mag > 0, ang <= 0: A = mag, M = mag + ang
		ADD		B, A
		DST		A, *AR2
		B		cp_next
cp_mneg:
		BC		cp_m2, BLEQ
		ADD		B, A				; mag <= 0, ang > 0: A = mag + ang
		DST		A, *AR3
		B		cp_next
cp_m2:	DST		A, *AR3				; mag <= 0, ang <= 0: A = mag, M = mag - ang
		SUB		B, A
		DST		A, *AR2
cp_next:
		MAR		*+AR2(2)
		MAR		*+AR3(2)
		BANZ	cp_loop, *AR1-
cp_done:
		MODEBACK *SP(0), *SP(2)
		FRAME	#3
		NOP
		POPM	AR1
		FRET

;------------------------------------------------------------------------------
; void mdct_shift_right(ogg_int16_t n, ogg_int32_t *in, ogg_int32_t *right)
; for i < n/4: right[i] = in[2i + 1]
; Stack after FRAME -2: SP(0) count, SP(4) in, SP(5) right.
; Uses A, B, AR2, AR3.
;------------------------------------------------------------------------------
_mdct_shift_right:
		FRAME	#-2
		NOP
		SFTA	A, -2				; n / 4
		SUB		#1, A
		BC		sr_done, ALT
		STL		A, *SP(0)
		LD		*SP(4), B			; in + 1 (long)
		ADD		#2, B
		STLM	B, AR2
		MVDK	*SP(5), AR3
		NOP
		NOP
sr_loop:
		DLD		*AR2, A
		DST		A, *AR3+
		MAR		*+AR2(4)
		LD		*SP(0), B
		SUB		#1, B
		STL		B, *SP(0)
		BC		sr_loop, BGEQ
sr_done:
		FRAME	#2
		NOP
		FRET

;------------------------------------------------------------------------------
; ogg_int32_t ogg_entry_fast(const ogg_uint16_t *t, ogg_int16_t read,
;                            oggpack_buffer *b, const ogg_uint16_t *zero)
; One codebook entry for a 16/16 tree, as decode_packed_entry_number:
; when the look-ahead lies in the current reference, look 'read' bits,
; walk, advance by the bits used and return the entry; otherwise return
; -3 without touching b (the C does it). 'zero' points at a 0 word.
; Stack after 4 pushes and FRAME -2: SP(0) scratch, SP(1) entry,
; SP(2) caller's ST1, SP(8) read, SP(9) b, SP(10) zero.
; AR6 = t, AR2 = b, AR7 = zero, AR1 count, AR3 scratch.
;------------------------------------------------------------------------------
_ogg_entry_fast:
		PSHM	AR1
		PSHM	AR6
		PSHM	AR7
		PSHM	ST1
		FRAME	#-2
		NOP
		STLM	A, AR6
		MVDK	*SP(9), AR2
		MVDK	*SP(10), AR7
		RSBX	OVM
		RSBX	FRCT
		RSBX	C16
		RSBX	SXM
		BITF	*AR2, #8000h
		BC		ef_slow, TC
		DLD		*AR2, B				; read + headbit < headend * 8 ?
		SFTA	B, 3
		LD		*SP(8), A
		ADD		*AR2(2), A
		SUB		A, B
		BC		ef_slow, BLEQ
		LD		*AR2(4), B			; the five bytes from headpos
		SFTL	B, -1
		ADD		*AR2(3), B
		STLM	B, AR3
		LD		*AR2(2), B
		NEG		B
		STL		B, *SP(0)
		BITF	*AR2(4), #1
		BC		ef_odd, TC
		LD		*AR3(2), -8, A
		SFTA	A, 8
		LD		*AR3(1), B
		AND		#0FFh, B
		OR		B, A
		SFTA	A, 8
		LD		*AR3(1), -8, B
		OR		B, A
		SFTA	A, 8
		LD		*AR3, B
		AND		#0FFh, B
		OR		B, A
		SFTA	A, 8
		LD		*AR3, -8, B
		OR		B, A
		B		ef_gat
ef_odd:	LD		*AR3(2), B
		AND		#0FFh, B
		LD		B, A
		SFTA	A, 8
		LD		*AR3(2), -8, B
		OR		B, A
		SFTA	A, 8
		LD		*AR3(1), B
		AND		#0FFh, B
		OR		B, A
		SFTA	A, 8
		LD		*AR3(1), -8, B
		OR		B, A
		SFTA	A, 8
		LD		*AR3, B
		AND		#0FFh, B
		OR		B, A
ef_gat:	LD		*SP(0), ASM
		NOP
		LD		A, ASM, A
		LD		*SP(8), B
		SUB		#1, B
		STLM	B, AR1
		LDM		AR6, B				; t (node 0)
ef_walk:
		SFTL	A, -1
		ADDC	*AR7, B
		STLM	B, AR3
		NOP
		NOP
		LD		*AR3, B
		BITF	*AR3, #8000h
		BC		ef_leaf, TC
		LD		B, 1, B
		ADD		*(AR6), B			; + t (AR6 is memory-mapped)
		BANZ	ef_walk, *AR1-
		B		ef_slow
ef_leaf:
		AND		#7FFFh, B
		STL		B, *SP(1)
		LDM		AR1, B				; bits used: read - AR1, + headbit
		LD		*SP(8), A
		SUB		B, A
		ADD		*AR2(2), A
		AND		#7, A, B
		STL		B, *AR2(2)
		SFTL	A, -3
		STL		A, *SP(0)
		LD		*AR2(4), B
		ADD		*SP(0), B
		STL		B, *AR2(4)
		DLD		*AR2, B
		SUB		A, B
		DST		B, *AR2
		LD		*SP(1), A			; the entry (zero-extended)
		B		ef_out
ef_slow:
		SSBX	SXM
		NOP
		LD		#-3, A				; sign-extended
ef_out:
		MODEBACK *SP(0), *SP(2)
		FRAME	#3
		NOP
		POPM	AR7
		POPM	AR6
		POPM	AR1
		FRET
