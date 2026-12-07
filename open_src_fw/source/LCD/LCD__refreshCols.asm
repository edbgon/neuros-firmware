;******************************************************************************
;                           A S M   M O D U L E   F I L E
;
;   bobris branch: column loop of LCD__refresh (LCD_refresh.c).
;
;   void LCD__refreshCols(LCD_COLS *x);
;       x = { unsigned short *pD;   first column word in LCD_mbuf
;             unsigned short n;     columns (>= 1)
;             unsigned short mask;  second-byte mask (grey level plane)
;             unsigned short hi;    1: use the high byte of each word
;             unsigned short tmp; } scratch
;   For each column: v = byte of *pD; write v, then v & mask, to LCD_ACCESS
;   (port 100Dh); pD += 8.
;
;   The C loop ran from external SRAM, so its writes were ~1 us apart and a
;   full redraw took ~9 ms. This runs on-chip with a fixed gap: LCD_GAP+1
;   NOPs plus ~4 cycles between two writes, ~0.45 us from one write to the
;   next at 120 MHz (each port write itself takes 15 cycles with the I/O
;   wait states), and the same spacing whatever the Bus Speed setting.
;   Raise LCD_GAP if the display ever shows garbage.
;
;   Far mode (-mf): FCALL/FRET; argument in A; AR2-AR5 are save-on-call.
;******************************************************************************

	.def	_LCD__refreshCols

LCD_GAP		.set	40				; RPT count: LCD_GAP+1 NOPs after a write

	.sect	".saram0_3_resident"

_LCD__refreshCols:
		stlm	A, AR3				; AR3 -> LCD_COLS
		nop
		nop
		ld		*AR3, A
		stlm	A, AR2				; AR2 -> column word
		ld		*AR3(1), A
		sub		#1, A
		stlm	A, AR5				; AR5 = n - 1
		mvmm	AR3, AR4
		nop
		nop
		mar		*+AR4(4)			; AR4 -> tmp
		ld		*AR3(3), A
		nop
		bc		COLS_LO, AEQ

COLS_HI:
		ld		*AR2, A
		sftl	A, -8
		and		#0FFh, A
		stl		A, *AR4
		portw	*AR4, 100Dh			; LCD_ACCESS = v
		rpt		#LCD_GAP
		nop
		and		*AR3(2), A
		stl		A, *AR4
		portw	*AR4, 100Dh			; LCD_ACCESS = v & mask
		rpt		#LCD_GAP
		nop
		mar		*+AR2(8)
		banz	COLS_HI, *AR5-
		fret

COLS_LO:
		ld		*AR2, A
		and		#0FFh, A
		stl		A, *AR4
		portw	*AR4, 100Dh			; LCD_ACCESS = v
		rpt		#LCD_GAP
		nop
		and		*AR3(2), A
		stl		A, *AR4
		portw	*AR4, 100Dh			; LCD_ACCESS = v & mask
		rpt		#LCD_GAP
		nop
		mar		*+AR2(8)
		banz	COLS_LO, *AR5-
		fret
