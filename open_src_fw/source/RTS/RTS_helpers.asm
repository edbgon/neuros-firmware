;******************************************************************************
;   RTS_helpers.asm - bobris: integer helpers called by the C54x compiler,
;   replacing the members of TI's rts500EXT.lib that do integer arithmetic,
;   plus setjmp/longjmp.
;
;   Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
;
;   How the compiler calls them: FCALL/FRET (far mode); first operand in A,
;   second on the stack (an int at SP(2), a long at SP(2) high and SP(3)
;   low, as seen on entry); result in A; right shifts get the NEGATED count.
;
;   The compiler's optimiser knows what each of TI's helpers leaves behind
;   and relies on it, so these give the same machine state, not just the
;   same C result (worked out from TI's behaviour, 2026-12-01; the
;   side-by-side test TEST=rtscmp compares them on the player):
;     - B, T and AR0-AR7 come back unchanged.
;     - A: all 40 bits as TI's (guard bits included).
;     - SXM afterwards: 0 after I$$DIV, I$$MOD, I$$UDIV, I$$UMOD, L$$DIVU,
;       L$$MODU and L$$SRU (count not 0); 1 after L$$SRS; unchanged after
;       L$$SL, L$$MPY and L$$SRU with count 0. L$$DIVS and L$$MODS leave
;       1 when |divisor| >= |dividend| and 0 otherwise. (Compiled code
;       uses this: e.g. a DADD right after L$$SRU relies on SXM = 0.)
;     - ASM after a shift: as TI's (the count, or what is left of it).
;     - Stack arguments are left as they are (TI's overwrite some; nothing
;       may rely on that).
;   The arithmetic uses the operating modes as the caller left them, as
;   TI's does: C code runs with OVM = FRCT = C16 = 0.
;
;   One instruction separates FRAME from the next stack access, and SXM
;   changes from the next instruction that depends on SXM. Every routine
;   keeps SP even (pushes + frame words even): an interrupt arriving here
;   runs C code on this stack, and its 32-bit locals need even addresses.
;******************************************************************************

	.mmregs
	.c_mode

; Families can be left out (0) for testing; TI's member is then linked.
RTS_IDIV	.set	1
RTS_UDIV	.set	1
RTS_MPY		.set	1
RTS_SHIFT	.set	1
RTS_LDIV	.set	1

	.if RTS_IDIV
	.def	I$$DIV, I$$MOD
	.endif
	.if RTS_UDIV
	.def	I$$UDIV, I$$UMOD
	.endif
	.if RTS_MPY
	.def	L$$MPY
	.endif
	.if RTS_SHIFT
	.def	L$$SL, L$$SRS, L$$SRU
	.endif
	.if RTS_LDIV
	.def	L$$DIVS, L$$DIVU, L$$MODS, L$$MODU
	.endif
	.def	_setjmp, __setjmp, _longjmp

	.text

	.if RTS_IDIV
;------------------------------------------------------------------------------
; int I$$DIV(int a, int b), I$$MOD: signed 16-bit, rounding toward zero.
; |a| / |b| by 16 conditional subtractions: AL = quotient, AH = remainder.
; DIV negates all of A when the signs differ, MOD gives the remainder with
; the sign of a. SXM = 0 afterwards.
; Stack after 3 pushes and FRAME -3: SP(0) |b|, SP(1) sign word, SP(2)
; scratch, SP(8) b.
;------------------------------------------------------------------------------
I$$DIV:
		PSHM	BG
		PSHM	BH
		PSHM	BL
		FRAME	#-3
		SSBX	SXM
		STL		A, *SP(2)
		LD		*SP(2), A			; a, sign-extended from 16 bits
		LD		*SP(8), B			; b
		XOR		A, B
		STL		B, *SP(1)			; bit 15: the signs differ
		ABS		A
		LD		*SP(8), B
		ABS		B
		STL		B, *SP(0)			; |b| (0x8000 for -32768)
		RSBX	SXM
		NOP
		RPT		#15
		SUBC	*SP(0), A
		BITF	*SP(1), #8000h
		BC		idiv_out, NTC
		NEG		A
		B		idiv_out
I$$MOD:
		PSHM	BG
		PSHM	BH
		PSHM	BL
		FRAME	#-3
		SSBX	SXM
		STL		A, *SP(1)			; bit 15: a < 0
		STL		A, *SP(2)
		LD		*SP(2), A
		ABS		A
		LD		*SP(8), B
		ABS		B
		STL		B, *SP(0)
		RSBX	SXM
		NOP
		RPT		#15
		SUBC	*SP(0), A
		SFTL	A, -16				; the remainder
		BITF	*SP(1), #8000h
		BC		idiv_out, NTC
		NEG		A
idiv_out:
		FRAME	#3
		NOP
		POPM	BL
		POPM	BH
		POPM	BG
		FRET
	.endif

	.if RTS_UDIV
;------------------------------------------------------------------------------
; unsigned I$$UDIV(unsigned a, unsigned b), I$$UMOD. UDIV leaves AL =
; quotient and AH = remainder, UMOD A = remainder. SXM = 0 afterwards.
; Touches only A.
;------------------------------------------------------------------------------
I$$UDIV:
		RSBX	SXM
		AND		#0FFFFh, A			; a, nothing above it
		RPT		#15
		SUBC	*SP(2), A
		FRET
I$$UMOD:
		RSBX	SXM
		AND		#0FFFFh, A
		RPT		#15
		SUBC	*SP(2), A
		SFTL	A, -16
		FRET
	.endif

	.if RTS_MPY
;------------------------------------------------------------------------------
; long L$$MPY(long a, long b): a * b, low 32 bits correct.
;   A = aL * bL (unsigned) + ((bL * a[32:16] + aL * bH') << 16)
; where a[32:16] is the 17-bit top of the operand as it comes (guard bit 32
; as its sign) and bH' is bH extended under the caller's SXM: the cross
; products only change bits above 31, and those are kept as TI's.
; SXM unchanged.
; Stack after 4 pushes and FRAME -2: SP(0) aH, SP(1) aL, SP(8) bH, SP(9) bL.
;------------------------------------------------------------------------------
L$$MPY:
		PSHM	BG
		PSHM	BH
		PSHM	BL
		PSHM	T
		FRAME	#-2
		NOP
		DST		A, *SP(0)
		MPYA	*SP(9)				; B = bL * a[32:16], T = bL
		LD		*SP(8), 16, A		; bH, extended under SXM
		MACA	*SP(1), B			; B += aL * bH', T = aL
		MPYU	*SP(9), A			; A = aL * bL, unsigned
		SFTA	B, 8
		ADD		B, 8, A				; + B << 16
		FRAME	#2
		NOP
		POPM	T
		POPM	BL
		POPM	BH
		POPM	BG
		FRET
	.endif

	.if RTS_SHIFT
;------------------------------------------------------------------------------
; long L$$SL(long a, int n): a << n.
; long L$$SRS(long a, int -n): a >> n, arithmetic on the low 32 bits.
; unsigned long L$$SRU(unsigned long a, int -n): a >> n, logical.
; The count's low 5 bits matter. A shift of 16 or more is done as 16 bits
; first and the rest with ASM (which holds the rest afterwards):
;   SL:  < 16: the whole 40-bit A shifted; >= 16: low 32 bits first.
;   SRS: SXM = 1, A sign-extended from bit 31 first; count 0 returns that.
;   SRU: guard bits cleared first; SXM = 0 unless the count is 0.
; Stack after 3 pushes and FRAME -1: SP(0) count for ASM, SP(6) n.
;------------------------------------------------------------------------------
L$$SL:
		PSHM	BG
		PSHM	BH
		PSHM	BL
		FRAME	#-1
		NOP
		LD		*SP(6), B
		BITF	*SP(6), #16
		BC		sl_rest, NTC
		SFTL	A, 15
		SFTL	A, 1				; << 16, low 32 bits
		AND		#15, B
sl_rest:
		STL		B, *SP(0)
		LD		*SP(0), ASM
		NOP
		LD		A, ASM, A
		B		shift_out
L$$SRS:
		PSHM	BG
		PSHM	BH
		PSHM	BL
		FRAME	#-1
		SSBX	SXM
		NOP
		SFTA	A, 8
		SFTA	A, -8				; sign-extend from bit 31
		LD		*SP(6), B
		BC		shift_out, BEQ		; count 0
		BITF	*SP(6), #16
		BC		srs_rest, TC		; -16 .. -1
		SFTA	A, -16
		OR		#16, B				; 16 of it done
srs_rest:
		STL		B, *SP(0)
		LD		*SP(0), ASM
		NOP
		LD		A, ASM, A
		B		shift_out
L$$SRU:
		PSHM	BG
		PSHM	BH
		PSHM	BL
		FRAME	#-1
		NOP
		SFTL	A, 0				; guard bits cleared
		LD		*SP(6), B
		BC		shift_out, BEQ		; count 0: SXM as it was
		BITF	*SP(6), #16
		BC		sru_rest, TC
		SFTL	A, -16
		OR		#16, B
sru_rest:
		RSBX	SXM
		STL		B, *SP(0)
		LD		*SP(0), ASM
		NOP
		LD		A, ASM, A
shift_out:
		FRAME	#1
		NOP
		POPM	BL
		POPM	BH
		POPM	BG
		FRET
	.endif

	.if RTS_LDIV
;------------------------------------------------------------------------------
; long L$$DIVS(long n, long d), L$$MODS; unsigned long L$$DIVU, L$$MODU.
; Rounding toward zero, the remainder with the sign of n. When |d| >= |n|
; the answer is known (quotient 1 or 0, remainder 0 or n); otherwise
; ldiv_core divides. Division by 0 gives what TI's does (0/0 = 1, n/0 =
; all ones over the significant bits of n).
; Stack after 3 pushes and FRAME -5: SP(0..1) |d|, SP(2) sign word,
; SP(10..11) d.
;------------------------------------------------------------------------------
L$$DIVU:
		PSHM	BG
		PSHM	BH
		PSHM	BL
		FRAME	#-5
		RSBX	SXM
		NOP
		SFTL	A, 0				; n, guard bits cleared
		DLD		*SP(10), B
		DST		B, *SP(0)
		SUB		A, B				; d - n
		BC		ldiv_one, BEQ
		BC		ldiv_zero, BGT
		FCALL	ldiv_core
		B		ldiv_out
L$$MODU:
		PSHM	BG
		PSHM	BH
		PSHM	BL
		FRAME	#-5
		RSBX	SXM
		NOP
		SFTL	A, 0
		DLD		*SP(10), B
		DST		B, *SP(0)
		SUB		A, B
		BC		ldiv_zero, BEQ
		BC		ldiv_out, BGT		; d > n: the remainder is n
		FCALL	ldiv_core
		LD		B, A
		B		ldiv_out
L$$DIVS:
		PSHM	BG
		PSHM	BH
		PSHM	BL
		FRAME	#-5
		SSBX	SXM
		NOP
		SFTA	A, 8
		SFTA	A, -8				; n, sign-extended from bit 31
		LD		*SP(10), 16, B
		XOR		A, B
		STH		B, *SP(2)			; bit 15: the signs differ
		ABS		A
		DLD		*SP(10), B
		ABS		B
		DST		B, *SP(0)			; |d|
		SUB		A, B
		BC		divs_one, BEQ
		BC		ldiv_zero, BGT
		FCALL	ldiv_core
		B		ldiv_sign
divs_one:
		LD		#1, A
		B		ldiv_sign
L$$MODS:
		PSHM	BG
		PSHM	BH
		PSHM	BL
		FRAME	#-5
		SSBX	SXM
		NOP
		STH		A, *SP(2)			; bit 15: n < 0
		SFTA	A, 8
		SFTA	A, -8
		ABS		A
		DLD		*SP(10), B
		ABS		B
		DST		B, *SP(0)
		SUB		A, B
		BC		ldiv_zero, BEQ
		BC		ldiv_sign, BGT		; |d| > |n|: the remainder is n
		FCALL	ldiv_core
		LD		B, A
ldiv_sign:
		BITF	*SP(2), #8000h
		BC		ldiv_out, NTC
		NEG		A
		B		ldiv_out
ldiv_one:
		LD		#1, A
		B		ldiv_out
ldiv_zero:
		LD		#0, A
ldiv_out:
		FRAME	#5
		NOP
		POPM	BL
		POPM	BH
		POPM	BG
		FRET

;------------------------------------------------------------------------------
; ldiv_core: A = n (unsigned, n > d), divisor at the caller's SP(0..1).
; Restoring division from n's first 1 bit on: the bits of n leave the top
; of A as quotient bits come in at the bottom; B is the partial remainder.
; Returns A = quotient, B = remainder, SXM = 0. Uses AR1 (saved).
; Stack: 2 words return address, AR1, FRAME -1: the divisor at SP(4..5).
;------------------------------------------------------------------------------
ldiv_core:
		PSHM	AR1
		FRAME	#-1
		RSBX	SXM
		STM		#31, AR1			; bits after the first 1
core_lead:
		SFTL	A, 1
		BC		core_first, C		; n's first 1 bit
		MAR		*AR1-
		B		core_lead
core_first:
		LD		#1, B
core_step:
		DSUB	*SP(4), B
		BC		core_back, BLT
		OR		#1, A				; quotient bit 1
		B		core_next
core_back:
		DADD	*SP(4), B			; quotient bit 0: restore
core_next:
		BANZ	core_more, *AR1-
		FRAME	#1
		POPM	AR1
		FRET
core_more:
		SFTL	B, 1
		SFTL	A, 1				; next bit of n into C
		BC		core_step, NC
		OR		#1, B
		B		core_step
	.endif

;------------------------------------------------------------------------------
; int setjmp(jmp_buf env) / void longjmp(jmp_buf env, int val)
; env (6 words used of the 13 the header declares): AR1, AR6, AR7 (the
; registers a C function must preserve), SP on entry, and the return
; address (XPC at SP(0), PC at SP(1) on entry).
; These are ordinary C calls: AR2 may be used freely.
;------------------------------------------------------------------------------
_setjmp:
__setjmp:
		STLM	A, AR2
		NOP
		NOP
		LDM		AR1, A
		STL		A, *AR2+
		LDM		AR6, A
		STL		A, *AR2+
		LDM		AR7, A
		STL		A, *AR2+
		LDM		SP, A
		STL		A, *AR2+
		LD		*SP(0), A
		STL		A, *AR2+
		LD		*SP(1), A
		STL		A, *AR2+
		LD		#0, A
		FRET

_longjmp:
		STLM	A, AR2
		LD		*SP(2), A			; val
		BC		longjmp_val, ANEQ
		LD		#1, A				; longjmp(env, 0) makes setjmp return 1
longjmp_val:
		LD		*AR2+, B
		STLM	B, AR1
		LD		*AR2+, B
		STLM	B, AR6
		LD		*AR2+, B
		STLM	B, AR7
		LD		*AR2+, B
		STLM	B, SP
		NOP
		NOP
		NOP
		LD		*AR2+, B
		STL		B, *SP(0)			; return to setjmp's caller
		LD		*AR2+, B
		STL		B, *SP(1)
		NOP
		FRET
