;******************************************************************************
;   RTS_fltcall.asm - bobris: the compiler's float helpers (F$$ADD ...), pow and
;   sqrt on RTS_float.c, in place of TI's rts500EXT.lib (build.py FLT=own).
;   Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
;
;   First operand in A, second on the stack (SP(2), SP(3) at entry), result
;   in A. B (40 bits), T and the AR registers come back unchanged, and so do
;   the mode bits and ASM: the compiler keeps values in them over the call.
;   (Only those bits of ST1: an interrupt may have changed others.) SP stays
;   even: 10 saved words + 4.
;******************************************************************************
	.mmregs
	.c_mode
	.ref	_flt_add, _flt_mul, _flt_div, _flt_cmp, _flt_ultof, _flt_ltof
	.ref	_flt_ftol, _flt_ftoul, _flt_ftoi, _flt_ftou, _flt_pow, _flt_sqrt
	.def	F$$ADD, F$$SUB, F$$MUL, F$$DIV, F$$COMPARE, F$$NEG, _pow, _sqrt
	.def	F$$ITOF, F$$UTOF, F$$LTOF, F$$ULTOF, F$$FTOI, F$$FTOU, F$$FTOL, F$$FTOUL
	.sect	".text"

SAVE	.macro
		PSHM	AR0
		PSHM	AR2
		PSHM	AR3
		PSHM	AR4
		PSHM	AR5
		PSHM	T
		PSHM	BL
		PSHM	BH
		PSHM	BG
		PSHM	ST1
		FRAME	#-4
		NOP
		RSBX	OVM
		RSBX	FRCT
		RSBX	C16
	.endm
TWO		.macro
		DLD		*SP(16), B
		DST		B, *SP(0)
	.endm

flt_out:
		LDM		ST1, B
		AND		#0FC20h, B
		STL		B, *SP(0)
		LD		*SP(4), B
		AND		#03DFh, B
		OR		*SP(0), B
		STLM	B, ST1
		FRAME	#5
		POPM	BG
		POPM	BH
		POPM	BL
		POPM	T
		POPM	AR5
		POPM	AR4
		POPM	AR3
		POPM	AR2
		POPM	AR0
		NOP
		FRET

F$$ADD:
		SAVE
		TWO
		FCALL	#_flt_add
		FB		flt_out

F$$SUB:
		SAVE
		TWO
		XORM	#8000h, *SP(0)
		FCALL	#_flt_add
		FB		flt_out

F$$MUL:
		SAVE
		TWO
		FCALL	#_flt_mul
		FB		flt_out

F$$DIV:
		SAVE
		TWO
		FCALL	#_flt_div
		FB		flt_out

F$$COMPARE:
		SAVE
		TWO
		FCALL	#_flt_cmp
		FB		flt_out

F$$ITOF:
		SAVE
		SSBX	SXM
		STL		A, *SP(0)
		NOP
		LD		*SP(0), A
		FCALL	#_flt_ltof
		FB		flt_out

F$$UTOF:
		SAVE
		STL		A, *SP(0)
		NOP
		LDU		*SP(0), A
		FCALL	#_flt_ultof
		FB		flt_out

F$$LTOF:
		SAVE
		FCALL	#_flt_ltof
		FB		flt_out

F$$ULTOF:
		SAVE
		FCALL	#_flt_ultof
		FB		flt_out

F$$FTOI:
		SAVE
		FCALL	#_flt_ftoi
		FB		flt_out

F$$FTOU:
		SAVE
		FCALL	#_flt_ftou
		FB		flt_out

F$$FTOL:
		SAVE
		FCALL	#_flt_ftol
		FB		flt_out

F$$FTOUL:
		SAVE
		FCALL	#_flt_ftoul
		FB		flt_out

F$$NEG:								; 0 stays 0
		FRAME	#-2
		NOP
		DST		A, *SP(0)
		BITF	*SP(0), #7F80h
		BC		neg_0, NTC
		XORM	#8000h, *SP(0)
		NOP
		DLD		*SP(0), A
neg_0:
		FRAME	#2
		NOP
		FRET

_pow:
		FB		_flt_pow
_sqrt:
		FB		_flt_sqrt
