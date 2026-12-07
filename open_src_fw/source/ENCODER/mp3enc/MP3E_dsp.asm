;*****************************************************************************
;   MP3E_dsp.asm - bobris: the loops of our MP3 encoder (MP3E_enc.c has the
;   C of each, which the PC test runs, or this through
;   tools/mp3test/asm2c.py; they must agree to the bit).
;
;   Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
;
;   Each routine: first argument in A, the others on the stack; AR1, AR6,
;   AR7 kept; the caller's OVM, SXM, C16, FRCT and ASM put back. Inside:
;   OVM, FRCT, C16 off, SXM on.
;*****************************************************************************
	.mmregs
	.c_mode
	.def	_me_window
	.def	_me_matrix
	.def	_me_mdct
	.def	_me_alias
	.def	_me_pow34
	.def	_me_quant
	.def	_me_pairbits
	.ref	_me_win, _me_cos, _me_mdctt, _me_aliast, _me_pow34t, _me_p34x

	.bss	_me_atmp, 2, 0, 1			; a long for me_alias

; k words of frame (SP(0) is one of them); the arguments start at SP(k + 3)
ENTER	.macro	k
		PSHM	ST1
		FRAME	#-k
		NOP
		RSBX	OVM
		RSBX	FRCT
		RSBX	C16
		SSBX	SXM
		.endm

; the caller's mode bits and ASM back (B is lost), return
LEAVE	.macro	k
		LDM		ST1, B
		AND		#0FC20h, B
		STL		B, *SP(0)
		LD		*SP(k), B
		AND		#03DFh, B
		OR		*SP(0), B
		STLM	B, ST1
		FRAME	#(k+1)
		NOP
		FRET
		.endm

	.sect	".mp3e_code"

;------------------------------------------------------------------------------
; void me_window(const me_s16 *x, me_s16 *y)
; y[i] = sat32(sum over j of win[8 i + j] * x[-i - 64 j] + 8000h) >> 16,
; i = 0..63. 22 cycles a value.
_me_window:
		ENTER	1
		STLM	A, AR2				; x: the newest sample
		MVDK	*SP(4), AR4			; y
		STM		#_me_win, AR3
		STM		#64, AR0
		STM		#63, BRC
		RPTB	wi_e-1
		MVMM	AR2, AR5			; x - i
		LD		*AR3+, T
		MPY		*AR5-0, A
		.loop	7
		LD		*AR3+, T
		MAC		*AR5-0, A
		.endloop
		ADD		#1, 15, A
		SAT		A
		STH		A, *AR4+
		MAR		*AR2-
wi_e:
		LEAVE	1

;------------------------------------------------------------------------------
; void me_matrix(const me_s16 *y, me_s16 *a, me_s16 *s)
; a[0] = y[16], a[m] = sat16(y[16+m] + y[16-m]) (m = 1..15),
; a[16] = sat16(y[32] + y[0]), a[m] = sat16(y[16+m] - y[80-m]) (m = 17..31);
; s[k] = sat32((sum over m of a[m] cos[32 k + m]) >> 3 + 8000h) >> 16.
_me_matrix:
		ENTER	1
		STLM	A, AR3				; y
		MVDK	*SP(4), AR4			; a
		STLM	A, AR5
		NOP
		LD		*AR3(16), A
		STL		A, *AR4+			; a[0]
		MAR		*+AR3(17)			; y + 17
		MAR		*+AR5(15)			; y + 15
		STM		#14, BRC
		RPTB	mx1_e-1
		LD		*AR3+, 16, A
		ADD		*AR5-, 16, A
		SAT		A
		STH		A, *AR4+
mx1_e:
		LD		*AR3+, 16, A		; y[32] + y[0]
		ADD		*AR5, 16, A
		SAT		A
		STH		A, *AR4+
		MAR		*+AR5(63)			; y + 63
		STM		#14, BRC
		RPTB	mx2_e-1
		LD		*AR3+, 16, A
		SUB		*AR5-, 16, A
		SAT		A
		STH		A, *AR4+
mx2_e:
		STM		#_me_cos, AR3
		MVDK	*SP(5), AR4			; s
		MVDK	*SP(4), AR2			; a
		STM		#31, BRC
		RPTB	mx3_e-1
		RPTZ	A, #31
		MAC		*AR2+, *AR3+, A
		MVDK	*SP(4), AR2
		SFTA	A, -3
		ADD		#1, 15, A
		SAT		A
		STH		A, *AR4+
mx3_e:
		LEAVE	1

;------------------------------------------------------------------------------
; void me_mdct(const me_s16 *z, me_s32 *xr)
; xr[k] = sat32((sum over n of z[n] * mdct[36 k + n]) >> 4), k = 0..17.
_me_mdct:
		ENTER	1
		STLM	A, AR5				; z
		MVDK	*SP(4), AR4			; xr
		STM		#_me_mdctt, AR3
		MVMM	AR5, AR2
		STM		#17, BRC
		RPTB	md_e-1
		RPTZ	A, #35
		MAC		*AR2+, *AR3+, A
		MVMM	AR5, AR2
		SFTA	A, -4
		SAT		A
		DST		A, *AR4+
md_e:
		LEAVE	1

;------------------------------------------------------------------------------
; void me_alias(me_s32 *xr)
; for sb = 1..31, i = 0..7, a = xr[18 sb - 1 - i], b = xr[18 sb + i]:
;   a' = m15(a, cs[i]) - m15(b, ca[i]),  b' = m15(b, cs[i]) + m15(a, ca[i])
; m15(v, c) = (lo(v) * c >> 15) + 2 hi(v) c (c >= 0; lo unsigned, hi signed).
; AR2: a (its low word), AR3: b (its low word), AR4: cs, AR5: ca, AR0: bands.
_me_alias:
		ENTER	1
		STLM	A, AR2
		STLM	A, AR3
		STM		#30, AR0
		MAR		*+AR2(35)			; xr[17], low word
		MAR		*+AR3(37)			; xr[18], low word
al_sb:
		STM		#_me_aliast, AR4
		STM		#_me_aliast+8, AR5
		STM		#7, BRC
		RPTB	al_e-1
		LD		*AR4, T				; cs
		MPYU	*AR2-, A
		SFTL	A, -15
		MAC		*AR2, A
		MAC		*AR2+, A			; m15(a, cs)
		LD		*AR5, T				; ca
		MPYU	*AR3-, B
		SFTL	B, -15
		MAC		*AR3, B
		MAC		*AR3+, B			; m15(b, ca)
		SUB		B, A
		DST		A, *(_me_atmp)		; a'
		LD		*AR4+, T			; cs
		MPYU	*AR3-, A
		SFTL	A, -15
		MAC		*AR3, A
		MAC		*AR3, A				; m15(b, cs)
		LD		*AR5+, T			; ca
		MPYU	*AR2-, B
		SFTL	B, -15
		MAC		*AR2, B
		MAC		*AR2, B				; m15(a, ca)
		ADD		B, A
		DST		A, *AR3+			; b'
		MAR		*AR3+				; the next b, low word
		DLD		*(_me_atmp), A
		DST		A, *AR2-			; a'
		MAR		*AR2+				; the a before, low word
al_e:
		MAR		*+AR2(52)
		MAR		*+AR3(20)
		BANZ	al_sb, *AR0-
		LEAVE	1

;------------------------------------------------------------------------------
; void me_pow34(const me_s32 *xr, me_s32 *xr34, me_u16 n)
; v = min(|xr|, 7FFFFFFFh), normalized to bit 30 (e = its shift);
; k = v >> 22 & 255, f = v >> 6 & FFFFh,
; p = tab[k] + ((tab[k+1] - tab[k]) * f >> 16),
; xr34 = (p * p34x[2e] >> 6) shifted by p34x[2e+1]; 0 for 0.
; SP(1): f.
_me_pow34:
		ENTER	2
		STLM	A, AR2				; xr
		MVDK	*SP(5), AR4			; xr34
		LD		*SP(6), A
		SUB		#1, A
		BC		pw_out, ALT
		STLM	A, BRC
		NOP
		RPTB	pw_e-1
		DLD		*AR2+, A
		ABS		A
		SAT		A
		BC		pw_z, AEQ
		EXP		A					; T = e
		NOP
		NORM	A					; v
		LDM		T, B
		SFTL	B, 1
		ADD		#_me_p34x, B
		STLM	B, AR5				; p34x[2e]
		LD		A, -6, B
		STL		B, *SP(1)			; f
		SFTL	B, -16
		AND		#255, B				; k
		ADD		#_me_pow34t, B
		STLM	B, AR3
		NOP
		NOP
		LDU		*AR3+, A			; tab[k]
		LDU		*AR3, B
		SUB		A, B				; tab[k+1] - tab[k]
		STLM	B, T
		NOP
		MPYU	*SP(1), B
		SFTL	B, -16
		ADD		B, A				; p
		STLM	A, T
		NOP
		MPYU	*AR5+, A			; p * 2^(q/4)
		SFTL	A, -6
		LD		*AR5, T				; the shift
		NOP
		NORM	A
		DST		A, *AR4+
		B		pw_n
pw_z:	DST		A, *AR4+			; 0
pw_n:	NOP							; (the block's last instruction)
pw_e:
pw_out:
		LEAVE	2

;------------------------------------------------------------------------------
; void me_quant(const me_s32 *xr34, me_s16 *ix, me_u16 n, const me_q *q)
; ix = sat16((((hi * step) + (lo * step >> 16) + rc) >> sh), hi and lo the
; words of xr34 (unsigned). q: rc (long), step, sh (1..30). The caller makes
; sure no line goes far over 32767 (the shift would overflow). 8 cycles a line.
; SP(1): 16 - sh.
_me_quant:
		ENTER	2
		STLM	A, AR2				; xr34
		MVDK	*SP(5), AR4			; ix
		MVDK	*SP(7), AR5			; q
		LD		*SP(6), A
		SUB		#1, A
		BC		qu_out, ALT
		STLM	A, BRC
		LD		*AR5(2), T			; step
		LD		#16, A
		SUB		*AR5(3), A
		STL		A, *SP(1)
		LD		*SP(1), ASM			; 16 - sh
		NOP
		RPTB	qu_e-1
		MPYU	*AR2+, A			; hi * step
		MPYU	*AR2+, B			; lo * step
		SFTL	B, -16
		ADD		B, A
		DADD	*AR5, A				; + rc
		LD		A, ASM, A
		SAT		A
		STH		A, *AR4+
qu_e:
qu_out:
		LEAVE	2

;------------------------------------------------------------------------------
; me_u16 me_pairbits(const me_s16 *ix, me_u16 n, const me_u16 *len,
;                    me_u16 xlen, me_u16 lb)
; the bits of n pairs: sum of len[x * xlen + y] & 255; with linbits (lb not
; 0, xlen 16) x and y over 14 count as 15 and add lb each.
; SP(1): 16 x' (linbits).
_me_pairbits:
		ENTER	2
		STLM	A, AR2				; ix
		LD		#0, B
		LD		*SP(5), A			; n
		SUB		#1, A
		BC		pb_out, ALT
		STLM	A, BRC
		LD		*SP(8), A			; lb
		BC		pb_lin, ANEQ
		LD		*SP(7), T			; xlen
		RPTB	pb_e-1
		MPY		*AR2+, A			; x * xlen
		ADD		*AR2+, A			; + y
		ADD		*SP(6), A			; + len
		STLM	A, AR3
		NOP
		NOP
		LDU		*AR3, A
		AND		#255, A
		ADD		A, B
pb_e:
		B		pb_out

pb_lin:	RPTB	pl_e-1
		LD		*AR2+, A			; x
		SUB		#15, A
		NOP
		NOP
		XC		1, AGEQ
		ADD		*SP(8), B			; + lb
		XC		1, AGT
		LD		#0, A				; over 15: 15
		ADD		#15, A
		SFTL	A, 4
		STL		A, *SP(1)			; 16 x'
		LD		*AR2+, A			; y
		SUB		#15, A
		NOP
		NOP
		XC		1, AGEQ
		ADD		*SP(8), B
		XC		1, AGT
		LD		#0, A
		ADD		#15, A
		ADD		*SP(1), A
		ADD		*SP(6), A			; + len
		STLM	A, AR3
		NOP
		NOP
		LDU		*AR3, A
		AND		#255, A
		ADD		A, B
pl_e:
pb_out:	LD		B, A
		LEAVE	2
