;*****************************************************************************
;   WMA_dsp.asm - bobris: assembly part of our WMA decoder.
;
;   Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
;
;   wm_u16 WMA_far(wm_u16 i): word i of the far tables (WMA_far.asm, in
;   external program memory, FLASH32K_0), read with READA. i in A, the
;   word back in A.
;
;   void WMA_win(wm_s16 *o, const wm_s32 *y, wm_s16 ystep, wm_s16 n,
;                const wm_u16 *w, wm_s16 mode): the window and overlap
;   (WMA_dec.c has the C of it, which the PC test runs, or this through
;   tools/mp3test/asm2c.py).
;*****************************************************************************
	.mmregs
	.c_mode
	.def	_WMA_far
	.def	_WMA_win
	.ref	_WMA_farTab
	.sect	".wma_code"

; The flash is paged at 2000h words: a "32K" block is four 8K pages, 20000h
; apart in the program address space (as GEN_load reads overlays), so word i
; is at the table + ((i & 0E000h) << 4) + (i & 1FFFh). The table must start
; a 32K block (build.py checks this).
_WMA_far:
		FRAME	#-1
		NOP
		AND		#0FFFFh, A				; i, unsigned
		AND		#1FFFh, A, B			; within the 8K page
		AND		#0E000h, A				; the page
		SFTL	A, 4
		ADD		B, A
		LDX		#_WMA_farTab, 16, B		; the table's 23-bit address
		OR		#_WMA_farTab, B
		ADD		B, A
		READA	*SP(0)
		LDU		*SP(0), A
		FRAME	#1
		NOP
		FRET

;------------------------------------------------------------------------------
; WMA_win. n samples to o (every second one with W_STEREO) from the longs y,
; ystep words apart, negated (W_NEG = 1), times the window w (backwards with
; W_BACK = 2):
;   W_ADD  (0)   o = sat16(((o << 10) + MUL16(v, w) + 256) >> 9)
;   W_PEND (8)   o = sat16((MUL16(v, w) + 512) >> 10)
;   W_CPY  (16)  o = sat16((v + 256) >> 9)
; MUL16(v, w) = floor(v * w / 2^16) is hi * w + (lo * w >> 16); for -v it is
; -floor((v * w + 0FFFFh) / 2^16), the rounding word at SP(0) (AR5).
; Stack after PSHM ST1 and FRAME -1: SP(0) the rounding word, SP(1) the
; caller's ST1, SP(4) y, SP(5) ystep, SP(6) n, SP(7) w, SP(8) mode.
; AR2 y (the low word, or the high one for W_CPY), AR3 w, AR4 o, AR0 ystep,
; TC W_NEG, B W_STEREO. 16 cycles a sample (W_CPY 10).

_WMA_win:
		PSHM	ST1
		FRAME	#-1
		NOP
		STLM	A, AR4				; o
		MVDK	*SP(4), AR2			; y, its high word
		MVDK	*SP(5), AR0			; the step
		MVDK	*SP(7), AR3			; w
		RSBX	OVM
		RSBX	FRCT
		RSBX	C16
		SSBX	SXM
		LD		*SP(6), A
		SUB		#1, A
		BC		wn_out, ALT			; none
		STLM	A, BRC
		ST		#0, *SP(0)
		BITF	*SP(8), #1			; TC: negate
		MVMM	SP, AR5				; AR5: the rounding word
		LD		*SP(8), B
		AND		#4, B				; B: stereo
		XC		2, TC
		ST		#0FFFFh, *SP(0)
		LD		*SP(8), A
		AND		#16, A
		BC		wn_cpy, ANEQ
		MAR		*AR2+				; the low word
		LD		*SP(8), A
		AND		#10, A
		BC		wn_af, AEQ
		SUB		#2, A
		BC		wn_ab, AEQ
		SUB		#6, A
		BC		wn_pf, AEQ

; W_PEND, backwards
		RPTB	wn_pb_e-1
		LD		*AR3, T
		MPYU	*AR2-, A			; lo * w
		ADDS	*AR5, A
		SFTL	A, -16
		MACSU	*AR3-, *AR2+, A		; + hi * w
		MAR		*AR2+0
		XC		1, TC
		NEG		A
		ADD		#512, A
		SFTA	A, 6
		SAT		A
		STH		A, *AR4+
		XC		1, BNEQ
		MAR		*AR4+
wn_pb_e:
		B		wn_out

; W_PEND, forwards
wn_pf:	RPTB	wn_pf_e-1
		LD		*AR3, T
		MPYU	*AR2-, A
		ADDS	*AR5, A
		SFTL	A, -16
		MACSU	*AR3+, *AR2+, A
		MAR		*AR2+0
		XC		1, TC
		NEG		A
		ADD		#512, A
		SFTA	A, 6
		SAT		A
		STH		A, *AR4+
		XC		1, BNEQ
		MAR		*AR4+
wn_pf_e:
		B		wn_out

; W_ADD, backwards
wn_ab:	RPTB	wn_ab_e-1
		LD		*AR3, T
		MPYU	*AR2-, A
		ADDS	*AR5, A
		SFTL	A, -16
		MACSU	*AR3-, *AR2+, A
		MAR		*AR2+0
		XC		1, TC
		NEG		A
		ADD		*AR4, 10, A			; + o << 10
		ADD		#256, A
		SFTA	A, 7
		SAT		A
		STH		A, *AR4+
		XC		1, BNEQ
		MAR		*AR4+
wn_ab_e:
		B		wn_out

; W_ADD, forwards
wn_af:	RPTB	wn_af_e-1
		LD		*AR3, T
		MPYU	*AR2-, A
		ADDS	*AR5, A
		SFTL	A, -16
		MACSU	*AR3+, *AR2+, A
		MAR		*AR2+0
		XC		1, TC
		NEG		A
		ADD		*AR4, 10, A
		ADD		#256, A
		SFTA	A, 7
		SAT		A
		STH		A, *AR4+
		XC		1, BNEQ
		MAR		*AR4+
wn_af_e:
		B		wn_out

; W_CPY
wn_cpy:	RPTB	wn_c_e-1
		DLD		*AR2+0, A
		XC		1, TC
		NEG		A
		ADD		#256, A
		SFTA	A, 7
		SAT		A
		STH		A, *AR4+
		XC		1, BNEQ
		MAR		*AR4+
wn_c_e:

wn_out:	LDM		ST1, B				; the caller's mode bits back
		AND		#0FC3Fh, B
		STL		B, *SP(0)
		LD		*SP(1), B
		AND		#03C0h, B
		OR		*SP(0), B
		STLM	B, ST1
		FRAME	#2
		NOP
		FRET
