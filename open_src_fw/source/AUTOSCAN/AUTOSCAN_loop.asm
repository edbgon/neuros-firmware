;******************************************************************************
;   AUTOSCAN_loop.asm - bobris: the per-sample loop of the channel search (C model:
;   tools/autoscantest/looptest.c).
;   Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
;   void AUTOSCAN_sums(int *l, int *r, int n, int *last, long *res)
;   x = (l >> 2) + (r >> 2), y = (x >> 1) - (last >> 1); res[0] += x*x >> 8,
;   res[1] += y*y >> 8. SP: 0 scratch, 1 x, 2 y, 3 x >> 1 before, 5 ST1
;******************************************************************************
	.mmregs
	.c_mode
	.def	_AUTOSCAN_sums
	.sect	".autoscan_code"
_AUTOSCAN_sums:
		STLM	A, AR2
		PSHM	ST1
		FRAME	#-5
		NOP
		RSBX	OVM
		RSBX	C16
		RSBX	FRCT
		SSBX	SXM
		NOP
		MVDK	*SP(8), AR3
		MVDK	*SP(10), AR5
		MVDK	*SP(11), AR4
		LD		*SP(9), A
		SUB		#1, A
		STLM	A, AR0
		LD		*AR5, A
		SFTA	A, -1
		STL		A, *SP(3)
sums_l:
		LD		*AR2+, A
		SFTA	A, -2
		LD		*AR3+, B
		SFTA	B, -2
		ADD		B, A
		STL		A, *SP(1)
		SFTA	A, -1
		LD		A, B
		SUB		*SP(3), A
		STL		B, *SP(3)
		STL		A, *SP(2)
		LD		*SP(1), T
		MPY		*SP(1), A
		SFTA	A, -8
		DADD	*AR4, A
		DST		A, *AR4+
		LD		*SP(2), T
		MPY		*SP(2), A
		SFTA	A, -8
		DADD	*AR4, A
		DST		A, *AR4-
		BANZ	sums_l, *AR0-
		LD		*SP(1), A
		STL		A, *AR5
		LDM		ST1, B
		AND		#0FC3Fh, B
		STL		B, *SP(0)
		LD		*SP(5), B
		AND		#03C0h, B
		OR		*SP(0), B
		STLM	B, ST1
		FRAME	#6
		NOP
		FRET
