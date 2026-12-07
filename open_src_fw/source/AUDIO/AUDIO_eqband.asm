;******************************************************************************
;   AUDIO_eqband.asm - bobris: one equaliser band over a block of samples
;   (see AUDIO_eq.c and gen_eqcoef.py).
;
;   Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
;
;   void AEQ_band(int *buf, int n, AEQ_STATE *st, const int *co);
;
;   In place, n >= 1 samples. A biquad in direct form I:
;       y = b0 x0 + b1 x1 + b2 x2 - a1 y1 - a2 y2
;   with Q29 coefficients split into a signed high and an unsigned low word
;   (16x32-bit products: high words with MPY/MAC into A, low words with
;   MACSU into B, then A += B >> 16, rounded).
;   Headroom: the b coefficients are divided by 8 in the table, so A is
;   y/8 in Q13 and the feedback state y1, y2 holds y/8: it can never clip.
;   (Clipping the state made the low bands, whose poles sit next to z = 1,
;   swing from one rail to the other on loud music.) The output is A >> 10,
;   saturated to 16 bits only where it is written out.
;   Exact error feedback: the 13 bits dropped from the state (e) come back
;   through -a1 and -a2 (high words), A += (h3 e1 + h4 e2 + 4096) >> 13,
;   as if the state kept them.
;
;   st: x1, x2, y1, y2, e1, e2.   co: 10 words, order in gen_eqcoef.py.
;   Far mode: FCALL/FRET, buf in A, n, st, co on the stack.
;   Uses AR0, AR2-AR4, T, B and block repeat (save-on-call in C).
;   Sets OVM = 0, FRCT = 0, C16 = 0 and SXM = 1 for the loop and gives the
;   caller its own values of those four bits back: Neuros's audio assembly
;   (AUDIO_energy, CODEC_miclpf, TUNER_deemphasisFIR) leaves OVM and FRCT
;   set in the PCM path. With OVM set, the partial sums of the low bands
;   (coefficients near 2) clipped at 32 bits on loud music: scratching.
;   The rest of ST1 is not touched (XF drives the EEPROM enable).
;******************************************************************************
	.mmregs
	.c_mode
	.def	_AEQ_band
	.sect	".saram0_3_resident"

_AEQ_band:
		PSHM	ST1					; SP(0) caller's ST1
		FRAME	#-1					; keep SP even: n at SP(4), st SP(5), co SP(6)
		STLM	A, AR2				; buf
		RSBX	OVM
		RSBX	FRCT
		RSBX	C16
		SSBX	SXM
		LD		*SP(4), A
		SUB		#1, A
		STLM	A, BRC				; n - 1 repeats
		MVDK	*SP(5), AR3			; st
		MVDK	*SP(6), AR4			; co
		STM		#10, AR0
		NOP
		NOP
		RPTB	AEQ_end - 1
		; high words: A = x0 h0 + x1 h1 + x2 h2 + y1 h3 + y2 h4
		MPY		*AR2, *AR4+, A
		MAC		*AR3+, *AR4+, A		; x1
		MAC		*AR3+, *AR4+, A		; x2
		MAC		*AR3+, *AR4+, A		; y1
		MAC		*AR3, *AR4+, A		; y2 (AR3 stays at y2)
		; low words (unsigned): B = x0 l0 + y2 l4 + y1 l3 + x2 l2 + x1 l1
		LD		#1, 15, B			; + half an LSB: rounded
		MACSU	*AR4+, *AR2, B		; x0
		MACSU	*AR4+, *AR3-, B		; y2
		MACSU	*AR4+, *AR3-, B		; y1
		MACSU	*AR4+, *AR3-, B		; x2
		MACSU	*AR4+, *AR3, B		; x1 (AR3 back at st)
		ADD		B, -16, A			; A = y/8 in Q13
		; error feedback through h3 = co[3], h4 = co[4] (AR4 is at co + 10)
		LD		#1000h, B			; + half an LSB: rounded
		LD		*AR3(4), T
		MAC		*AR4(-7), B			; h3 e1
		LD		*AR3(5), T
		MAC		*AR4(-6), B			; h4 e2
		ADD		B, -13, A
		; shift the state (x0 is read before the output overwrites it)
		LD		*AR3, T
		ST		T, *AR3(1)			; x2 = x1
		MVDD	*AR2, *AR3			; x1 = x0
		LD		*AR3(2), T
		ST		T, *AR3(3)			; y2 = y1
		LD		*AR3(4), T
		ST		T, *AR3(5)			; e2 = e1
		LD		A, B
		AND		#1FFFh, B
		STL		B, *AR3(4)			; e1 = the 13 bits dropped
		SFTA	A, 3
		STH		A, *AR3(2)			; y1 = A >> 13 (y/8)
		SFTA	A, 3
		SAT		A					; AH = A >> 10 = y, clamped
		STH		A, *AR2+			; output
		MAR		*AR4-0				; back to the first coefficient
AEQ_end:
		; give back the caller's OVM, SXM, C16, FRCT (ST1 bits 9..6)
		LDM		ST1, A
		AND		#0FC3Fh, A
		LD		*SP(1), B
		AND		#03C0h, B
		OR		B, A
		STLM	A, ST1
		FRAME	#2					; the frame word and the pushed ST1
		NOP
		FRET
