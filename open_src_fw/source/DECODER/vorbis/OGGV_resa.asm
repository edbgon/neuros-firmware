;******************************************************************************
;   OGGV_resa.asm - bobris: the residue decode loop of our Vorbis decoder
;   in assembly: codebook entry, unpack, dequantise and add, vector after
;   vector (OGGV_codebook.c vorbis_book_decodevv_add / decodev_add with
;   decode_map), the same arithmetic as the C.
;
;   Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
;
;   ogg_int16_t ogg_vv_fast(vvparm *P, oggpack_buffer *b)
;   Only books the C chose for it: 16-bit decode tree with 16-bit leaves
;   (dec_nodeb 2, dec_leafw 1), packed values (dec_type 1), dim <= 8, no
;   q_seq, codeword length <= 24, 1 or 2 channels. Vector by vector, while
;   the whole look-ahead lies in the current packet reference (then the
;   advance can never reach its end):
;     look 'read' bits (as OGGV_bita.asm), walk the tree one bit at a time
;     (the carry of SFTL gives the bit), advance, unpack the entry into
;     dim values of q_bits each, dequantise each as ogg_dequant
;     (OGGV_deca.asm) and add it to the channel buffers in turn.
;   Returns 0 when rem additions are done, 1 when the next vector needs
;   the C (end of a reference, or no leaf found); P's p0, p1, chptr, rem
;   then say where to go on.
;   vvparm offsets (checked in OGGV_codebook.c): t 0, read 1, dim 2, nqb 3,
;   qmask 4, qL 5, qH 6, big 7, nsh 8, ch 9, add 10 (long), p0 12, p1 13,
;   chptr 14, rem 15, vtmp 16..23, zero 24.
;   oggpack_buffer: headend 0 (long), headbit 2, headptr 3, headpos 4.
;   Registers: AR6 = P, AR2 = b, AR4 = p0, AR5 = p1, AR7 = additions left
;   - 1, AR1 counts, AR3 scratch pointer. SXM = 0 for bytes and addresses,
;   1 for the arithmetic; OVM = FRCT = C16 = 0; the caller's bits come back.
;******************************************************************************
	.mmregs
	.c_mode
	.def	_ogg_vv_fast
	.sect	".ogg_code"

; Stack after 4 pushes and FRAME -2: SP(0) scratch, SP(1) entry, SP(2)
; caller's ST1, SP(8) b.
_ogg_vv_fast:
		PSHM	AR1
		PSHM	AR6
		PSHM	AR7
		PSHM	ST1
		FRAME	#-2
		NOP
		STLM	A, AR6				; P
		MVDK	*SP(8), AR2			; b
		RSBX	OVM
		RSBX	FRCT
		RSBX	C16
		RSBX	SXM
		MVDK	*AR6(12), AR4		; p0
		MVDK	*AR6(13), AR5		; p1
		LD		*AR6(15), B			; additions left - 1
		SUB		#1, B
		STLM	B, AR7

vv_vec:	; -------- one vector --------
		RSBX	SXM
		BITF	*AR2, #8000h		; headend < 0: the C
		BC		vv_slow, TC
		DLD		*AR2, B				; read + headbit < headend * 8 ?
		SFTA	B, 3
		LD		*AR6(1), A
		ADD		*AR2(2), A
		SUB		A, B
		BC		vv_slow, BLEQ
		; the five bytes from headpos, LSb first (as OGGV_bita.asm)
		LD		*AR2(4), B
		SFTL	B, -1
		ADD		*AR2(3), B
		STLM	B, AR3
		LD		*AR2(2), B			; -headbit for ASM
		NEG		B
		STL		B, *SP(0)
		BITF	*AR2(4), #1
		BC		vv_odd, TC
		LD		*AR3(2), -8, A		; even: hi w0, lo w0, hi w1, lo w1, hi w2
		SFTA	A, 8
		LD		*AR3(1), B
		AND		#0FFh, B
		OR		B, A
		SFTA	A, 8
		LD		*AR3(1), -8, B
		OR		B, A
		SFTA	A, 8
		LD		*AR3, B
		AND		#0FFh, B
		OR		B, A
		SFTA	A, 8
		LD		*AR3, -8, B
		OR		B, A
		B		vv_gat
vv_odd:	LD		*AR3(2), B			; odd: lo w0, hi w1, lo w1, hi w2, lo w2
		AND		#0FFh, B
		LD		B, A
		SFTA	A, 8
		LD		*AR3(2), -8, B
		OR		B, A
		SFTA	A, 8
		LD		*AR3(1), B
		AND		#0FFh, B
		OR		B, A
		SFTA	A, 8
		LD		*AR3(1), -8, B
		OR		B, A
		SFTA	A, 8
		LD		*AR3, B
		AND		#0FFh, B
		OR		B, A
vv_gat:	LD		*SP(0), ASM
		NOP
		LD		A, ASM, A			; >> headbit: A = the look-ahead
		; walk the tree: node = t[2 * node + bit] until bit 15 marks a leaf
		LD		*AR6(1), B
		SUB		#1, B
		STLM	B, AR1				; read - 1
		LD		*AR6, B				; t (node 0)
vv_walk:
		SFTL	A, -1				; C = the next bit
		ADDC	*AR6(24), B			; + bit (the zero word)
		STLM	B, AR3
		NOP
		NOP
		LD		*AR3, B
		BITF	*AR3, #8000h
		BC		vv_leaf, TC
		LD		B, 1, B				; t + 2 * node
		ADD		*AR6, B
		BANZ	vv_walk, *AR1-
		B		vv_slow				; no leaf in 'read' bits: the C
vv_leaf:
		AND		#7FFFh, B			; the entry
		STL		B, *SP(1)
		; advance by the bits used: read - AR1 (+ headbit)
		LDM		AR1, B
		LD		*AR6(1), A
		SUB		B, A
		ADD		*AR2(2), A
		AND		#7, A, B
		STL		B, *AR2(2)			; headbit
		SFTL	A, -3				; whole bytes
		STL		A, *SP(0)
		LD		*AR2(4), B			; headpos += bytes
		ADD		*SP(0), B
		STL		B, *AR2(4)
		DLD		*AR2, B				; headend -= bytes (stays >= 1)
		SUB		A, B
		DST		B, *AR2
		; unpack: vtmp[j] = entry & qmask, entry >>= q_bits
		LD		*AR6(3), ASM		; -q_bits
		MVMM	AR6, AR3
		LD		*AR6(2), B
		SUB		#1, B
		STLM	B, AR1				; dim - 1
		MAR		*+AR3(16)			; vtmp
		LD		*SP(1), A
vv_unp:
		LD		A, B
		AND		*AR6(4), B
		STL		B, *AR3+
		LD		A, ASM, A
		BANZ	vv_unp, *AR1-
		; dequantise and add each value
		SSBX	SXM
		LD		*AR6(8), ASM		; - the shift after 16
		MVMM	AR6, AR3
		LD		*AR6(2), B
		SUB		#1, B
		STLM	B, AR1
		MAR		*+AR3(16)
		NOP
vv_dq:
		LD		*AR3+, T			; v
		MPYU	*AR6(5), A			; v * qL
		MPYU	*AR6(6), B			; v * qH, low 16 bits << 16
		SFTL	B, 15
		SFTL	B, 1
		ADD		B, A
		SFTA	A, 8				; modulo 2^32, signed
		SFTA	A, -8
		BITF	*AR6(7), #1
		BC		vv_nb, NTC
		SFTA	A, -16
vv_nb:	LD		A, ASM, A			; >> shift
		DADD	*AR6(10), A			; + add
		BITF	*AR6(14), #1		; which channel
		BC		vv_c1, TC
		DADD	*AR4, A				; channel 0
		DST		A, *AR4
		BITF	*AR6(9), #2			; stereo: on to channel 1
		BC		vv_mono, NTC
		ST		#1, *AR6(14)
		B		vv_cnt
vv_mono:
		MAR		*+AR4(2)			; mono: next position
		B		vv_cnt
vv_c1:	DADD	*AR5, A				; channel 1, then the next position
		DST		A, *AR5
		ST		#0, *AR6(14)
		MAR		*+AR4(2)
		MAR		*+AR5(2)
vv_cnt:	BANZ	vv_more, *AR7-
		; all additions done
		ST		#0, *AR6(15)
		LD		#0, A
		B		vv_out
vv_more:
		BANZ	vv_dq, *AR1-
		B		vv_vec

vv_slow:	; the next vector goes to the C
		LDM		AR7, B
		ADD		#1, B
		STL		B, *AR6(15)
		LD		#1, A
vv_out:
		LDM		AR4, B
		STL		B, *AR6(12)
		LDM		AR5, B
		STL		B, *AR6(13)
		LDM		ST1, B				; give back OVM, SXM, C16, FRCT
		AND		#0FC3Fh, B
		STL		B, *SP(0)
		LD		*SP(2), B
		AND		#03C0h, B
		OR		*SP(0), B
		STLM	B, ST1
		FRAME	#3
		NOP
		POPM	AR7
		POPM	AR6
		POPM	AR1
		FRET
