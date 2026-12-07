;******************************************************************************
;                           A S M   M O D U L E   F I L E
;
;    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.
;
;-------------------------------------------------------------------------------
;REVISIONS:
;		2002/02/19      T. Johnson
;		Initial Creation.
;		2004/03/09      Michael Gao
;		Merged into 2.0 code base.

;*******************************************************************************/
; void AUDIO_toneGen(st_AUDIO_OSCILLATOR *)
; Discrete-time tone oscillator

; Structure AUDIO_OSCILLATOR as defined by audio.h
tap1	.set	0
tap2	.set	1
coef1	.set	2
poutput	.set	3

	.def _AUDIO_toneGen
	.text
	.mmregs
_AUDIO_toneGen:
	stlm	A, AR0			; put address of AUDIOOSCILLATOR structure in AR0
	pshm	REA
	pshm	RSA
	pshm	ST1
	pshm	ST0
	stm	#63, BRC
	mvdk	*AR0(poutput), *(AR2)		; data pointer in AR2
	ssbx	FRCT            ; these are assumed to be set but since
	ssbx	OVM				; we need nops here, why not.


	; inphase oscillator
	ld *AR0(coef1), T

	rptb AUDIO_ToneGen_Loop - 1

	mpy *AR0(tap1), A
	sub *AR0(tap2), 15,A
	add #0x4000, A
 	delay *AR0(tap1)
 	sfta A, 1
 	sth A, *AR0(tap1)
	sth A, *AR2+	
AUDIO_ToneGen_Loop:
	popm ST0
	popm ST1
	popm RSA
	popm REA
 .if __far_mode
 	fret
 .else
	ret
 .endif
 
  
	.end

;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
;*****************************************************************************/
