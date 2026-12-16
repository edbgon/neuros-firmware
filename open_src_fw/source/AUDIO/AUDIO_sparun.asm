;******************************************************************************
;   AUDIO_sparun.asm - bobris: the spectrum analyzer's loops (see AUDIO_spa.c;
;   gen_spa.py has the same in Python, bit for bit).
;
;   Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
;
;   void SPA_take(const int *src, int *dst, int n);      n >= 1 words
;   unsigned SPA_peak(const int *x, int n);              max |x[i]|, n >= 1
;   void SPA_bitrev(int *x, int sh);
;       x[0..1023] <<= sh (sh = -1: >> 1), then the 512 complex values
;       (re, im) in bit-reversed order.
;   void SPA_fft(int *x, const int *tw);
;       512-point complex FFT in place (after SPA_bitrev), 9 radix-2
;       stages, each halved: t = W b, a' = (a << 15 + t + 8000h) >> 16,
;       b' = (a << 15 - t + 8000h) >> 16, W = c - js from tw (cos, sin of
;       2 pi k / 1024, k = 0..511; stage with half-span L uses k = j 512/L).
;   void SPA_split(int *x, const int *tw);
;       the real 1024-point spectrum from it, k = 1..256 and 512 - k, in
;       place (see gen_spa.py split()); x[0], x[1] are left to the C.
;   void SPA_bands(const int *x, const int *edges, long *p, int nb);
;       p[b] = sum over k = edges[b] .. edges[b+1]-1 of Yr^2 + Yi^2,
;       Y = (2 X[k] - X[k-1] - X[k+1] + 2) >> 2, saturated to 32 bits.
;
;   Far mode: FCALL/FRET, the first argument in A, the others from SP(2).
;   AR0, AR2-AR5, T, A, B and block repeat are save-on-call in C; AR1,
;   AR6 and AR7 are pushed where used. The compiler's OVM = 0, FRCT = 0, C16 = 0
;   are what these need; SXM is set. Writes to ARx or BRC by STLM/MVDK
;   are followed by two other instructions before that register is used,
;   and no word is read back right after it is stored.
;******************************************************************************
	.mmregs
	.c_mode
	.def	_SPA_take, _SPA_peak, _SPA_bitrev, _SPA_fft, _SPA_split, _SPA_bands
	.sect	".sram3_resident"

;------------------------------------------------------------------------------
_SPA_take:
		STLM	A, AR2				; src
		MVDK	*SP(2), AR3			; dst
		LD		*SP(3), A
		SUB		#1, A
		STLM	A, BRC
		NOP
		NOP
		RPTB	STK_end - 1
		MVDD	*AR2+, *AR3+
STK_end:
		FRET

;------------------------------------------------------------------------------
_SPA_peak:
		SSBX	SXM
		STLM	A, AR2				; x
		LD		*SP(2), A
		SUB		#1, A
		STLM	A, BRC
		LD		#0, B				; max so far
		NOP
		RPTB	SPK_end - 1
		LD		*AR2+, A
		ABS		A
		MAX		B					; B = max(A, B)
SPK_end:
		LD		B, A
		FRET

;------------------------------------------------------------------------------
_SPA_bitrev:
		FRAME	#-2					; SP(0) x; sh now at SP(4)
		SSBX	SXM
		STLM	A, AR2				; x
		STLM	A, AR4
		STL		A, *SP(0)
		LD		*SP(4), T			; sh
		STM		#1023, BRC
		NOP
		NOP
		RPTB	SBS_end - 1
		LD		*AR2, TS, B
		STL		B, *AR2+
SBS_end:
		STM		#512, AR0			; bit-reversed steps over 512 (re, im) pairs
		STM		#0, AR3				; 2 rev(i)
		STM		#511, BRC			; AR4 -> x[2i]
		NOP
		NOP
		RPTB	SBR_end - 1
		LDM		AR3, A
		ADD		*SP(0), A			; x + 2 rev(i)
		STLM	A, AR5
		LDM		AR4, B
		SUB		B, A				; > 0: not swapped yet
		BC		SBR_next, ALEQ
		LD		*AR4, A
		MVDD	*AR5, *AR4+
		STL		A, *AR5+
		LD		*AR4, A
		MVDD	*AR5, *AR4-
		STL		A, *AR5
SBR_next:
		MAR		*AR4+
		MAR		*AR3+0B
		MAR		*AR4+
SBR_end:
		FRAME	#2
		FRET

;------------------------------------------------------------------------------
; locals after FRAME: SP(0) x, SP(1) tw, SP(2) L, SP(3) groups, SP(4) tstep
; (words), SP(5) first a of this j; the second argument at SP(10)
_SPA_fft:
		PSHM	AR6
		PSHM	AR7
		FRAME	#-6
		SSBX	SXM
		STL		A, *SP(0)
		LD		*SP(10), A
		STL		A, *SP(1)
		ST		#1, *SP(2)
		ST		#256, *SP(3)
		ST		#1024, *SP(4)
		STM		#8, AR7				; 9 stages
SFT_stage:
		LD		*SP(2), 2, A		; 4L - 2: from a + 2 to the next group's a
		SUB		#2, A
		STLM	A, AR0
		LD		*SP(2), A
		SUB		#1, A
		STLM	A, AR6				; L twiddles
		LD		*SP(1), A
		STLM	A, AR4				; -> c
		ADD		#1, A
		STLM	A, AR5				; -> s
		LD		*SP(0), A
		STL		A, *SP(5)
SFT_j:
		LD		*SP(5), A
		STLM	A, AR2				; a
		ADD		*SP(2), 1, A
		STLM	A, AR3				; b = a + 2L words
		LD		*SP(3), A
		SUB		#1, A
		STLM	A, BRC
		NOP
		NOP
		RPTB	SFT_bend - 1
		LD		*AR4, T				; c
		MPY		*AR3+, A			; c br
		MPY		*AR3-, B			; c bi
		LD		*AR5, T				; s
		MAS		*AR3+, B			; ti = c bi - s br
		MAC		*AR3-, A			; tr = c br + s bi
		ADD		*AR2, 15, A
		ADD		#1, 15, A			; a' (re) << 16
		STH		A, *AR3				; br free now: keep a' there
		SUB		*AR2, 16, A
		NEG		A
		ADD		#1, 16, A			; b' (re) << 16 = ar << 16 + 10000h - a'
		MVDD	*AR3, *AR2+
		STH		A, *AR3+
		ADD		*AR2, 15, B
		ADD		#1, 15, B			; a' (im)
		STH		B, *AR3
		SUB		*AR2, 16, B
		NEG		B
		ADD		#1, 16, B			; b' (im)
		MVDD	*AR3, *AR2+
		STH		B, *AR3+
		MAR		*AR2+0
		MAR		*AR3+0
SFT_bend:
		ADDM	#2, *SP(5)			; next j
		LD		*SP(4), A			; tstep
		LDM		AR4, B
		ADD		A, B
		STLM	B, AR4
		LDM		AR5, B
		ADD		A, B
		STLM	B, AR5
		BANZ	SFT_j, *AR6-
		LD		*SP(2), 1, A		; L *= 2
		STL		A, *SP(2)
		LD		*SP(3), -1, A		; groups /= 2
		STL		A, *SP(3)
		LD		*SP(4), -1, A		; tstep /= 2
		STL		A, *SP(4)
		BANZ	SFT_stage, *AR7-
		FRAME	#6
		POPM	AR7
		POPM	AR6
		FRET

;------------------------------------------------------------------------------
; locals: SP(0) Xr[k], SP(1) Xr[m]; the second argument at SP(4)
_SPA_split:
		FRAME	#-2
		SSBX	SXM
		STLM	A, AR2				; -> Z[k], k = 1
		ADD		#1022, A
		STLM	A, AR3				; -> Z[m], m = 511
		LD		*SP(4), A
		ADD		#2, A
		STLM	A, AR4				; -> c (k = 1)
		ADD		#1, A
		STLM	A, AR5				; -> s
		MAR		*AR2+
		MAR		*AR2+
		STM		#2, AR0
		STM		#255, BRC			; k = 1..256
		NOP
		NOP
		RPTB	SSP_end - 1
		LD		*AR2+, 15, A		; zrk << 15
		ADD		*AR3+, 15, A		; + zrm << 15
		ADD		#1, 16, A			; + 10000h
		LD		*AR4, T				; c
		MPY		*AR2-, B			; c zik
		MAC		*AR3-, B			; + c zim
		LD		*AR5, T				; s
		MAS		*AR2+, B			; - s zrk
		MAC		*AR3+, B			; + s zrm
		ADD		B, A
		STH		A, -1, *SP(0)		; Xr[k]
		SUB		B, 1, A
		STH		A, -1, *SP(1)		; Xr[m]
		MPY		*AR2-, B			; S = s zik
		MAC		*AR3-, B			;   + s zim
		LD		*AR4, T				; c
		MPY		*AR2+, A			; c zrk
		MAS		*AR3+, A			; - c zrm
		NEG		A
		ADD		*AR2, 15, A			; + zik << 15
		SUB		*AR3, 15, A			; - zim << 15: D
		SUB		B, A				; D - S
		ADD		#1, 16, A			; A1 = D - S + 10000h
		LD		A, B
		SUB		*AR2, 16, B
		ADD		*AR3, 16, B			; A1 - (zik - zim) << 16
		STH		A, -1, *AR2-		; Xi[k]
		STH		B, -1, *AR3-		; Xi[m]
		LD		*SP(0), A
		STL		A, *AR2+0			; Xr[k], on to k + 1
		LD		*SP(1), A
		STL		A, *AR3-0			; Xr[m], on to m - 1
		MAR		*AR4+0
		MAR		*AR5+0
SSP_end:
		FRAME	#2
		FRET

;------------------------------------------------------------------------------
; after 3 pushes + FRAME: edges SP(6), p SP(7), nb SP(8)
_SPA_bands:
		PSHM	AR1
		PSHM	AR6
		PSHM	AR7
		FRAME	#-1
		SSBX	SXM
		STLM	A, AR6				; x
		MVDK	*SP(6), AR5			; edges
		MVDK	*SP(7), AR1			; p
		LD		*SP(8), A
		SUB		#1, A
		STLM	A, AR7				; nb bands
		NOP
		NOP
SBD_band:
		LD		*AR5+, 1, A			; 2 e[b]
		LDM		AR6, B
		ADD		B, A				; -> X[e]
		STLM	A, AR2
		SUB		#2, A
		STLM	A, AR3				; X[k - 1]
		ADD		#4, A
		STLM	A, AR4				; X[k + 1]
		LD		*AR5, A				; e[b+1] - e[b] - 1
		SUB		*AR5(-1), A
		SUB		#1, A
		STLM	A, BRC
		LD		#0, B
		NOP
		RPTB	SBD_bend - 1
		LD		*AR2+, 1, A			; 2 Xr[k]
		SUB		*AR3+, A
		SUB		*AR4+, A
		ADD		#2, A
		SFTA	A, 14				; AH = (v + 2) >> 2 = Yr
		SQUR	A, A				; Yr^2
		ADD		A, B
		LD		*AR2+, 1, A			; 2 Xi[k]
		SUB		*AR3+, A
		SUB		*AR4+, A
		ADD		#2, A
		SFTA	A, 14
		SQUR	A, A
		ADD		A, B
SBD_bend:
		SAT		B
		DST		B, *AR1+
		BANZ	SBD_band, *AR7-
		FRAME	#1
		POPM	AR7
		POPM	AR6
		POPM	AR1
		FRET
