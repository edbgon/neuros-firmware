;******************************************************************************
;   FLAC_lpc.asm - bobris: exact LPC prediction for FLAC_dec.c.
;
;   Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
;
;   fl_s32 FLAC_lpc40(const fl_s16 *c, const fl_s16 *lo, const fl_s16 *hi,
;                     fl_u16 order, fl_u16 shift);
;
;   The history samples are kept as two halves, x = hi * 32768 + lo
;   (0 <= lo < 32768); lo and hi point at the newest sample and are read
;   backwards, c[0] going with the newest. Returns
;       (sum c[i] * x[-i]) >> shift          (arithmetic, exact)
;   The sum is taken in a 40-bit accumulator: (sum c * hi) << 15, then
;   + sum c * lo. For audio of up to 17 bits (16-bit stereo side channel)
;   and FLAC's coefficients (at most 15 bits, 32 of them) it stays below
;   2^36, so no case overflows. One single-cycle MAC per tap and half.
;   (It replaces a 32-bit fast path, which had to give up on files with
;   15-bit coefficients, and a slow wide path built on 32x32 multiplies
;   that could not keep up: ffmpeg's FLAC files clicked.)
;
;   Sets OVM = 0, FRCT = 0, C16 = 0, SXM = 1 and gives the caller its own
;   four bits back. Far mode; uses AR2-AR5, B (save-on-call in C).
;******************************************************************************
	.mmregs
	.c_mode
	.def	_FLAC_lpc40
	.sect	".saram0_3_resident"

_FLAC_lpc40:
		PSHM	ST1
		FRAME	#-1					; SP(0) scratch, SP(1) caller's ST1;
									; lo SP(4), hi SP(5), order SP(6), shift SP(7)
		STLM	A, AR2				; c for the high halves
		STLM	A, AR4				; c for the low halves
		MVDK	*SP(5), AR3			; hi
		MVDK	*SP(4), AR5			; lo
		RSBX	OVM
		RSBX	FRCT
		RSBX	C16
		SSBX	SXM
		LD		*SP(6), B
		SUB		#1, B
		STL		B, *SP(0)			; order - 1 repeats
		NOP
		LD		#0, A
		RPT		*SP(0)
		MAC		*AR2+, *AR3-, A		; sum c * hi
		SFTA	A, 15
		RPT		*SP(0)
		MAC		*AR4+, *AR5-, A		; + sum c * lo
		LD		*SP(7), B			; shift
		BC		lpc_noshift, BEQ
		SUB		#1, B
		STL		B, *SP(0)
		NOP
		RPT		*SP(0)
		SFTA	A, -1
lpc_noshift:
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
		FRET
