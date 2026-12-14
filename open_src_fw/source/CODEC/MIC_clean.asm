;******************************************************************************
;   MIC_clean.asm - bobris: mic recording clean-up (build with MIC=clean;
;   CODEC_recordHdl.c, coefficients from gen_miccoef.py).
;
;   Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
;
;   The player's own activity once per 64-sample audio block (44100/64 =
;   689 Hz) gets into the mic input as a whine: a comb of 689 Hz harmonics.
;   It repeats every 64 samples, so it is learnt and subtracted:
;
;   long MIC_cancel(int *buf, long *tpl, long gate);
;       buf: one block of 64 samples, in place. tpl: 64 longs, the learnt
;       block (samples << 16). Returns m = (sum of x*x over the block) >> 6,
;       the block's mean square before the subtraction. Per sample i, with
;       x = buf[i], t = tpl[i]:
;           y = sat16(((x << 16) - t + 8000h) >> 16)      (x - t, rounded)
;       and, only if m < gate (a quiet block: the caller sets gate from the
;       noise floor, so that speech does not leak into tpl):
;           tpl[i] = t + (((x << 16) - t) >> 6)           (40-bit, arithmetic)
;
;   void MIC_hum(int *buf, long *st, const int *tab, int learn);
;       A hum of the mic circuit near 120 Hz (120.302 on the test player,
;       odd harmonics; not locked to the audio blocks) is learnt and
;       subtracted with a sine and cosine weight for harmonics 1, 3 and 5.
;       buf: 64 samples, in place. tab: 320 words, round(32767 sin(2 pi k
;       / 256)). st (even address), in words: 0-1 phase, 2-3 phase step
;       (2^32 f / 44100), 4-15 the weights as longs, LSB << 16, in the order
;       c1 s1 c3 s3 c5 s5; 16-21 the same as words w = sat16(weight >> 10)
;       (LSB << 6), made at the end of each call for the next one. Per
;       sample, phase += step, p = phase >> 16, for h = 1, 3, 5:
;           k = ((p * h) mod 10000h) >> 8,  s = tab[k],  c = tab[k + 64]
;           est = sum (wc * c + ws * s)                   (LSB << 21)
;           y = sat16(((x << 21) - est + 2^20) >> 21)
;       and if learn: wc += (y * c + 400h) >> 11, ws += (y * s + 400h) >> 11
;       (a step of 1/4096; CODEC/MIC_ctl.c follows the frequency).
;
;   void MIC_fir(int *buf, int *hist, const int *co);
;       The 22-tap low-pass of CODEC_miclpf.asm on 64 samples, in place:
;           y[n] = sat16((sum co[k] * x[n-k] + 4000h) >> 15)
;       hist: 85 words, the last 21 samples before the block (hist[0..20],
;       oldest first), then room for the block.
;
;   Far mode: FCALL/FRET, the first argument in A, the others on the stack.
;   Use AR0, AR2-AR5, A, B, T, BRC/RSA/REA. Set OVM = 0, FRCT = 0, C16 = 0, SXM = 1
;   and give the caller its own four bits back, as AUDIO_eqband.asm.
;******************************************************************************
	.mmregs
	.c_mode
	.def	_MIC_cancel
	.def	_MIC_fir
	.def	_MIC_hum
	.sect	".encoder_code"

_MIC_cancel:
		PSHM	ST1					; caller's ST1, SP(3) below
		FRAME	#-3					; SP even: m at SP(0..1), tpl SP(6), gate SP(8..9)
		STLM	A, AR2				; buf
		RSBX	OVM
		RSBX	FRCT
		RSBX	C16
		SSBX	SXM
		MVDK	*SP(6), AR3			; tpl
		NOP
		NOP
		RPTZ	A, #63				; energy of the block
		SQURA	*AR2+, A
		MAR		*+AR2(-64)
		SFTA	A, -6				; m
		DST		A, *SP(0)
		DLD		*SP(8), B
		SUB		B, A				; m - gate < 0: quiet
		STM		#63, BRC
		BC		MC_learn, ALT
		; loud block: subtract only
		RPTB	MC_sub_end - 1
		DLD		*AR3+, B			; t
		LD		*AR2, 16, A
		SUB		B, A				; (x << 16) - t
		ADD		#1, 15, A			; rounded
		SAT		A
		STH		A, *AR2+
MC_sub_end:
		B		MC_done
MC_learn:
		RPTB	MC_learn_end - 1
		DLD		*AR3, B				; t
		LD		*AR2, 16, A
		SUB		B, A				; d = (x << 16) - t
		ADD		A, -6, B			; t + d / 64
		DST		B, *AR3+
		ADD		#1, 15, A			; rounded
		SAT		A
		STH		A, *AR2+
MC_learn_end:
MC_done:
		; give back the caller's OVM, SXM, C16, FRCT (ST1 bits 9..6); m in A
		LD		*SP(3), B
		AND		#03C0h, B
		STL		B, *SP(2)
		LDM		ST1, B
		AND		#0FC3Fh, B
		OR		*SP(2), B
		DLD		*SP(0), A			; (C16 is still 0)
		STLM	B, ST1
		FRAME	#4					; the frame and the pushed ST1
		NOP
		FRET

_MIC_hum:
		PSHM	ST1					; caller's ST1, SP(2) below
		FRAME	#-2					; SP(0) p; st SP(5), tab SP(6), learn SP(7)
		STLM	A, AR2				; buf
		RSBX	OVM
		RSBX	FRCT
		RSBX	C16
		SSBX	SXM
		MVDK	*SP(5), AR3			; st
		STM		#63, BRC
		NOP
		NOP
		RPTB	MH_end - 1
		DLD		*AR3, A				; phase += step
		DADD	*AR3(2), A
		DST		A, *AR3
		STH		A, *SP(0)			; p
		LD		*SP(0), -8, A		; h = 1: k = p >> 8
		AND		#0FFh, A
		ADD		*SP(6), A
		STLM	A, AR4				; &sin1, cos1 at +64
		LD		*SP(0), T
		MPY		#3, A				; h = 3
		AND		#0FF00h, A
		SFTL	A, -8
		ADD		*SP(6), A
		STLM	A, AR5				; &sin3
		MPY		#5, A				; h = 5
		AND		#0FF00h, A
		SFTL	A, -8
		ADD		*SP(6), A
		STLM	A, AR0				; &sin5
		LD		*AR3(16), T			; est = sum w * (c, s), LSB << 21
		MPY		*AR4(64), B
		LD		*AR3(17), T
		MAC		*AR4, B
		LD		*AR3(18), T
		MAC		*AR5(64), B
		LD		*AR3(19), T
		MAC		*AR5, B
		LD		*AR3(20), T
		MAC		*AR0(64), B
		LD		*AR3(21), T
		MAC		*AR0, B
		LD		*AR2, 16, A			; y = x - est, rounded
		SFTA	A, 5
		SUB		B, A
		ADD		#10h, 16, A
		SFTA	A, -5
		SAT		A
		STH		A, *AR2
		LD		*SP(7), B			; learn?
		NOP
		BC		MH_next, BEQ
		LD		*AR2, T				; y, the error
		MPY		*AR4(64), A			; c1
		ADD		#1, 10, A
		SFTA	A, -11
		DADD	*AR3(4), A
		DST		A, *AR3(4)
		MPY		*AR4, A				; s1
		ADD		#1, 10, A
		SFTA	A, -11
		DADD	*AR3(6), A
		DST		A, *AR3(6)
		MPY		*AR5(64), A			; c3
		ADD		#1, 10, A
		SFTA	A, -11
		DADD	*AR3(8), A
		DST		A, *AR3(8)
		MPY		*AR5, A				; s3
		ADD		#1, 10, A
		SFTA	A, -11
		DADD	*AR3(10), A
		DST		A, *AR3(10)
		MPY		*AR0(64), A			; c5
		ADD		#1, 10, A
		SFTA	A, -11
		DADD	*AR3(12), A
		DST		A, *AR3(12)
		MPY		*AR0, A				; s5
		ADD		#1, 10, A
		SFTA	A, -11
		DADD	*AR3(14), A
		DST		A, *AR3(14)
MH_next:
		MAR		*AR2+
MH_end:
		DLD		*AR3(4), A			; weight words for the next call
		SFTA	A, 6
		SAT		A
		STH		A, *AR3(16)
		DLD		*AR3(6), A
		SFTA	A, 6
		SAT		A
		STH		A, *AR3(17)
		DLD		*AR3(8), A
		SFTA	A, 6
		SAT		A
		STH		A, *AR3(18)
		DLD		*AR3(10), A
		SFTA	A, 6
		SAT		A
		STH		A, *AR3(19)
		DLD		*AR3(12), A
		SFTA	A, 6
		SAT		A
		STH		A, *AR3(20)
		DLD		*AR3(14), A
		SFTA	A, 6
		SAT		A
		STH		A, *AR3(21)
		; give back the caller's OVM, SXM, C16, FRCT (ST1 bits 9..6)
		LDM		ST1, A
		AND		#0FC3Fh, A
		LD		*SP(2), B
		AND		#03C0h, B
		OR		B, A
		STLM	A, ST1
		FRAME	#3					; the frame and the pushed ST1
		NOP
		FRET

_MIC_fir:
		PSHM	ST1					; SP(0) caller's ST1
		FRAME	#-1					; hist at SP(4), co at SP(5)
		STLM	A, AR2				; buf
		RSBX	OVM
		RSBX	FRCT
		RSBX	C16
		SSBX	SXM
		LD		*SP(4), A
		ADD		#21, A
		STLM	A, AR3				; hist + 21
		MVDK	*SP(5), AR4			; co
		NOP
		NOP
		RPT		#63					; hist[21..84] = the block
		MVDD	*AR2+, *AR3+
		MAR		*+AR2(-64)
		LD		*SP(4), A
		ADD		#21, A
		STLM	A, AR5				; newest sample of the first output
		STM		#63, BRC
		NOP
		NOP
		RPTB	MF_end - 1
		RPTZ	A, #21
		MAC		*AR5-, *AR4+, A		; 22 taps, newest sample first
		MAR		*+AR5(23)			; newest sample of the next output
		MAR		*+AR4(-22)
		ADD		#1, 14, A			; rounded
		SFTA	A, 1				; AH = the output
		SAT		A
		STH		A, *AR2+
MF_end:
		LD		*SP(4), A
		STLM	A, AR3
		ADD		#64, A
		STLM	A, AR5
		NOP
		NOP
		RPT		#20					; keep the last 21 samples
		MVDD	*AR5+, *AR3+

MIC_back:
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
