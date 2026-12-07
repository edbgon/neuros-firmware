;******************************************************************************
;   MYFI_dsp.asm - bobris: the signal path of the MyFi FM transmitter, in
;   place of the closed myfi.lib (build with MYFI=own; OPEN_SOURCE_ROADMAP.md
;   step 5). Structures: xmit_inc.h, offsets xmit_modulator.inc.
;
;   Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
;
;   The player's two DAC channels at 110.25 kHz carry the FM stereo signal in
;   two parts that the hardware adds: left = pilot + (L - R) on 38 kHz,
;   right = L + R.
;
;   Far mode, first argument in A. Nothing is assumed about the caller's
;   modes; its OVM, SXM, C16, FRCT come back.
;******************************************************************************
	.mmregs
	.c_mode
	.def	_CarrierGen, _XMIT_Modulator_1, _XMIT_Modulator_2
	.def	_XMIT_preemphasisFIR, _XMIT_SRC, _XMIT_SRC_Init_Coeff
	.include "MYFI_coef.inc"

	.sect	".decoder_code"

MODEBACK	.macro	scratch, saved
		LDM		ST1, B
		AND		#0FC3Fh, B
		STL		B, :scratch:
		LD		:saved:, B
		AND		#03C0h, B
		OR		:scratch:, B
		STLM	B, ST1
	.endm

; after PSHM ST1 and FRAME -1 SP is even: SP(0) scratch, SP(1) ST1
ENTER	.macro
		STLM	A, AR0
		PSHM	ST1
		FRAME	#-1
		NOP
		RSBX	OVM
		RSBX	C16
		SSBX	SXM
	.endm

LEAVE	.macro
		MODEBACK *SP(0), *SP(1)
		FRAME	#2
		NOP
		FRET
	.endm

;------------------------------------------------------------------------------
; int CarrierGen(TWO_PHASE *): the pilot by a resonator (5 Tap1, 6 Tap2, 4 Coef)
; and from it the 38 kHz carrier (2 Sample): with s = Tap1, t = Tap2 (one
; sample ago) sin 2x and cos 2x are s (a s + b t) + g; 7 = a, 8 = b, 3 = g.
; So the two cannot drift apart.
;------------------------------------------------------------------------------
_CarrierGen:
		ENTER
		SSBX	FRCT
		NOP
		LD		*AR0(5), T
		MPY		*AR0(4), A			; 2 cos w * y[n-1], Q15
		SUB		*AR0(6), 16, A
		ADD		#1, 15, A
		LD		*AR0(5), B
		STL		B, *AR0(6)
		STH		A, *AR0(5)
		LD		*AR0(5), T
		MPY		*AR0(7), B
		LD		*AR0(6), T
		MAC		*AR0(8), B
		STH		B, *SP(0)
		LD		*AR0(5), T
		MPY		*SP(0), A
		SFTA	A, 3
		ADD		*AR0(3), 16, A
		SAT		A
		STH		A, *AR0(2)
		LEAVE

;------------------------------------------------------------------------------
; int XMIT_Modulator_x(MODULATOR *): one sample. hw 1 and 2 differ in levels.
;   pSum, pDiff hold left and right on entry (and L + R, L - R after).
;------------------------------------------------------------------------------
MODUL	.macro	gain, ksum, dcoef, dshift, pshift, oshift
		ENTER
		SSBX	FRCT
		MVDK	*AR0(6), AR3		; left
		MVDK	*AR0(7), AR2		; right
		LD		*AR0(69), T			; audio gain
		MPY		*AR3, A
		MPY		*AR2, B
		ADD		A, B				; L + R
		SFTA	A, 1
		SUB		B, A				; 2 L - (L + R)
		SFTA	A, :gain:
		SFTA	B, :gain:
		SAT		A
		SAT		B
		STH		B, *AR3
		STH		A, *AR2
		; L + R: scaled, 25 taps
		LD		*AR3+, T
		MPY		#:ksum:, B
		STH		B, *AR0(42)
		LDM		AR3, A
		STL		A, *AR0(6)
		LDM		AR0, A
		ADD		#66, A
		STLM	A, AR5
		ADD		#-26, A				; (40: the last tap of L - R)
		STLM	A, AR3
		RPTZ	B, #24
		MACD	*AR5-, SumCoef, B
		; L - R on the carrier, and the pilot, if stereo
		MVDK	*AR0(4), AR4
		LD		*AR0(10), A
		MVDK	*AR0(5), AR5
		BC		mono?, ALEQ
		LD		*AR4, T
		MPY		*AR2, A
		STH		A, *AR0(16)
		RPTZ	A, #24
		MACD	*AR3-, :dcoef:, A
		SFTA	A, :dshift:
		ADD		*AR5, :pshift:, A
		B		out?
mono?:
		LD		#0, A
out?:
		MAR		*AR2+
		MVKD	AR2, *AR0(7)
		CMPM	*AR0(15), #1		; mute
		MVDK	*AR0(13), AR2
		MVDK	*AR0(14), AR3
		XC		2, TC
		LD		#0, A
		LD		#0, B
		SFTA	A, :oshift:
		SFTA	B, :oshift:
		SAT		A
		SAT		B
		STH		A, *SP(0)
		LD		*AR0(12), T			; gain of the channel
		MPY		*SP(0), A
		STH		B, *SP(0)
		MPY		*SP(0), B
		SFTA	A, 1
		SFTA	B, 1
		SAT		A
		SAT		B
		STH		A, *AR2+
		STH		B, *AR3+
		MVKD	AR2, *AR0(13)
		MVKD	AR3, *AR0(14)
		LEAVE
	.endm

_XMIT_Modulator_1:
		MODUL	1, 10000, DifCoef1, 2, 8, 0
_XMIT_Modulator_2:
		MODUL	2, 4500, DifCoef2, 0, 10, 1

;------------------------------------------------------------------------------
; int XMIT_preemphasisFIR(FIR_FILTER *): *pOutput (3) through 61 taps in
; place; 4 = first tap, 1 = last.
;------------------------------------------------------------------------------
_XMIT_preemphasisFIR:
		ENTER
		RSBX	FRCT
		MVDK	*AR0(3), AR2
		MVDK	*AR0(4), AR4
		MVDK	*AR0(1), AR3
		LD		*AR2, A
		STL		A, *AR4
		RPTZ	A, #60
		MACD	*AR3-, PreCoef, A
		STH		A, *AR2+
		MVKD	AR2, *AR0(3)
		LEAVE

;------------------------------------------------------------------------------
; void XMIT_SRC(SRCDATA *): 14 input samples to 35 output samples. 0 Input,
; 1 Output, 2 coefficients (5 phases of 24). Output m is at input time
; 2m / 5: phases 0, 2, 4, 1, 3 and the next input after 4 and after 3.
;------------------------------------------------------------------------------
SRCOUT	.macro	phase
		LDM		AR2, A
		STLM	A, AR4
		LD		*AR0(2), A
		ADD		#24 * :phase:, A
		STLM	A, AR3
		NOP
		RPTZ	A, #23
		MAC		*AR4-, *AR3+, A
		STH		A, *AR5+
	.endm

_XMIT_SRC:
		PSHM	AR1
		PSHM	AR6
		ENTER
		RSBX	FRCT
		MVDK	*AR0(0), AR2
		MVDK	*AR0(1), AR5
		STM		#6, AR1
src_loop:
		SRCOUT	0
		SRCOUT	2
		SRCOUT	4
		MAR		*AR2+
		SRCOUT	1
		SRCOUT	3
		MAR		*AR2+
		BANZ	src_loop, *AR1-
		MVKD	AR2, *AR0(0)
		MVKD	AR5, *AR0(1)
		MODEBACK *SP(0), *SP(1)
		FRAME	#2
		NOP
		POPM	AR6
		POPM	AR1
		FRET

;------------------------------------------------------------------------------
; void XMIT_SRC_Init_Coeff(int *table, int hw2): the 120 coefficients to data
; memory; a quarter larger for hardware 2. SP(4) hw2.
;------------------------------------------------------------------------------
_XMIT_SRC_Init_Coeff:
		ENTER
		RSBX	FRCT
		LD		*SP(4), A
		MVMM	AR0, AR2
		STM		#119, AR3
		STL		A, *SP(0)
		LDX		#SrcCoef, 16, A
		OR		#SrcCoef, A, A
ini_loop:
		READA	*AR2
		ADD		#1, A
		CMPM	*SP(0), #0
		LD		*AR2, B
		BC		ini_one, TC
		ADD		*AR2, -2, B
ini_one:
		STL		B, *AR2+
		BANZ	ini_loop, *AR3-
		LEAVE
