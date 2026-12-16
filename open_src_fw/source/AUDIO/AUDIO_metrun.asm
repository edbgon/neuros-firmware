;******************************************************************************
;   AUDIO_metrun.asm - bobris: the metronome's sample loop (see AUDIO_metro.c;
;   gen_metro.py has the same in Python, bit for bit).
;
;   Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
;
;   void MET_tone(int *left, int n, MET_OSC *osc);
;       n >= 1 samples of the resonator, each to left[i] and left[i + 64]
;       (the right channel):
;           y  = (2 a1 y1 - a2 y2 + 4000h) >> 15
;           y2 = y1, y1 = y
;       osc: y1, y2, a1 (Q14), a2 (Q15). |y| stays below 2^15 for the
;       clicks of gen_metro.py (it checks).
;
;   Far mode: FCALL/FRET, the first argument in A, the others from SP(2).
;   Uses AR2-AR4, T, A and block repeat (save-on-call in C). The
;   compiler's OVM = 0, FRCT = 0 are what this needs; SXM is set.
;******************************************************************************
	.mmregs
	.c_mode
	.def	_MET_tone
	.sect	".menu_code"

O_Y1	.set	0
O_Y2	.set	1
O_A1	.set	2
O_A2	.set	3

_MET_tone:
		SSBX	SXM
		STLM	A, AR2				; left
		ADD		#64, A
		STLM	A, AR3				; right
		MVDK	*SP(3), AR4			; osc
		LD		*SP(2), A
		SUB		#1, A
		STLM	A, BRC				; n - 1 repeats
		NOP
		NOP
		RPTB	MTN_end - 1
		LD		*AR4(O_Y1), T
		MPY		*AR4(O_A1), A		; a1 y1
		SFTA	A, 1
		LD		*AR4(O_Y2), T
		MAS		*AR4(O_A2), A		; - a2 y2
		ADD		#1, 14, A			; + 4000h
		SFTA	A, -15				; y
		DELAY	*AR4				; y2 = y1
		STL		A, *AR4				; y1 = y
		STL		A, *AR2+
		STL		A, *AR3+
MTN_end:
		FRET
