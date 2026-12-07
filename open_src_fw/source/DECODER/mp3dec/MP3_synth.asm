;******************************************************************************
;   MP3_synth.asm - bobris: the windowed sums of our MP3 decoder's polyphase
;   synthesis (m3_synth_loop in MP3_dec.c; the C there is the model and is
;   what the PC tests run).
;
;   Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
;
;   void m3_synth_loop(const m3_s32 *zlin, const m3_s16 *coef, m3_s16 *dstl)
;   for i = 14..0, lane j = 0..3, output a and b:
;     sum = exact sum over k = 0..7 of zlin[4i - 64k + j] * c(z, k)
;                                    + zlin[4i - 64(15 - k) + j] * c(y, k)
;     (c from the row 14 - i of coef: 16 for a, then 16 for b, (z, y) pairs)
;     a: dstl[dofs(j) + 15 - i], b: dstl[dofs(j) + 17 + i],
;        dofs = 0, 576, 32, 608; value = sat16((sum + 2^23) >> 24)
;   The data are longs (high word first). Each product is taken as
;   hi * c (MAC, into A) and lo * c (MACSU, lo unsigned, into B), so
;   sum = A * 2^16 + B exactly (A < 2^35, B < 2^36 in 40 bits).
;
;   void m3_synth_pair(const m3_s32 *z, m3_s16 *pcm)
;     pcm[0]  = from z[64k],      k = 0..14, coef m3_pairwin[0..14]
;     pcm[16] = from z[2 + 128k], k = 0..7,  coef m3_pairwin[15..22]
;     (the same exact sums and rounding)
;
;   m3_synth_loop: far mode. Stack after 4 pushes and FRAME -8:
;     SP(0) scratch, SP(1) -, SP(2) base = zlin + 8i (words),
;     SP(3) row of coef, SP(8) caller's ST1, SP(14) coef, SP(15) dstl.
;   AR0 = 128 (one 64-long step), AR1 count of i, AR2 vz, AR3 vy, AR4 c,
;   AR5 = dstl + 15 - i, AR6 = dstl + 17 + i.
;******************************************************************************
	.mmregs
	.c_mode
	.def	_m3_synth_loop, _m3_synth_pair
	.sect	".mp3_code"

MODEBACK	.macro	scratch, saved
		LDM		ST1, B
		AND		#0FC3Fh, B
		STL		B, :scratch:
		LD		:saved:, B
		AND		#03C0h, B
		OR		:scratch:, B
		STLM	B, ST1
	.endm

; one k: z then y (AR2 at vz's high word, AR3 at vy's, AR4 at c(z, k))
KSTEP	.macro
		MAC		*AR2+, *AR4, A
		MACSU	*AR2-, *AR4+, B
		MAR		*AR2-0
		MAC		*AR3+, *AR4, A
		MACSU	*AR3-, *AR4+, B
		MAR		*AR3+0
	.endm

; one output: lane offset lofs (words), coef offset cofs (0 = a, 16 = b),
; stored to *dst(dofs)
ONEOUT	.macro	lofs, cofs, dst, dofs
		LD		*SP(2), A
		ADD		#:lofs:, A
		STLM	A, AR2
		SUB		#1920, A			; 15 * 64 longs back
		STLM	A, AR3
		LD		*SP(3), A
		ADD		#:cofs:, A
		STLM	A, AR4
		LD		#0, A
		LD		#0, B
		KSTEP
		KSTEP
		KSTEP
		KSTEP
		KSTEP
		KSTEP
		KSTEP
		KSTEP
		ADD		#0080h, 16, B		; + 2^23
		SFTA	B, -16
		ADD		B, A				; the sum >> 16, rounded at 2^23
		SFTA	A, 8
		SAT		A
		STH		A, :dst:(:dofs:)
	.endm

_m3_synth_loop:
		PSHM	AR1
		PSHM	AR6
		PSHM	AR7
		PSHM	ST1
		FRAME	#-8
		NOP
		ADD		#112, A				; base for i = 14
		STL		A, *SP(2)
		LD		*SP(14), A
		STL		A, *SP(3)
		LD		*SP(15), A
		ADD		#1, A				; dstl + 15 - 14
		STLM	A, AR5
		ADD		#30, A				; dstl + 17 + 14
		STLM	A, AR6
		STM		#128, AR0
		STM		#14, AR1
		RSBX	OVM
		RSBX	FRCT
		RSBX	C16
		SSBX	SXM
sy_i:
		ONEOUT	0, 0, *AR5, 0
		ONEOUT	0, 16, *AR6, 0
		ONEOUT	2, 0, *AR5, 576
		ONEOUT	2, 16, *AR6, 576
		ONEOUT	4, 0, *AR5, 32
		ONEOUT	4, 16, *AR6, 32
		ONEOUT	6, 0, *AR5, 608
		ONEOUT	6, 16, *AR6, 608
		LD		*SP(2), A
		SUB		#8, A
		STL		A, *SP(2)
		LD		*SP(3), A
		ADD		#32, A
		STL		A, *SP(3)
		MAR		*AR5+
		MAR		*AR6-
		BANZ	sy_i, *AR1-

		MODEBACK *SP(0), *SP(8)
		FRAME	#9					; the locals and the saved ST1 (only
		NOP							; its mode bits go back, above)
		POPM	AR7
		POPM	AR6
		POPM	AR1
		FRET

;------------------------------------------------------------------------------
; m3_synth_pair. Stack after 1 push and FRAME -1: SP(0) scratch, SP(1)
; caller's ST1, SP(4) pcm. AR2 z, AR4 coef, AR5 pcm, AR0 the step.
;------------------------------------------------------------------------------
	.ref	_m3_pairwin
_m3_synth_pair:
		PSHM	ST1
		FRAME	#-1
		NOP
		STLM	A, AR2
		ADD		#4, A				; z + 2 (longs), for the second
		STL		A, *SP(0)
		MVDK	*SP(4), AR5
		STM		#_m3_pairwin, AR4
		STM		#128, AR0			; 64 longs
		RSBX	OVM
		RSBX	FRCT
		RSBX	C16
		SSBX	SXM
		LD		#0, A
		LD		#0, B
		.loop	15
		MAC		*AR2+, *AR4, A
		MACSU	*AR2-, *AR4+, B
		MAR		*AR2+0
		.endloop
		ADD		#0080h, 16, B		; + 2^23
		SFTA	B, -16
		ADD		B, A
		SFTA	A, 8
		SAT		A
		STH		A, *AR5

		MVDK	*SP(0), AR2
		STM		#256, AR0			; 128 longs
		LD		#0, A
		LD		#0, B
		.loop	8
		MAC		*AR2+, *AR4, A
		MACSU	*AR2-, *AR4+, B
		MAR		*AR2+0
		.endloop
		ADD		#0080h, 16, B
		SFTA	B, -16
		ADD		B, A
		SFTA	A, 8
		SAT		A
		STH		A, *AR5(16)

		MODEBACK *SP(0), *SP(1)
		FRAME	#2
		NOP
		FRET
