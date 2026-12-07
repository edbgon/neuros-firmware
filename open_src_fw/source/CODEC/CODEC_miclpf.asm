;******************************************************************************
;                           A S M   M O D U L E   F I L E
;
;    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.
;
;-------------------------------------------------------------------------------
;REVISIONS:
;		2002/10/18      T. Johnson
;		Initial Creation.
;		2003/12/12      Michael Gao
;		Merged into 2.0 code base.
;
;******************************************************************************/
;	
;/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
	.include "../feature.inc"

;
;*******************************************************************************/
; int CODEC_micLPF(FILTER *)
; Implements a LPF for microphone recordings to minimize noise.
;» round(32767*b)
;
;ans =
;
;  Columns 1 through 6 
;
;        -412        -852        -428         520        1226         267
;
;  Columns 7 through 12 
;
;       -1696       -2291         808        6725       11556       11556
;
;  Columns 13 through 18 
;
;        6725         808       -2291       -1696         267        1226
;
;  Columns 19 through 22 
;
;         520        -428        -852        -412


length	.set	0
pdelay	.set	1
pcoeff	.set	2

	.mmregs
	
	.sect ".iprog_resident"
	
	.def _CODEC_micLPF
CoeffSize		.set	22
DeemphasisCoeff		.word	-412, -852, -428, 520, 1226, 267
			.word	-1696, -2291, 808, 6725, 11556, 11556
			.word	6725, 808, -2291, -1696, 267, 1226
			.word	520, -428, -852, -412


HPF_Coeffs:
		.word -16272		; -0.9932, -a(2)
		.word 32653			; 1.9931, -a(1)
		.word 16383			; 1.0 (b(2)
		.word -32767		; -2 b(1)

	.sect ".encoder_code"
_CODEC_micLPF:
 .if 0
	stlm A, AR0					; AR0 points to the structure
	pshm ST0
	pshm ST1
	ssbx OVM					; 2/26/02
	rsbx FRCT
	mvdk *AR0(pdelay), *(AR3)	; pointer to end of taps
	nop
	
	rptz A, #CoeffSize-1
		macd *AR3-, DeemphasisCoeff, A

	popm ST1
	popm ST0
 .if __far_mode
	fretd
 .else
 	retd
 .endif
	sfta A, -15
	nop
 .else
	stlm A, AR0					; AR0 points to the structure
	pshm ST0
	pshm ST1
	ld *AR0(pdelay), A
	sub #CoeffSize-1, A
	stlm A, AR3
	ssbx OVM					; 2/26/02
	ssbx FRCT

	ld *AR3-, 15, A
	macp *AR3-, HPF_Coeffs, A
	macp *AR3+, HPF_Coeffs+1, A
	ld A, B
	macp *AR3-, HPF_Coeffs+2, A
	macd *AR3, HPF_Coeffs+3, A
	sth B, *AR3+
	mar *AR3+
	sth A, *AR3
	
	ldm AR3, A
	add #CoeffSize-1, A
	stlm A, AR3
	nop
	
	rptz A, #CoeffSize-1
		macd *AR3-, DeemphasisCoeff, A
		

			
		

	popm ST1
	popm ST0
 .if __far_mode
	fretd
 .else
 	retd
 .endif
	sfta A, -15
	nop
	.endif
	.end

			
;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
;*****************************************************************************/
