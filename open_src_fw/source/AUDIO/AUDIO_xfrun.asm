;******************************************************************************
;   AUDIO_xfrun.asm - bobris: headphone crossfeed over a block of samples
;   (see AUDIO_xfeed.c and gen_xfcoef.py, which has the same in Python).
;
;   Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
;
;   void AXF_run(int *L, int *R, int n, AXF_STATE *st, const int *co);
;
;   In place, n >= 1 samples per channel. Per channel a one-pole low-pass
;   (lo, the part fed to the other ear) and a high boost (hi, the direct
;   part); out L = gain (hi L + lo R), out R = gain (hi R + lo L):
;       lo = a0_lo x + b1_lo lo'
;       hi = a0_hi x + a1_hi x' + b1_hi hi'
;   lo and hi are 32-bit states, Q15 of a sample (x * 32768 at gain 1).
;   b1 times a state is 16x32 bits: 2 b1 stH + (b1 stL) >> 15 (stL
;   unsigned; b1 > 0). The output: gain (Q15) times hi + lo, high words
;   signed and low words unsigned, (A + B >> 16 + 2000h) >> 14, clamped.
;
;   st: lo L, hi L, lo R, hi R (longs, high word first, even address),
;       x' L, x' R.     co: a0_lo b1_lo a0_hi a1_hi b1_hi gain (Q15).
;   Far mode: FCALL/FRET, L in A, R, n, st, co on the stack.
;   Uses AR2-AR5, T, B and block repeat (save-on-call in C).
;   Runs with OVM = 0, FRCT = 0, C16 = 0, SXM = 1 and gives the caller its
;   own values of those four bits back, one bit at a time (BITF/XC: no
;   read-modify-write of ST1, which holds INTM).
;******************************************************************************
	.mmregs
	.c_mode
	.def	_AXF_run
	.sect	".saram0_3_resident"

LO_L	.set	0
HI_L	.set	2
LO_R	.set	4
HI_R	.set	6
XP_L	.set	8
XP_R	.set	9

A0_LO	.set	0
B1_LO	.set	1
A0_HI	.set	2
A1_HI	.set	3
B1_HI	.set	4
GAIN	.set	5

; one channel's two filters: x at *xr, state offsets lo, hi, xp
CHAN	.macro	xr, lo, hi, xp
		; lo = a0_lo x + 2 b1 loH + (b1 loL) >> 15
		LD		*AR5(B1_LO), T
		MPYU	*AR4(:lo: + 1), B
		MPY		*AR4(:lo:), A
		SFTA	A, 1
		ADD		B, -15, A
		LD		*AR5(A0_LO), T
		MAC		*:xr:, A
		DST		A, *AR4(:lo:)
		; hi = a0_hi x + a1_hi x' + 2 b1 hiH + (b1 hiL) >> 15
		LD		*AR5(B1_HI), T
		MPYU	*AR4(:hi: + 1), B
		MPY		*AR4(:hi:), A
		SFTA	A, 1
		ADD		B, -15, A
		LD		*AR5(A0_HI), T
		MAC		*:xr:, A
		LD		*AR5(A1_HI), T
		MAC		*AR4(:xp:), A
		DST		A, *AR4(:hi:)
		LD		*:xr:, B
		STL		B, *AR4(:xp:)			; x' = x
		.endm

; one output: gain (hi + lo of the other channel), to *out+
OUT		.macro	hi, lo, out
		MPYU	*AR4(:hi: + 1), A		; T = gain (> 0): low words unsigned
		MPYU	*AR4(:lo: + 1), B
		ADD		A, B
		MPY		*AR4(:hi:), A
		MAC		*AR4(:lo:), A
		ADD		B, -16, A
		ADD		#2000h, A			; + half an LSB: rounded
		SFTA	A, 2
		SAT		A					; AH = A >> 14, clamped
		STH		A, *:out:+
		.endm

_AXF_run:
		PSHM	ST1					; SP(1) below: the caller's ST1
		FRAME	#-1					; SP even: R at SP(4), n SP(5), st SP(6), co SP(7)
		STLM	A, AR2				; L
		RSBX	OVM
		RSBX	FRCT
		RSBX	C16
		SSBX	SXM
		MVDK	*SP(4), AR3			; R
		LD		*SP(5), A
		SUB		#1, A
		STLM	A, BRC				; n - 1 repeats
		MVDK	*SP(6), AR4			; st
		MVDK	*SP(7), AR5			; co
		NOP
		NOP
		RPTB	AXF_end - 1
		CHAN	AR2, LO_L, HI_L, XP_L
		CHAN	AR3, LO_R, HI_R, XP_R
		LD		*AR5(GAIN), T
		OUT		HI_L, LO_R, AR2
		OUT		HI_R, LO_L, AR3
AXF_end:
		; the caller's OVM, FRCT, C16 back if set, SXM back if clear
		BITF	*SP(1), #0200h
		NOP
		NOP
		XC		1, TC
		SSBX	OVM
		BITF	*SP(1), #0040h
		NOP
		NOP
		XC		1, TC
		SSBX	FRCT
		BITF	*SP(1), #0080h
		NOP
		NOP
		XC		1, TC
		SSBX	C16
		BITF	*SP(1), #0100h
		NOP
		NOP
		XC		1, NTC
		RSBX	SXM
		FRAME	#2					; the frame word and the pushed ST1
		NOP
		FRET
