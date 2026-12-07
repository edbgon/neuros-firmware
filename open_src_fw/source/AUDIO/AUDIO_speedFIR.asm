;******************************************************************************
;                           A S M   M O D U L E   F I L E
;
;    Copyright (c) 2004 Neuros Audio LLC, All rights reserved.
;
;-------------------------------------------------------------------------------
;REVISIONS:
;		2004/03/11      M. GAO
;		Initial creation.
;
;******************************************************************************/
;	
;/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
	.include "../feature.inc"
	
	.if DJ_SUPPORT	
;
;*******************************************************************************/
; void AUDIO_speedFIR(int * pLeft, int * pRight)
; 
; 	Performs a low-pass filter with 20KHz cut-off frequency at a sampling rate of
; 	48KHz. Input channel data contains 64 samples.

;********************************************************************************	

	.sect ".decoder_code"

;UPSAMPLING .set 1 ;; set to use upsampling.
UPSAMPLING  .set 0 ;; set to use upsampling.
	
	.ref _firbufL, _firbufR
chbufL .set _firbufL
chbufR .set _firbufR

	.ref _speedL, _speedR
	.ref _tmpSample
	.ref _sampleCount
	.ref _samplePtr
	.ref _speed
 	.ref _newSpeed
	.ref _scale
	;;;.ref _scaleStep
	.ref _curScaleStep
	.ref _speedFlag

;; Speed flag bit definitions.
FLG_WAIT1ST .set  1
FLG_SKIP    .set  2

	
FRAMES			.set 1
SR 				.set 1

SAMPLE_LEN		.set 512

TAPNUM          .set 27
;NORMAL_SPEED	.set 353
NORMAL_SPEED	.set 512

	.ref _speedCoeff
speedCoeffTab:	
	.if 0 ;; cut off @ 19.944KHz (48KHz)
; 0.001135, -0.000217, -0.001643,  0.005144, -0.009821,  0.013384, -0.011963
; 0.001387,  0.020914, -0.054184,  0.093667, -0.131465,  0.158781,  
; 0.829765
; 0.158781, -0.131465,  0.093667, -0.054184,  0.020914,  0.001387
;-0.011963,  0.013384, -0.009821,  0.005144, -0.001643, -0.000217, 0.001135

	.word 37, -7, -54,  169, -322, 439, -392
	.word 45,  685, -1775,  3069, -4308, 5203
	.word 27189
	.word 5203, -4308,  3069, -1775,  685, 45
	.word -392, 439, -322,  169, -54, -7, 37
	.endif
	
	.if 0 ;; cut off @ 20.016KHz
; 0.000932,  0.000062, -0.001993,  0.005451, -0.009842,  0.012842, -0.010722
;-0.000396,  0.022756, -0.055415,  0.093704, -0.130082,  0.156252 
; 0.832904
; 0.156252, -0.130082,  0.093704, -0.055415,  0.022756, -0.000396
;-0.010722,  0.012842, -0.009842,  0.005451, -0.001993,  0.000062,  0.000932

	.word 31,  2, -65,  179, -322, 421, -351
	.word -13,  746, -1816,  3070, -4262, 5120
	.word 27292
	.word 5120, -4262,  3070, -1816,  746, -13
	.word -351, 421, -322,  179, -65, 2, 31
	.endif
	
	.if 0 ;; cut off @ 20.021KHz (88.2KHz)
	.word -19, -80, 2, 203, 86, -451, -384
	.word 791, 1103, -1144, -2796, 1411, 10207
	.word 14910
	.word 10207, 1411, -2796, -1144, 1103, 791
	.word -384, -451, 86, 203, 2, -80, -19
	.endif

	.if 0 ;; cut off @20.000KHz (64KHz)
	.word 25, -81, 48, 144, -298, 0, 667
	.word -732, -561, 2090, -1177, -3494, 9511 
	.word 20486
	.word 9511, -3494, -1177, 2090, -561, -732
	.word 667, 0, -298, 144, 48, -81, 25
	.endif
	
	.if 1 ;; cut off @20.021KHz (44.1KHz)
	.word -37, 26, -5, -51, 166, -363, 650
	.word -1023, 1457, -1915, 2347, -2703, 2937
	.word 29791
	.word 2937, -2703, 2347, -1915, 1457, -1023
	.word 650, -363, 166, -51, -5, 26, -37
	.endif
	
	.sect ".play_iprog_code"
;;
;; Function filters channel input to change playback speed.
;; input,
;; 		A:      Left channel data buffer.
;; 		(SP+0): Right channel data buffer.
;; return,
;;		1 if by-pass, else 0.
;;
;;
	.def _AUDIO_speedFIR

_AUDIO_speedFIR:
	pshm ST1
	pshm ST0

	;; By-pass if speed is set to normal.
	ld *(_speed), B
	sub #NORMAL_SPEED, B
	bc  _bypass, BEQ
	
	stlm A, AR2				; AR2 points to pL
	.if __far_mode    		; extra stack ops for XPC
		mvdk	4, *(AR3)	; AR3 points to pR
	.else        
		mvdk	3, *(AR3)	; AR3 points to pR
	.endif
	
	pshm AR1
	pshm AR6
	pshm AR7
	
 	ssbx OVM					
	ssbx FRCT

	;; Load output pointer.
	ld   #_speedL, A
	add  *(_sampleCount), A
	stlm A, AR6
	
	ld   #_speedR, A
	add  *(_sampleCount), A
	stlm A, AR7
	
	
	;; Copy samples over to working buffer.
	.if UPSAMPLING
	;; Reset pointer to buffer start.
	stm #chbufL+TAPNUM-1-1, AR4
	stm #chbufR+TAPNUM-1-1, AR5	

	stm #64-1, BRC
	rptb _copySample-1
		ld *AR4+, A
		add *AR2, A
		stl A, -1, *AR4+
		mvdd *AR2+, *AR4
	
		ld *AR5+, A
		add *AR3, A
		stl A, -1, *AR5+
		mvdd *AR3+, *AR5	
_copySample:

	.else
	;; Reset pointer to buffer start.
	stm #chbufL+TAPNUM-1, AR4
	stm #chbufR+TAPNUM-1, AR5	
	rpt #64-1
		mvdd *AR2+, *AR4+
	rpt #64-1
		mvdd *AR3+, *AR5+
	.endif

	;; Reset pointer to buffer start.
	stm #chbufL+TAPNUM-1, AR4
	stm #chbufR+TAPNUM-1, AR5	
	
	
	;; Speed process block, run through each sample.
	.if UPSAMPLING
	stm #128-1, BRC
	.else
	stm #64-1, BRC
	.endif
	rptb _endofSpeedBlock-1

	;; Is first sample ready?
	bitf *(_speedFlag), #FLG_WAIT1ST
	bc _fetch2ndSample, NTC

_fetch1stSample:
	xorm #FLG_WAIT1ST, *(_speedFlag)
	stm  #_tmpSample, AR1
	call _fetchSample
	b _contSpeedBlock

_fetch2ndSample:
	stm  #_tmpSample+2, AR1
	call _fetchSample

_generateSample:

	;; Update sample counter.
	addm #1, *(_sampleCount)

	;; Both samples are ready, do interpolation.
	ld *(_curScaleStep), A
	stlm A, T
	mpy *(_scale), A
	stl  A, -1, *(T) 
	; Now T contains multiply factor.
	
	;; Left
	stm  #_tmpSample, AR1
	ld *AR1(2), B
	sub *AR1(0), B
	mpyr *(BL), A
	sfta A, -16
	add *AR1(0), A
	stl  A, *AR6+
	
	;; Right
	ld *AR1(3), B
	sub *AR1(1), B
	mpyr *(BL), A
	sfta A, -16
	add *AR1(1), A
	stl  A, *AR7+
							
	;; Update step
	ld *(_curScaleStep), A
	;;;add *(_scaleStep), A
	add #SAMPLE_LEN, A
	stl  A, *(_curScaleStep)
	sub *(_speed), A
	bc _generateSample, ALT
	
	stl  A, *(_curScaleStep)
	;; Is step overflow?
	sub *(_speed), A
	bc _overscale, AGEQ

	;; Shift sample
	ld *AR1(2), A
	stl A, *AR1(0)
	ld *AR1(3), A
	stl A, *AR1(1)

	b _contSpeedBlock
	
_overscale:
	ld *(_curScaleStep), A
	sub *(_speed), A
	stl A, *(_curScaleStep)			
	st #FLG_WAIT1ST, *(_speedFlag)
	
_contSpeedBlock:
	nop

_endofSpeedBlock:

	;; Pack sample buffer.
	stm #chbufL, AR4
	stm #chbufR, AR5
	
	.if UPSAMPLING
	;; Reset pointer to buffer start.
	stm #chbufL+64+64, AR2
	stm #chbufR+64+64, AR3	
	rpt #TAPNUM-2
		mvdd *AR2+, *AR4+
	rpt #TAPNUM-2
		mvdd *AR3+, *AR5+
	.else
	;; Reset pointer to buffer start.
	stm #chbufL+64, AR2
	stm #chbufR+64, AR3	
	rpt #TAPNUM-2
		mvdd *AR2+, *AR4+
	rpt #TAPNUM-2
		mvdd *AR3+, *AR5+
	.endif
	
 	ld #0, A
	popm AR7
	popm AR6
	popm AR1
	popm ST0
	popm ST1	
	
 .if __far_mode
	fret
 .else
 	ret
 .endif

_bypass:
	ld #1, A
	popm ST0
	popm ST1	
	
 .if __far_mode
	fret
 .else
 	ret
 .endif


;; Fetch sample, run through FIR.
;; 	INPUTS:
;;		AR1, tempory sample buffer.
;;		AR4, left channel.
;;		AR5, right channel.
;;
_fetchSample:

	;; Preserve sample pointer.
	pshm AR4
	pshm AR5

	stm #_speedCoeff, AR2
	mvmm AR2, AR3

	rptz A, #TAPNUM-1
		mac *AR4-, *AR2+, A
	sth A, *AR1+
	rptz A, #TAPNUM-1
		mac *AR5-, *AR3+, A
	sth A, *AR1

	popm AR5
	popm AR4
	mar *AR5+
	mar *AR4+
	
	ret
			

	.sect ".decoder_code"
;;
;; Function fetches sample out of speed channel buffer.
;;
	.def _AUDIO_speedGetSample
_AUDIO_speedGetSample:

	pshm ST0
	pshm ST1

	;; By-pass if speed is set to normal.
	ld *(_speed), B
	sub #NORMAL_SPEED, B
	bc  _nopack, BEQ
	
	stlm A, AR2				; AR2 points to pL
	.if __far_mode    		; extra stack ops for XPC
		mvdk	4, *(AR3)	; AR3 points to pR
	.else        
		mvdk	3, *(AR3)	; AR3 points to pR
	.endif
	
	;stm #_speedL, AR4
	;stm #_speedR, AR5	
	ld #_speedL, A
	add *(_samplePtr), A
	stlm A, AR4
	
	ld #_speedR, A
	add *(_samplePtr), A
	stlm A, AR5
	
	rpt #64-1
		mvdd *AR4+, *AR2+
	rpt #64-1
		mvdd *AR5+, *AR3+
	
	;; Advance read pointer.
	addm #64, *(_samplePtr)
	
	;; Check to pack speed output buffer.
	ld *(_sampleCount), A
	bc _nopack0ptr, AEQ
		
	sub #64, A
	bc _nopack, AGEQ
	
	;; Pack now.
	ld *(_sampleCount), A
	
	stm #_speedL, AR2
	stm #_speedR, AR3	
	
	sub #1, A
	rpt *(AL)
		mvdd *AR4+, *AR2+
	rpt *(AL)
		mvdd *AR5+, *AR3+

_nopack0ptr:
	st #0, *(_samplePtr)

_nopack:	
	;; Reset speed here.
	ld *(_newSpeed), A
	sub *(_speed), A, B
	bc _noChange, BEQ

	;; Speed changed.
	stl A , *(_speed)	
	
	;; Reset control flag.
	st #FLG_WAIT1ST, *(_speedFlag)
	
	;; Reload interpolation parameters.
	;;;ld #SAMPLE_LEN, A
	;;;sub *(_speed), A
	;;;stl A, *(_scaleStep)
	st #0, *(_curScaleStep)
	
	;; Caclulate scale factor.
	ld #07fffh, B
	ld #-1, A
_divCont:
	sub *(_speed), B
	add #1, A
	bc _divCont, BGT	
	stl A, *(_scale)
	
_noChange:
	popm ST1
	popm ST0
	
	.if __far_mode
		fret
 	.else
 		ret
 	.endif

	.sect ".decoder_code"
;;
;; Function reloads FIR coefficients.
;;
	.def _AUDIO_speedLoadCoeff

_AUDIO_speedLoadCoeff:
	
	pshm ST0
	pshm ST1
	
	ldx		#speedCoeffTab, 16, A
	or		#speedCoeffTab, A, A
	stm     #_speedCoeff, AR2
	ld      A, B
	
	stm  #FRAMES-1, BRC
	rptb #_loadCoeffEnd-1	
		
	ld  B, A
	stm #TAPNUM, AR3
_cont:	
	reada *AR2+
	mar *AR3-
	add #SR, A
	banz _cont, *AR3
	add #1, B
		
_loadCoeffEnd:
	popm ST1
	popm ST0
	
	.if __far_mode
		fret
 	.else
 		ret
 	.endif

	;; End of .if DJ_SUPPORT
	.endif
;*****************************************************************************
	.end

;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
;*****************************************************************************/
