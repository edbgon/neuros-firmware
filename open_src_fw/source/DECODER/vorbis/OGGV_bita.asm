;******************************************************************************
;   OGGV_bita.asm - bobris: the Vorbis bit reader's look-ahead
;   (oggpack_look, OGGV_bitwise.c) for the usual case, in assembly; the
;   same result as the C.
;
;   Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
;
;   ogg_int32_t oggpack_look(oggpack_buffer *b, ogg_int16_t bits)
;   When all the bits lie in the current reference (bits + headbit <
;   headend * 8), the five bytes from headpos are gathered into the 40-bit
;   accumulator (LSb first: byte 0 lowest), shifted right by headbit and
;   masked to 'bits'. Otherwise (the end of a reference or of the packet)
;   it goes on to the C version, oggpack_look_slow.
;   Packet bytes are two to a word, the first in the high half.
;   oggpack_buffer offsets (checked in OGGV_bitwise.c): headend 0 (long),
;   headbit 2, headptr 3, headpos 4.
;   Mode: SXM = OVM = FRCT = C16 = 0 inside; the caller's bits come back.
;   Uses AR2, AR3, A, B.
;******************************************************************************
	.mmregs
	.c_mode
	.def	_oggpack_look
	.ref	_oggpack_look_slow

	.sect	".ogg_tables"
lk_mask:
	.long	000000000h, 000000001h, 000000003h, 000000007h, 00000000Fh
	.long	00000001Fh, 00000003Fh, 00000007Fh, 0000000FFh, 0000001FFh
	.long	0000003FFh, 0000007FFh, 000000FFFh, 000001FFFh, 000003FFFh
	.long	000007FFFh, 00000FFFFh, 00001FFFFh, 00003FFFFh, 00007FFFFh
	.long	0000FFFFFh, 0001FFFFFh, 0003FFFFFh, 0007FFFFFh, 000FFFFFFh
	.long	001FFFFFFh, 003FFFFFFh, 007FFFFFFh, 00FFFFFFFh, 01FFFFFFFh
	.long	03FFFFFFFh, 07FFFFFFFh, 0FFFFFFFFh

	.sect	".ogg_code"

; give back the caller's OVM, SXM, C16, FRCT (ST1 bits 9..6)
MODEBACK	.macro	scratch, saved
		LDM		ST1, B
		AND		#0FC3Fh, B
		STL		B, :scratch:
		LD		:saved:, B
		AND		#03C0h, B
		OR		:scratch:, B
		STLM	B, ST1
	.endm

; Stack after the pushed ST1 and FRAME -1: SP(0) scratch, SP(1) caller's
; ST1, SP(4) bits.
_oggpack_look:
		PSHM	ST1
		FRAME	#-1
		RSBX	SXM
		STLM	A, AR2				; b
		RSBX	OVM
		RSBX	FRCT
		RSBX	C16
		BITF	*AR2, #8000h		; headend < 0: past the end (C answers)
		BC		lk_slow, TC
		DLD		*AR2, B
		SFTA	B, 3				; headend * 8
		LD		*SP(4), A
		ADD		*AR2(2), A			; bits + headbit
		SUB		A, B
		BC		lk_slow, BLEQ		; not all in this reference
		LD		*AR2(4), B			; the word holding byte headpos
		SFTL	B, -1
		ADD		*AR2(3), B
		STLM	B, AR3
		LD		*AR2(2), B			; ASM = -headbit
		NEG		B
		STL		B, *SP(0)
		BITF	*AR2(4), #1
		BC		lk_odd, TC
		; even: bytes hi w0, lo w0, hi w1, lo w1, hi w2
		LD		*AR3(2), -8, A		; byte 4
		SFTA	A, 8
		LD		*AR3(1), B
		AND		#0FFh, B
		OR		B, A				; byte 3
		SFTA	A, 8
		LD		*AR3(1), -8, B
		OR		B, A				; byte 2
		SFTA	A, 8
		LD		*AR3, B
		AND		#0FFh, B
		OR		B, A				; byte 1
		SFTA	A, 8
		LD		*AR3, -8, B
		OR		B, A				; byte 0
		B		lk_shift
lk_odd:	; odd: bytes lo w0, hi w1, lo w1, hi w2, lo w2
		LD		*AR3(2), B
		AND		#0FFh, B
		LD		B, A				; byte 4
		SFTA	A, 8
		LD		*AR3(2), -8, B
		OR		B, A				; byte 3
		SFTA	A, 8
		LD		*AR3(1), B
		AND		#0FFh, B
		OR		B, A				; byte 2
		SFTA	A, 8
		LD		*AR3(1), -8, B
		OR		B, A				; byte 1
		SFTA	A, 8
		LD		*AR3, B
		AND		#0FFh, B
		OR		B, A				; byte 0
lk_shift:
		LD		*SP(0), ASM
		NOP
		LD		A, ASM, A			; >> headbit
		LD		*SP(4), B			; mask[bits]
		SFTL	B, 1
		ADD		#lk_mask, B
		STLM	B, AR3
		NOP
		NOP
		DLD		*AR3, B
		AND		B, A
		SSBX	SXM
		NOP
		SFTA	A, 8				; as a long (bits == 32: sign from bit 31)
		SFTA	A, -8
		MODEBACK *SP(0), *SP(1)
		FRAME	#2
		NOP
		FRET
lk_slow:
		MODEBACK *SP(0), *SP(1)
		FRAME	#2
		LDM		AR2, A				; b again; bits still on the stack
		FB		_oggpack_look_slow
