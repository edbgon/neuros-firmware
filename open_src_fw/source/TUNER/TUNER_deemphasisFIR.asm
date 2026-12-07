;******************************************************************************
;                           A S M   M O D U L E   F I L E
;
;    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.
;
;-------------------------------------------------------------------------------
;REVISIONS:
;		08/26/2002      T. Johnson
;		Initial Creation.
;		11/29/2003      Michael Gao
;		Merged to 2.0 firmware.
;
;******************************************************************************/
;	
;/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
	.include "../feature.inc"
	
;
;*******************************************************************************/
; int TUNER_DeemphasisFIR(FIR_FILTER *)
; Implements the 15kHz de-emphasis filter for the tuner..
;
;» ADE = 10.^((1/20)*[0 0 .5 -5 -6 -17 -17 -17]);
;» FDE = (1/44100*2)*[20 400 600 3000 4000 15000 16000 44100/2];
;» BDE = remez(16,FDE, ADE);
;» freqz(BDE, 1,1000)
;» round(BDE*32767)
;
;ans =
;
;Columns 1 through 6 
;
;       -167         881         663         859        1145        1076
;
;  Columns 7 through 12 
;
;        2015        4918       11386        4918        2015        1076
;
;  Columns 13 through 17 
;
;        1145         859         663         881        -167
;
;» 

; biquad structure
length	.set	0
pdelay	.set	1
pcoeff	.set	2

	.mmregs
	
	.sect ".tuner_code"
	
	.def _TUNER_deemphasisFIR
	.if 0
CoeffSize		.set	17
DeemphasisCoeff		.word -167, 881, 663, 859, 1145, 1076
					.word 2015, 4918, 11386, 4918, 2015, 1076
					.word 1145, 859, 663, 881, -167
	.endif
CoeffSize		.set	17
DeemphasisCoeff:
	.word         394   ,      484    ,     667   ,      739    ,    1012   ,     1629
	.word        1749   ,     4436    ,    8632   ,     4436    ,    1749   ,     1629
	.word        1012   ,      739    ,     667   ,      484    ,     394	
	
	
_TUNER_deemphasisFIR:
	stlm A, AR0					; AR0 points to the structure
	pshm ST0
	pshm ST1
	ssbx OVM					; 2/26/02
	rsbx FRCT
	mvdk *AR0(pdelay), *(AR3)	; pointer to end of taps
	nop
	
	rptz A, #CoeffSize-1
		macd *AR3-, DeemphasisCoeff, A

_TUNER_FIR_LOOP:
	popm ST1
	popm ST0
 .if __far_mode
	fretd
 .else
 	retd
 .endif
	sfta A, -14					; 6dB of gain
	nop

	.end

			
;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
;*****************************************************************************/
