;******************************************************************************
;   FLAC_loops.asm - bobris: the per-sample loops of the FLAC encoder. The C in
;   FLAC_enc.c (FE_C_LOOPS) is the model; tools/flacenctest compares the two.
;   Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
;
;   Far mode, first argument in A, the others on the stack. OVM, SXM, C16 and
;   FRCT of the caller come back.
;******************************************************************************
	.mmregs
	.c_mode
	.def	_fe_sums, _fe_stereo, _fe_diff, _fe_part, _fe_rice, _fe_crc, _fe_shift
	.sect	".wavr_code"

MODEBACK	.macro	scratch, saved
		LDM		ST1, B
		AND		#0FC3Fh, B
		STL		B, :scratch:
		LD		:saved:, B
		AND		#03C0h, B
		OR		:scratch:, B
		STLM	B, ST1
	.endm

; n (odd) words of locals at SP(0); saved ST1 at SP(n); arguments from SP(n+3)
ENTER	.macro	n
		STLM	A, AR2
		PSHM	ST1
		FRAME	#-:n:
		NOP
		RSBX	OVM
		RSBX	C16
		RSBX	FRCT
		SSBX	SXM
		NOP
	.endm
LEAVE	.macro	n
		MODEBACK *SP(0), *SP(:n:)
		FRAME	#:n: + 1
		NOP
		FRET
	.endm

; void fe_sums(const fe_s32 *w, fe_s16 n, fe_s32 *st): st = sum0, last0, ... sum3,
; last3, sum4 (longs)
ONESUM	.macro
		ABS		A, B
		DADD	*AR3, B
		DST		B, *AR3+
		LD		A, B
		DSUB	*AR3, B
		DST		A, *AR3+
		LD		B, A
	.endm
_fe_sums:
		ENTER	1
		MVDK	*SP(5), AR3
		LD		*SP(4), A
		SUB		#1, A
		STLM	A, AR4
		STM		#16, AR0
		NOP
sums_l:
		DLD		*AR2+, A
		ONESUM
		ONESUM
		ONESUM
		ONESUM
		ABS		A, B
		DADD	*AR3, B
		DST		B, *AR3
		MAR		*AR3-0
		BANZ	sums_l, *AR4-
		LEAVE	1

; void fe_stereo(const fe_s16 *l, const fe_s16 *r, fe_s16 n, fe_s32 *sum): of the
; second differences x, y: |x|, |y|, |x - y|, |(x + y) >> 1|
_fe_stereo:
		ENTER	5
		MVDK	*SP(8), AR3
		MVDK	*SP(10), AR4
		LD		*SP(9), A
		SUB		#1, A
		STLM	A, AR5
		STM		#6, AR0
		NOP
ster_l:
		LD		*AR2+, A
		SUB		*AR2+, 1, A
		ADD		*AR2-, A
		LD		*AR3+, B
		SUB		*AR3+, 1, B
		ADD		*AR3-, B
		DST		A, *SP(0)
		DST		B, *SP(2)
		ABS		A, A
		DADD	*AR4, A
		DST		A, *AR4+
		ABS		B, B
		DADD	*AR4, B
		DST		B, *AR4+
		DLD		*SP(0), A
		DSUB	*SP(2), A
		ABS		A, A
		DADD	*AR4, A
		DST		A, *AR4+
		DLD		*SP(0), A
		DADD	*SP(2), A
		SFTA	A, -1
		ABS		A, A
		DADD	*AR4, A
		DST		A, *AR4-0
		BANZ	ster_l, *AR5-
		LEAVE	5

; void fe_diff(fe_s32 *last, fe_s16 n): w[i] -= w[i - 1], n times down from last
_fe_diff:
		ENTER	1
		STLM	A, AR3
		LD		*SP(4), A
		SUB		#1, A
		STLM	A, AR4
		NOP
		NOP
diff_l:
		DLD		*AR2-, A
		DSUB	*AR2, A
		DST		A, *AR3-
		BANZ	diff_l, *AR4-
		LEAVE	1

; void fe_part(const fe_s32 *w, fe_s16 n, fe_s32 *res): sum and or of |w|
_fe_part:
		ENTER	1
		MVDK	*SP(5), AR3
		LD		*SP(4), A
		SUB		#1, A
		STLM	A, AR4
		LD		#0, B
		LD		#0, A
		DST		A, *AR3
part_l:
		DLD		*AR2+, A
		ABS		A, A
		OR		A, B
		DADD	*AR3, A
		DST		A, *AR3
		BANZ	part_l, *AR4-
		MAR		*AR3+
		MAR		*AR3+
		DST		B, *AR3
		LEAVE	1

; void fe_rice(fe_bits *b, const fe_s32 *w, fe_s16 n, fe_s16 k): Rice codes of n values
; below 2^14. b = cur, room, out. SP: 0 scratch, 1 bits, 2 zigzag, 3 -k, 4 1 << k,
; 5 mask, 6 room, 7 b, 8 q, 9 scratch; AR5 out, B cur (the high part is junk)
PUTBITS	.macro					; A value, bits in SP(1)
		LD		*SP(1), T
		STL		A, *SP(9)
		NORM	B
		LDU		*SP(9), A
		OR		A, B
		LD		*SP(6), A
		SUB		*SP(1), A
		STL		A, *SP(6)
		BC		pb?, AGT
		LD		*SP(6), T
		NOP
		NORM	B, A
		STL		A, *AR5+
		ADDM	#16, *SP(6)
pb?:
	.endm
_fe_rice:
		ENTER	11
		STL		A, *SP(7)
		LDU		*AR2+, B			; cur
		LD		*AR2+, A
		STL		A, *SP(6)
		MVDK	*AR2, AR5
		LD		*SP(16), A			; k
		NEG		A
		STL		A, *SP(3)
		LD		*SP(16), T
		LD		#1, A
		NORM	A
		STL		A, *SP(4)
		SUB		#1, A
		STL		A, *SP(5)
		LD		*SP(14), A
		ADD		#1, A				; low words
		STLM	A, AR2
		LD		*SP(15), A
		SUB		#1, A
		STLM	A, AR4
		STM		#2, AR0
		NOP
rice_l:
		LD		*AR2+0, A
		LD		*SP(3), T
		SFTA	A, 1
		BC		rice_p, AGEQ
		NEG		A
		SUB		#1, A
rice_p:
		STL		A, *SP(2)
		NORM	A					; q
		STL		A, *SP(8)
		SUB		*SP(3), A
		ADD		#1, A				; q + 1 + k bits
		STL		A, *SP(1)
		SUB		#16, A
		BC		rice_z, AGT
rice_v:
		LD		*SP(2), A
		AND		*SP(5), A
		OR		*SP(4), A
		PUTBITS
		BANZ	rice_l, *AR4-
		B		rice_e
rice_z:								; the zeros first
		LD		*SP(8), A
		SUB		#16, A
		BC		rice_y, ALT
		STL		A, *SP(8)
		ST		#16, *SP(1)
		LD		#0, A
		PUTBITS
		B		rice_z
rice_y:
		LD		*SP(8), A
		BC		rice_x, AEQ
		STL		A, *SP(1)
		LD		#0, A
		PUTBITS
rice_x:
		LD		#1, A
		SUB		*SP(3), A
		STL		A, *SP(1)
		B		rice_v
rice_e:
		MVDK	*SP(7), AR2
		NOP
		NOP
		STL		B, *AR2+
		LD		*SP(6), A
		STL		A, *AR2+
		MVKD	AR5, *AR2
		LEAVE	11

; fe_u16 fe_crc(const fe_u16 *p, fe_u16 n, const fe_u16 *t): CRC-16 of n words
_fe_crc:
		ENTER	1
		LD		*SP(4), A
		SUB		#1, A
		STLM	A, AR4
		LD		#0, A
		NOP
crc_l:
		XOR		*AR2+, A
		SFTL	A, -8, B
		ADD		*SP(5), B
		STLM	B, AR3
		AND		#00FFh, A, A
		NOP
		LDU		*AR3, B
		SFTL	B, -8
		XOR		B, A
		LDU		*AR3, B
		ADD		*SP(5), A
		STLM	A, AR3
		SFTL	B, 8
		NOP
		LDU		*AR3, A
		XOR		B, A
		AND		#0FFFFh, A, A
		BANZ	crc_l, *AR4-
		STL		A, *SP(0)
		MVDK	*SP(0), AR4
		MODEBACK *SP(0), *SP(1)
		LDM		AR4, A
		FRAME	#2
		NOP
		FRET

; void fe_shift(fe_u16 *p, fe_u16 n, fe_u16 carry): n words, one byte later;
; carry: the byte before, in the high half
_fe_shift:
		ENTER	1
		LD		*SP(4), A
		SUB		#1, A
		STLM	A, AR4
		LDU		*SP(5), B
		SFTL	B, -8
		NOP
shift_l:
		SFTA	B, 15, A
		SFTA	A, 1
		LDU		*AR2, B
		OR		B, A
		SFTA	A, -8
		STL		A, *AR2+
		BANZ	shift_l, *AR4-
		LEAVE	1
