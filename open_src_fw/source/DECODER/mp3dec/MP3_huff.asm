;******************************************************************************
;   MP3_huff.asm - bobris: the bit reading of our MP3 decoder in assembly
;   (huffman in MP3_dec.c is the model; checked against it on the PC by
;   running these instructions, tools/mp3test/asm2c.py).
;
;   Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
;
;   void m3_huff_pairs(void)   m3_h.pairs pairs of one band (big values)
;   void m3_huff_count1(void)  the ones after them, to the limit
;   void m3_valtab(m3_s32 *vt, const m3_u32 *pow, m3_u16 mu, m3_s16 rs, m3_s16 n)
;       vt[i] = ((pow[i] * mu) >> 16) >> rs, i < n (0 <= rs <= 16, n > 0)
;   void m3_midside(m3_s32 *left, m3_s32 *right, m3_s16 n)   n > 0
;
;   m3_h (MP3_dec.h): 0 bit pointer, 1 bit offset (0..15), 2 dst, 3 codebook,
;   4 linbits, 5 pairs, 6 value table, 7 count1 table, 8 limit pointer,
;   9 limit offset, 10/11 one (long), 12 np.
;   The data are packed words, first bit on top. AR6 = word pointer,
;   SP(R) = bit offset, AR7 = dst, AR1 = counter.
;******************************************************************************
	.mmregs
	.c_mode
	.def	_m3_huff_pairs, _m3_huff_count1, _m3_valtab, _m3_midside
	.ref	_m3_h, _m3_deq_q, _m3_c1_reload
	.sect	".mp3_code"

R		.set	0
CB		.set	1
VT		.set	2
LEAF	.set	3
WID		.set	4
W		.set	5
LBM		.set	6
LB		.set	7
VAL		.set	8				; long
TMP		.set	10
FR		.set	12				; frame; the caller's ST1 at SP(FR)

MODEBACK	.macro	scratch, saved
		LDM		ST1, B
		AND		#0FC3Fh, B
		STL		B, :scratch:
		LD		:saved:, B
		AND		#03C0h, B
		OR		:scratch:, B
		STLM	B, ST1
	.endm

; the next bits into B, the first at bit 31 (17 or more valid; the bits above
; 31 are not)
PEEK	.macro
		LD		*SP(R), T
		LD		*AR6+, 16, B
		ADDS	*AR6-, B
		NORM	B
	.endm

; A bits are used (A <= 16)
USED	.macro
		ADD		*SP(R), A
		SUB		#16, A, B
		STL		A, *SP(R)
		NOP
		XC		2, BGEQ
		MAR		*AR6+
		STL		B, *SP(R)
	.endm

ENTER	.macro
		PSHM	AR1
		PSHM	AR6
		PSHM	AR7
		PSHM	ST1
		FRAME	#-12
		NOP
		RSBX	OVM
		RSBX	FRCT
		RSBX	C16
		SSBX	SXM
		MVDK	*(_m3_h), AR6
		LD		*(_m3_h + 1), A
		STL		A, *SP(R)
		MVDK	*(_m3_h + 2), AR7
	.endm

LEAVE	.macro
		LDM		AR6, A
		STL		A, *(_m3_h)
		LD		*SP(R), A
		STL		A, *(_m3_h + 1)
		LDM		AR7, A
		STL		A, *(_m3_h + 2)
		MODEBACK *SP(TMP), *SP(FR)
		FRAME	#13
		NOP
		POPM	AR7
		POPM	AR6
		POPM	AR1
		FRET
	.endm

; the codeword: A = leaf (also SP(LEAF)), its bits used
CODE	.macro
		PEEK
		SFTL	B, -11, A
		SFTL	A, -16
		ADD		*SP(CB), A
		STLM	A, AR3
		NOP
		NOP
		LD		*AR3, A
		BC		leaf?, AGEQ
		STL		A, *SP(LEAF)
		LD		#5, A
lvl?:
		USED
		LD		*SP(LEAF), A
		AND		#7, A
		STL		A, *SP(WID)
		PEEK
		STH		B, *SP(W)
		LD		*SP(WID), T
		LDU		*SP(W), B
		NORM	B
		SFTA	B, -16
		LD		*SP(LEAF), A
		SFTA	A, -3
		SUB		A, B
		ADD		*SP(CB), B
		STLM	B, AR3
		NOP
		NOP
		LD		*AR3, A
		BC		leaf?, AGEQ
		STL		A, *SP(LEAF)
		LD		*SP(WID), A
		B		lvl?
leaf?:
		STL		A, *SP(LEAF)
		SFTA	A, -8
		USED
	.endm

; a value 1..15 (A) with its sign bit (mask in SP(W)) to dst
VALUE	.macro	mask
		SFTL	A, 1
		ADD		*SP(VT), A
		BITF	*SP(W), :mask:
		STLM	A, AR4
		NOP
		NOP
		DLD		*AR4, A
		XC		1, TC
		NEG		A
		DST		A, *AR7+
	.endm

_m3_huff_pairs:
		ENTER
		LD		*(_m3_h + 3), A
		STL		A, *SP(CB)
		LD		*(_m3_h + 6), A
		STL		A, *SP(VT)
		LD		*(_m3_h + 5), A
		SUB		#1, A
		STLM	A, AR1
		LD		*(_m3_h + 4), A
		STL		A, *SP(LB)
		SUB		#16, A, B
		STL		B, *SP(LBM)
		BC		hp_esc, ANEQ

; tables without escapes
hp_pair:
		CODE
		LD		*SP(LEAF), A
		AND		#0FFh, A
		BC		hp_zero, AEQ
		PEEK
		STH		B, *SP(W)
		LD		*SP(LEAF), A
		AND		#15, A
		BC		hp_x0, AEQ
		VALUE	#8000h
		LD		*SP(LEAF), A
		SFTA	A, -4
		AND		#15, A
		BC		hp_x1y0, AEQ
		VALUE	#4000h
		LD		#2, A
		USED
		BANZ	hp_pair, *AR1-
		B		hp_out
hp_x1y0:
		MAR		*+AR7(2)
		B		hp_one
hp_x0:
		MAR		*+AR7(2)
		LD		*SP(LEAF), A
		SFTA	A, -4
		AND		#15, A
		VALUE	#8000h
hp_one:
		LD		#1, A
		USED
		BANZ	hp_pair, *AR1-
		B		hp_out
hp_zero:
		MAR		*+AR7(4)
		BANZ	hp_pair, *AR1-
hp_out:
		LEAVE

; one value of a table with escapes: A = 0..15
EVALUE	.macro
		BC		ev0?, AEQ
		SUB		#15, A, B
		BC		evesc?, BEQ
		SFTL	A, 1
		ADD		*SP(VT), A
		STLM	A, AR4
		NOP
		NOP
		DLD		*AR4, A
		DST		A, *SP(VAL)
		B		evsign?
evesc?:
		PEEK
		STH		B, *SP(W)
		LD		*SP(LBM), T
		LDU		*SP(W), A
		NOP
		NORM	A
		ADD		#15, A
		STL		A, *SP(TMP)
		LD		*SP(LB), A
		USED
		LD		*SP(TMP), A
		FCALL	_m3_deq_q
		SSBX	SXM
		DST		A, *SP(VAL)
evsign?:
		PEEK
		STH		B, *SP(W)
		BITF	*SP(W), #8000h
		DLD		*SP(VAL), A
		NOP
		XC		1, TC
		NEG		A
		DST		A, *AR7+
		LD		#1, A
		USED
		B		evend?
ev0?:
		MAR		*+AR7(2)
evend?:
	.endm

hp_esc:
hp_epair:
		CODE
		LD		*SP(LEAF), A
		AND		#15, A
		EVALUE
		LD		*SP(LEAF), A
		SFTA	A, -4
		AND		#15, A
		EVALUE
		BANZ	hp_epair, *AR1-
		LEAVE

;------------------------------------------------------------------------------
; the bands' count: at 0 pairs left the next band's value (np in AR1, less 1)
RELOAD	.macro
		BANZ	rl?, *AR1-
		FCALL	_m3_c1_reload
		SSBX	SXM
		BC		h1_out, AEQ
		SUB		#1, A
		STLM	A, AR1
		NOP
		NOP
rl?:
	.endm

; +-one at dst[k] if the leaf says so
ONE		.macro	mask, ofs
		BITF	*SP(LEAF), :mask:
		BC		on?, NTC
		BITF	*SP(W), #8000h
		DLD		*(_m3_h + 10), A
		NOP
		XC		1, TC
		NEG		A
		DST		A, *AR7(:ofs:)
		LD		*SP(W), 1, A
		STL		A, *SP(W)
		ADDM	#1, *SP(VAL)
on?:
	.endm

_m3_huff_count1:
		ENTER
		LD		*(_m3_h + 7), A
		STL		A, *SP(CB)
		LD		*(_m3_h + 8), A
		STL		A, *SP(LB)
		LD		*(_m3_h + 9), A
		STL		A, *SP(LBM)
		LD		*(_m3_h + 12), A
		SUB		#1, A
		STLM	A, AR1
h1_loop:
		PEEK
		SFTL	B, -12, A
		SFTL	A, -16
		ADD		*SP(CB), A
		STLM	A, AR3
		NOP
		NOP
		LD		*AR3, A
		STL		A, *SP(LEAF)
		BITF	*SP(LEAF), #8
		BC		h1_leaf, TC
		AND		#3, A
		STL		A, *SP(WID)
		LD		*SP(WID), T
		SFTL	B, 4
		NORM	B
		SFTA	B, -16
		SFTA	B, -16
		LDU		*SP(LEAF), A
		SFTA	A, -3
		ADD		A, B
		ADD		*SP(CB), B
		STLM	B, AR3
		NOP
		NOP
		LD		*AR3, A
		STL		A, *SP(LEAF)
h1_leaf:
		AND		#7, A
		USED
		LDM		AR6, A				; past the limit?
		SUBS	*SP(LB), A
		SFTA	A, 4
		ADD		*SP(R), A
		SUB		*SP(LBM), A
		BC		h1_out, AGT
		LD		*SP(LEAF), A
		AND		#0F0h, A
		BC		h1_some, ANEQ
		RELOAD
		RELOAD
		MAR		*+AR7(8)
		B		h1_loop
h1_some:
		ST		#0, *SP(VAL)
		PEEK
		STH		B, *SP(W)
		RELOAD
		ONE		#80h, 0
		ONE		#40h, 2
		RELOAD
		ONE		#20h, 4
		ONE		#10h, 6
		MAR		*+AR7(8)
		LD		*SP(VAL), A
		USED
		B		h1_loop
h1_out:
		LEAVE

;------------------------------------------------------------------------------
; m3_valtab: A vt; after 1 push and FRAME -1: SP(0) scratch, SP(1) ST1,
; SP(4) pow, SP(5) mu, SP(6) rs, SP(7) n
;------------------------------------------------------------------------------
_m3_valtab:
		PSHM	ST1
		FRAME	#-1
		NOP
		RSBX	OVM
		RSBX	FRCT
		RSBX	C16
		SSBX	SXM
		STLM	A, AR2
		MVDK	*SP(4), AR3
		LD		*SP(6), A
		NEG		A
		STL		A, *SP(0)
		LD		*SP(0), ASM
		LD		*SP(5), T
		LD		*SP(7), A
		SUB		#1, A
		STLM	A, AR4
		NOP
		NOP
vt_loop:
		MPYU	*AR3+, B
		MPYU	*AR3+, A
		SFTL	A, -16
		ADD		B, A
		LD		A, ASM, A
		DST		A, *AR2+
		BANZ	vt_loop, *AR4-
		MODEBACK *SP(0), *SP(1)
		FRAME	#2
		NOP
		FRET

;------------------------------------------------------------------------------
; m3_midside: A left; after 1 push and FRAME -1: SP(4) right, SP(5) n
;------------------------------------------------------------------------------
_m3_midside:
		PSHM	ST1
		FRAME	#-1
		NOP
		RSBX	OVM
		RSBX	FRCT
		RSBX	C16
		SSBX	SXM
		STLM	A, AR2
		MVDK	*SP(4), AR3
		LD		*SP(5), A
		SUB		#1, A
		STLM	A, AR4
		NOP
		NOP
ms_loop:
		DLD		*AR2, A
		DLD		*AR3, B
		ADD		A, B
		DSUB	*AR3, A
		DST		B, *AR2+
		DST		A, *AR3+
		BANZ	ms_loop, *AR4-
		MODEBACK *SP(0), *SP(1)
		FRAME	#2
		NOP
		FRET
