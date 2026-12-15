;******************************************************************************
;   AUDIO_gtrun.asm - bobris: the guitar tuner's sample loops (see
;   AUDIO_gtuner.c; gen_gtnotes.py has the same in Python, bit for bit).
;
;   Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
;
;   void GTU_decim(const int *in, int *out, int n4, GTU_FILT *f);
;       n4 >= 1 outputs from 4 n4 mic samples:
;           s   = (x0 + x1 + x2 + x3) >> 2
;           hp  = s - (dc >> 16);  dc += hp << 8
;           v   = hp >> 2
;           l1 += (K (v - l1) + 4000h) >> 15
;           l2 += (K (l1 - l2) + 4000h) >> 15
;           out = l2 >> 1
;       f: dc (long, even address), l1, l2, K (Q15).
;
;   long GTU_copy(const int *src, int *dst, int n);
;       n >= 1 words from src to dst; returns (sum of src^2) >> 8.
;
;   void GTU_diff(const int *w, long *D, int negsh);
;       D[t-1] = (sum over j < GTU_W of (w[j] - w[j+t])^2) >> -negsh for
;       t = 1 .. GTU_TMAX; w holds GTU_W + GTU_TMAX + 1 samples (SQDST
;       reads one pair past the window; that difference is not added).
;       |w| <= 2^13, so the sum is below 2^38. 0 <= -negsh <= 16.
;
;   Far mode: FCALL/FRET, the first argument in A, the others from SP(2).
;   Use AR0, AR2-AR5, T, A, B, ASM and block repeat (save-on-call in C;
;   ASM is left at 0). The compiler's OVM = 0, FRCT = 0, C16 = 0 are what
;   these need; SXM is set (the compiler sets it itself before use).
;******************************************************************************
	.mmregs
	.c_mode
	.def	_GTU_decim
	.def	_GTU_copy
	.def	_GTU_diff
	.sect	".menu_code"

GTU_W		.set	1024		; = GTU_W in audio_gtnotes.h
GTU_TMAX	.set	200			; = GTU_TMAX

F_DC	.set	0
F_L1	.set	2
F_L2	.set	3
F_K		.set	4

_GTU_decim:
		SSBX	SXM
		STLM	A, AR2				; in
		MVDK	*SP(2), AR3			; out
		MVDK	*SP(4), AR4			; f
		LD		*SP(3), A
		SUB		#1, A
		STLM	A, BRC				; n4 - 1 repeats
		NOP
		NOP
		DLD		*AR4(F_DC), B
		LD		*AR4(F_K), T
		RPTB	GTD_end - 1
		LD		*AR2+, A
		ADD		*AR2+, A
		ADD		*AR2+, A
		ADD		*AR2+, A
		SFTA	A, -2				; s
		SUB		B, -16, A			; hp = s - (dc >> 16)
		ADD		A, 8, B				; dc += hp << 8
		SFTA	A, -2				; v
		SUB		*AR4(F_L1), A
		SFTA	A, 15
		SFTA	A, 1				; AH = v - l1
		MPYA	A					; K (v - l1)
		ADD		#4000h, A
		SFTA	A, -15
		ADD		*AR4(F_L1), A
		STL		A, *AR4(F_L1)		; l1
		SUB		*AR4(F_L2), A
		SFTA	A, 15
		SFTA	A, 1				; AH = l1 - l2
		MPYA	A
		ADD		#4000h, A
		SFTA	A, -15
		ADD		*AR4(F_L2), A
		STL		A, *AR4(F_L2)		; l2
		STL		A, -1, *AR3+		; out = l2 >> 1
GTD_end:
		DST		B, *AR4(F_DC)
		FRET

_GTU_copy:
		SSBX	SXM
		STLM	A, AR2				; src
		MVDK	*SP(2), AR3			; dst
		LD		*SP(3), A
		SUB		#1, A
		STLM	A, BRC				; n - 1 repeats
		LD		#0, B
		NOP
		RPTB	GTC_end - 1
		SQURA	*AR2, B
		MVDD	*AR2+, *AR3+
GTC_end:
		SFTA	B, -8, A
		FRET

_GTU_diff:
		SSBX	SXM
		STLM	A, AR0				; w
		MVDK	*SP(2), AR4			; D
		LD		*SP(3), ASM			; -sh
		STM		#GTU_TMAX - 1, BRC
		NOP
		NOP
		MVMM	AR0, AR5			; w + t - 1
		RPTB	GTF_end - 1
		MVMM	AR0, AR2			; w
		MAR		*AR5+				; w + t
		MVMM	AR5, AR3
		LD		#0, A
		NOP
		RPTZ	B, #GTU_W			; GTU_W + 1 times: the first adds A = 0,
		SQDST	*AR2+, *AR3+		; the last one's difference stays in A
		LD		B, ASM, B
		DST		B, *AR4+
GTF_end:
		LD		#0, ASM
		FRET
