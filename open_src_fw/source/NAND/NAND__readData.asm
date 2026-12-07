;******************************************************************************
;                           A S M   M O D U L E   F I L E
;
;   bobris branch (ROADMAP item 4): fast NAND sector read.
;
;   void NAND__read128(unsigned short *dst);
;       Reads 256 bytes from the NAND data port (CPLD_RDWR, port 5) and packs
;       them into 128 words, first byte high (the unswapped layout).
;
;   void NAND__xorSums(NAND_XOR *x);
;       x = { unsigned short *data; unsigned short wall; unsigned short wk[7]; }
;       wall  = XOR of all 128 words,
;       wk[k] = XOR of the words whose index has bit k set.
;       NAND__rwSec.c turns these into the same three ECC registers as the
;       old per-byte C loop (the column parity table is linear and its bit 6
;       is the byte parity; checked on the host against the old loop).
;
;   The old C loop spent ~60 cycles per byte; this one does the port reads
;   at a few cycles apart. There are always 4+ cycles between the two port
;   reads of a word and 3+ between words (the NAND only needs its read
;   pulse high for ~20 ns; at 120 MHz a cycle is 8.3 ns, and every port
;   access itself takes 15 cycles with the 14 I/O wait states).
;
;   Far mode (-mf): FCALL/FRET; argument in A; AR2-AR5 are save-on-call.
;******************************************************************************

	.def	_NAND__read128
	.def	_NAND__xorSums
	.def	_NAND__write128
	.def	_NAND__write128swap

	.mmregs						; AL for portw *(AL) (bobris)
	.sect	".nand_code"

_NAND__read128:
		stlm	A, AR2				; AR2 -> destination
		stm		#127, AR3			; 128 words
		nop
READ_LOOP:
		portr	5, *AR2				; first byte
		ld		*AR2, 8, A
		and		#0FFh, 8, A			; A = byte0 << 8
		nop
		nop
		portr	5, *AR2				; second byte
		ld		*AR2, B
		and		#0FFh, B
		or		B, A
		stl		A, *AR2+
		banz	READ_LOOP, *AR3-
		fret

;; bobris: void NAND__write128(const unsigned short *src);
;;         void NAND__write128swap(const unsigned short *src);
;; Write 128 words as 256 bytes to the NAND data port, first byte = high half
;; (write128) or low half (write128swap), with the same spacing between port
;; accesses as the read loop. The ECC comes from NAND__xorSums over the same
;; buffer (NAND__rwSec.c); the old C loop took ~60 cycles per byte.
_NAND__write128:
		stlm	A, AR2				; AR2 -> source
		stm		#127, AR3			; 128 words
		nop
WRITE_LOOP:
		ldu		*AR2, A
		sftl	A, -8				; first byte: high half
		portw	*(AL), 5
		nop
		nop
		ldu		*AR2+, A
		and		#0FFh, A			; second byte: low half
		portw	*(AL), 5
		banz	WRITE_LOOP, *AR3-
		fret

_NAND__write128swap:
		stlm	A, AR2				; AR2 -> source
		stm		#127, AR3			; 128 words
		nop
WRITE_LOOP_SW:
		ldu		*AR2, A
		and		#0FFh, A			; first byte: low half
		portw	*(AL), 5
		nop
		nop
		ldu		*AR2+, A
		sftl	A, -8				; second byte: high half
		portw	*(AL), 5
		banz	WRITE_LOOP_SW, *AR3-
		fret

;; XOR of nruns runs of run words, starting run words into the block and
;; run words apart; result to x[slot].
WSUM	.macro	run, nruns, slot
		ld		*AR4, A
		add		#:run:, A
		stlm	A, AR2
		stm		#(:nruns:-1), AR3
		ld		#0, A
		nop
lp?:
		rpt		#(:run:-1)
		xor		*AR2+, A
		mar		*+AR2(:run:)
		banz	lp?, *AR3-
		stl		A, *AR4(:slot:)
		.endm

_NAND__xorSums:
		stlm	A, AR4				; AR4 -> NAND_XOR
		nop
		nop
		ld		*AR4, A
		stlm	A, AR2
		nop
		nop
		rptz	A, #127
		xor		*AR2+, A
		stl		A, *AR4(1)			; wall
		WSUM	1, 64, 2
		WSUM	2, 32, 3
		WSUM	4, 16, 4
		WSUM	8, 8, 5
		WSUM	16, 4, 6
		WSUM	32, 2, 7
		WSUM	64, 1, 8
		fret
