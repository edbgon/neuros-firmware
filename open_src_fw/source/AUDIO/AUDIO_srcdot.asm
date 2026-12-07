;******************************************************************************
;   AUDIO_srcdot.asm - bobris: inner loop of the sample-rate converter
;   (AUDIO_src.c, tables from gen_srccoef.py).
;
;   Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
;
;   int ASRC_run(ASRC *s);
;       Makes output samples into s->out from s->outPos until the buffer is
;       full (returns 0) or the next output would need the next input block
;       (returns 1). Updates s->outPos and s->t. For each output at
;       position t (16.16, in inputs of the current block), with i = t >> 16:
;         window x = the 24 inputs i-23 .. i (from s->edge while i < 23)
;         S0, S1 = x . kernel[ph], x . kernel[ph + 1], ph = frac >> 11
;         y = (S0 + ((S1 - S0) >> 15) * f15 + 2^14) >> 15, saturated,
;         f15 = (frac & 0x7FF) << 4.
;       Exactly the integer model in gen_srccoef.py.
;
;   Sets OVM = 0, FRCT = 0, C16 = 0, SXM = 1 for the loop and gives the
;   caller its own four bits back (Neuros's audio assembly may leave OVM
;   and FRCT set; ST1 also holds INTM and XF, the EEPROM enable).
;   The ASRC field offsets below must match audio_src.h (checked once by
;   ASRC_init). Far mode; uses AR0, AR2-AR5, T, B, AR6/AR7 saved.
;******************************************************************************
	.mmregs
	.c_mode
	.def	_ASRC_run
	.ref	_ASRC_kernel
	.sect	".saram0_3_resident"

TAPS		.set	24
S_IN		.set	0
S_OUT		.set	1
S_INSIZE	.set	2
S_OUTSIZE	.set	3
S_OUTPOS	.set	5
S_STEP		.set	10			; long
S_T			.set	12			; long: high word = input index, low = fraction
S_EDGE		.set	39

_ASRC_run:
		PSHM	AR6
		PSHM	AR7
		PSHM	ST1
		FRAME	#-1					; SP(0) f15, SP(1) caller's ST1
		STLM	A, AR6				; s
		RSBX	OVM
		RSBX	FRCT
		RSBX	C16
		SSBX	SXM
		LD		*AR6(S_OUT), B
		ADD		*AR6(S_OUTPOS), B
		STLM	B, AR7				; output pointer
		NOP

src_loop:
		; window: in + i - 23, or edge + i near the start of the block
		LD		*AR6(S_T), B		; i
		SUB		*AR6(S_INSIZE), B
		BC		src_usedup, BGEQ
		ADD		*AR6(S_INSIZE), B
		SUB		#TAPS - 1, B
		BC		src_inblock, BGEQ
		ADD		#S_EDGE + TAPS - 1, B	; edge + i, as an offset from s
		LDM		AR6, A
		ADD		A, B
		B		src_window
src_inblock:
		ADD		*AR6(S_IN), B
src_window:
		STLM	B, AR2
		STLM	B, AR4
		; kernel row: ph * 24 = ph * 16 + ph * 8
		LDU		*AR6(S_T + 1), B
		SFTL	B, -11
		LD		B, 4, A
		ADD		B, 3, A
		ADD		#_ASRC_kernel, A
		STLM	A, AR3
		LDU		*AR6(S_T + 1), B
		AND		#7FFh, B
		SFTL	B, 4
		STL		B, *SP(0)			; f15
		; two dot products
		RPTZ	A, #TAPS - 1
		MAC		*AR2+, *AR3+, A		; S0 (AR3 ends at the next row)
		RPTZ	B, #TAPS - 1
		MAC		*AR4+, *AR3+, B		; S1
		SUB		A, B				; S1 - S0
		SFTA	B, 1
		SAT		B
		SFTA	B, -16				; d = (S1 - S0) >> 15, saturated
		STLM	B, T
		NOP
		NOP
		MPY		*SP(0), B			; d * f15
		ADD		B, A
		ADD		#1, 14, A			; round
		SFTA	A, 1
		SAT		A
		STH		A, *AR7+			; y = A >> 15, saturated
		; next position
		DLD		*AR6(S_T), A
		DADD	*AR6(S_STEP), A
		DST		A, *AR6(S_T)
		ADDM	#1, *AR6(S_OUTPOS)
		LD		*AR6(S_OUTPOS), B
		SUB		*AR6(S_OUTSIZE), B
		BC		src_loop, BLT
		LD		#0, A				; output buffer full
		B		src_done
src_usedup:
		LD		#1, A				; the input block is used up
src_done:
		; give back the caller's OVM, SXM, C16, FRCT (ST1 bits 9..6)
		LDM		ST1, B
		AND		#0FC3Fh, B
		STL		B, *SP(0)
		LD		*SP(1), B
		AND		#03C0h, B
		OR		*SP(0), B
		STLM	B, ST1
		FRAME	#2					; the frame word and the pushed ST1
		NOP
		POPM	AR7
		POPM	AR6
		FRET
