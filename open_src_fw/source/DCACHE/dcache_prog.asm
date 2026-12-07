;******************************************************************************
;                           A S M   M O D U L E   F I L E
;
;   bobris branch: copy one 256-word cache line between data memory and the
;   cache store in external program SRAM (see dcache.c).
;
;   void DCACHE__progRead(DCACHE_XFER *x);   store line -> x->data
;   void DCACHE__progWrite(DCACHE_XFER *x);  x->data -> store line
;   void DCACHE__tblRead/tblWrite: the same for one 4-word line table entry
;
;   DCACHE_XFER is { unsigned short line; unsigned short *data; }.
;   Far mode (-mf): called with FCALL, return with FRET. The argument
;   arrives in A. AR2/AR3 are save-on-call registers.
;******************************************************************************

	.def	_DCACHE__progRead
	.def	_DCACHE__progWrite
	.def	_DCACHE__tblRead
	.def	_DCACHE__tblWrite
	.def	_DCACHE_store
	.def	_DCACHE_table

; DCACHE_LINES_ALL (8 HDD + 32 NAND = 40) x 256 words, and 40 x 4 words of
; line table. Uninitialised; placed in SRAM3 by the linker command file
; (section .diskcache).
_DCACHE_store	.usect	".diskcache", 40*256
_DCACHE_table	.usect	".diskcache", 40*4

	.sect	".saram0_3_resident"

;; A = address of x->line in the area at :base: (23-bit program address),
;; lines of 2^:shift: words; AR2 = x->data.
SETUP	.macro base, shift
		stlm	A, AR3				; AR3 -> argument block
		nop
		nop
		ldx		#:base:, 16, A		; A = area address (23-bit)
		or		#:base:, A, A
		ld		*AR3, :shift:, B	; B = line << shift
		add		B, A
		ld		*AR3(1), B			; B = data pointer
		stlm	B, AR2
		nop
		nop
		.endm

_DCACHE__progRead:
		SETUP	_DCACHE_store, 8
		rpt		#255
		reada	*AR2+				; program[A++] -> data
		fret

_DCACHE__progWrite:
		SETUP	_DCACHE_store, 8
		rpt		#255
		writa	*AR2+				; data -> program[A++]
		fret

_DCACHE__tblRead:
		SETUP	_DCACHE_table, 2
		rpt		#3
		reada	*AR2+
		fret

_DCACHE__tblWrite:
		SETUP	_DCACHE_table, 2
		rpt		#3
		writa	*AR2+
		fret
