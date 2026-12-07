;******************************************************************************
;                           A S M   M O D U L E   F I L E
;
;   bobris branch: read 255 words from the hard disk data port.
;
;   void HDD__readData255(unsigned short *dst);
;
;   Replaces the C loop in HDD__rdSec (non-swapped path). The firmware never
;   sets an ATA transfer mode, so bus timing comes only from the I/O wait
;   states and from the gap between reads. The original (unoptimised) C loop
;   left about 18 CPU cycles between data-port reads; HDD_GAP keeps the same
;   spacing (RPT/NOP 1+13, BANZ 4). Lower it only after testing on hardware.
;
;   Far mode (-mf): FCALL/FRET; argument in A; AR2/AR3 are save-on-call.
;******************************************************************************

	.def	_HDD__readData255

HDD_GAP		.set	12				; RPT count: HDD_GAP+1 NOPs per word

	.sect	".hdd_code"

_HDD__readData255:
		stlm	A, AR2				; AR2 -> destination
		stm		#254, AR3			; 255 words
		nop
READ_LOOP:
		portr	8000h, *AR2+		; HDD_CS0 data register (port8000)
		rpt		#HDD_GAP
		nop
		banz	READ_LOOP, *AR3-
		fret
