;******************************************************************************
;                           A S M   M O D U L E   F I L E
;
;    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.
;
;-------------------------------------------------------------------------------
;REVISIONS:
;		2002/02/18      T. Johnson
;		Initial Creation.
;		2003/12/12      Michael Gao
;		Merged into 2.0 code base.
;		2004/02/24		Michael Gao
;		Preserve ST0 on entry.
;
;******************************************************************************/
;	
;/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
	.include "../feature.inc"

;
;*******************************************************************************/
; void AUDIO_Energy(AUDIOENERGY *)
; Performs a short term energy calculation on 50.79ms of audio (35 frames of
; 64 sample audio at 44.1ksps).
; DO NOT MODIFY THIS WITHOUT MODIFYING AUDIO.INC
ste		.set	0	; shortterm energy, long
avg_ste	.set	2	; average shortterm energy, long
frame	.set	4	; number of frames for ste
ptr		.set	5	; input sample
speak	.set 	6
fpeak 	.set 	7
temp 	.set 	8
index 	.set 	9
blksz	.set 	10

	.mmregs            
	.def _AUDIO_Energy
	.def _AUDIO_Convert2dB
	.sect ".saram0_3_resident"

; THIS CODE CAN BE OPTIMIZED BUT EVERYTIME I ATTEMPT TO DO SO, CCS LOCKS UP DURING
; LOADING OF THE PROGRAM INTO MEMORY.  DON'T UNDERSTAND WHY SO I'M GOING TO MOVE ON
; AND COME BACK TO THIS LATER.

_AUDIO_Energy:
	;stlm	A, AR0			; put address of or structure in AR0
	stlm	A, AR4
	pshm	REA
	pshm	RSA
	pshm ST0		; 02/24/04 MG
	pshm ST1
	mvdk *AR4(ptr), *(AR2)		; data pointer in AR2
	mvdk *AR4(index), *(AR0)	; move index into AR0
	mvdk *AR4(blksz), *(BRC)	; load the repeat counter

	ssbx SXM
	ssbx OVM
	

	dld *AR4(ste), B

	rptb Audio_Energy_Loop - 1
 .if 0
	squr *AR2, A
	sfta A, -13
	add A, B
 .else
	squr *AR2, A
	sfta A, -13
	add A, B			; B has the energy
	
	ld *AR2, 16, A			; get sample
	abs A
	or *AR4(speak), A
	cmps A, *AR4(speak)
 .if 0
	nop
	nop	
	xc 2, NTC				; if new peak, store off fpeak as well
		sth A, *AR4(fpeak)
 .endif
	ld *AR2+0, 16, A			; get sample
	abs A
	or *AR4(fpeak), A
	cmps A, *AR4(fpeak)
   
 
 .endif
Audio_Energy_Loop:
 	dst B, *AR4(ste)
 	
	ld *AR4(frame), A
	sub #1, A
	stl A, *AR4(frame)
	
	bc Audio_EnergyExit, AGEQ
 	
 	ld *AR4(speak), 16, A
 	bc Audio_Energy_Speak0, AEQ
 	
 	sub #16, 16, A
	sub *AR4(speak), 9, A
	nop
	nop
	xc 1, ALEQ
	 ld #0, A

Audio_Energy_Speak0:	
	ld *AR4(fpeak), 16, B
	bc Audio_Energy_Fpeak0, BEQ

 	sub #128, 16, B
	sub *AR4(fpeak), 14, B
	nop
	nop
	xc 1, BLEQ
	 ld #0, B
Audio_Energy_Fpeak0:
 	sth B, *AR4(fpeak)
 	sth A, *AR4(speak)


	st #0, *AR4(ste)
	st #0, *AR4(ste+1)

	dsub *AR4(avg_ste), B
	sfta B, -3
	dadd *AR4(avg_ste), B
	dst B, *AR4(avg_ste)


	st #35, *AR4(frame)
Audio_EnergyExit:
	popm ST1	; 8/30/02
	popm ST0	; 02/24/04 MG
	popm RSA
	popm REA
 .if __far_mode
 	fretd
 .else
	retd
 .endif
	nop
	nop
	
;********************************************************************************	
ONE_DB_CONST:		.set 	29204	
_AUDIO_Convert2dB:
	; this function basically looks at SlowPeak and FastPeak to determine
	; the 20*log10 value of these peaks relative to 0x7fff (0dB).
	; it calculates the threshold real-time.  Since this is only necessary
	; to do prior to displaying the data, it only needs to be done periodically,
	; say, every 20ms or so.
	stlm	A, AR0			; put address of peak in AR0
	pshm ST0				; 02/24/04 MG
	pshm ST1
	stm #0ffffh, AR2				; this holds DB, set to -1
	ssbx FRCT
	
	ld #29195, 16, A
	
_AUDIO_Convert2dB_Loop:
	sth A, *(T)
	ld A, -16, B
	sub *AR0, B
	
 .if 0
	bcd _AUDIO_Convert2dB_Exit, BLEQ
		mar *AR2+
		nop
	bd _AUDIO_Convert2dB_Loop
		mpy #ONE_DB_CONST, A
 .endif
 	mar *AR2+
 	;bcd _AUDIO_Convert2dB_Loop, BGEQ
 	bcd _AUDIO_Convert2dB_Loop, BGT
 	 mpy #ONE_DB_CONST, A
 
 
_AUDIO_Convert2dB_Exit:
	ld *(AR2), A
	popm ST1	; 8/30/02
	popm ST0	; 02/24/04 MG
 .if __far_mode
 	fretd
 .else
	retd
 .endif
	nop					; values are positive but represent -dB values (down from peak)
	nop
;********************************************************************************	


	.end

;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
;*****************************************************************************/
