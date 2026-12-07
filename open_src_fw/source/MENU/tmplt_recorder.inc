;******************************************************************************
;                 A S M   H E A D E R    M O D U L E   F I L E
;
;    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.
;
;-------------------------------------------------------------------------------
;REVISIONS:
;		10/26/2003      Michael Gao
;		Initial Creation.
;
;******************************************************************************/
;
;
;/*-- HEADER FILE INCLUDES ----------------------------------------------------*/
	.include "../feature.inc"

	.mmregs
	.asg	"0", ENDL


;;------------------------------------------------------------------------------
;; Location definitions.
	.sect ".tmplt_recorder"

;;------------------------------------------------------------------------------
;; Function reference.
	.ref _MENU__create

	
;;------------------------------------------------------------------------------
;; Text defintions. 	
	.def _text_FM, _text_mic, _text_line
	
_text_recorder:	.pstring "RECORD"
						.word 	ENDL

_text_FM:			.pstring "FM"
						.word 	ENDL
						
_text_mic:			.pstring "MIC"
						.word 	ENDL		

_text_line:			.pstring "LINE"
						.word 	ENDL						

_text_done_recording: .pstring "Recording Finished!"
						.word 	ENDL

_text_pause_recording: .pstring "PAUSE"
						.word 	ENDL
						
_text_gain_level:	.pstring "G:6dB"
						.word	ENDL
						
_text_default_peak:	.pstring "-60dB"
						.word	ENDL					
																																
;;------------------------------------------------------------------------------
;; Graphics.
	
	.def _graf_icon_record1
	.def _graf_icon_record2
	.def _graf_icon_record3
	.def _graf_icon_record4
	
_graf_icon_record1:		.include "../icon/icon_record1.dat"
_graf_icon_record2:		.include "../icon/icon_record2.dat"
_graf_icon_record3:		.include "../icon/icon_record3.dat"
_graf_icon_record4:		.include "../icon/icon_record4.dat"
							
;;------------------------------------------------------------------------------
;; Templates have to be aligned on a long word boundary.  
;;
	.align 2	

;;------------------------------------------------------------------------------

	.def _TMPLT_RECORDER

_TMPLT_RECORDER:

	; Creating function
	.long	_MENU__create
	
	; Action function.
	.long 0

	; Total Number of fields in template. 
	.word 10
	
	; Displayed fields number on creation.
	.word 8

	; List MENU envelope. 
	.word 0, 0, 127, 113
	
	; Recorder.
	.word 0, 	0, 	127, 	12
	.word ALIGN_HCENT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_recorder
	
	; file name
	.word 0,	19,	127,	30
	.word	ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_TITLE10
	.long 0
	
	; source name
	.word 0,	60,	30,		72
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, FLD_TXTFLD|FONT_MAIN14
	.long 0
	
	; source Icon
	.word 32,	36, 86,		95			; was 110
	.word 0, 0
	.long 0
	
	; Record time
	.word 87,	60,	127,	72
	.word ALIGN_RIGHT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, FLD_TXTFLD|FONT_MAIN14
	.long 0

	; This is the peak level display value, Left
	.word 0,  103, 30, 113
	.word ALIGN_LEFT|ALIGN_VCENT|FLD_PARTDSP, FLD_TXTFLD|FONT_TITLE10
	.long _text_default_peak

	; This is the peak level display value, Right
	.word 98,  103, 127, 113
	.word ALIGN_RIGHT|ALIGN_VCENT|FLD_PARTDSP, FLD_TXTFLD|FONT_TITLE10
	.long _text_default_peak

	; This is the gain level display value
	.word 31,  103, 97, 113
	.word ALIGN_HCENT|ALIGN_VCENT|FLD_PARTDSP, FLD_TXTFLD|FONT_TITLE10
	.long _text_gain_level

	; Pause recording
	;.word 91,	94,	127,	110
	.word 91,	81,	127,	97
	.word ALIGN_RIGHT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, FLD_TXTFLD|FONT_TITLE10
	.long _text_pause_recording
	
	; Pause recording clear
	;.word 91,	94,	127,	110
	.word 91,	81,	127,	97
	.word 0,	0
	.long 0




	
	.def _TMPLT_RECORDER_DONE

_TMPLT_RECORDER_DONE:

	; Creating function
	.long	_MENU__create
	
	; Action function.
	.long 0

	; Total Number of fields in template. 
	.word 6
	
	; Displayed fields number on creation.
	.word 6 

	; List MENU envelope. 
	.word 0, 0, 127, 113
	
	; Recorder.
	.word 0, 	0, 	127, 	12
	.word ALIGN_HCENT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_recorder

	; file name
	.word 0,		19,	127,	30
	.word	ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_TITLE10
	.long 0
	
	; source name
	.word 0,		60,	30,	72
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, FLD_TXTFLD|FONT_MAIN14
	.long 0
	
	; XIM icon
	.word 115, 	0,		127,	12
	.word 0, 0
	.long _graf_icon_xim_large
	
	; Record time
	.word 87,	60,	127,	72
	.word ALIGN_RIGHT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, FLD_TXTFLD|FONT_MAIN14
	.long 0
	
	; Done recording
	.word 30,	70,	97,	112
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_WORD|FLD_PARTDSP, FLD_TXTFLD|FONT_MAIN14
	.long _text_done_recording
	

;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
;*****************************************************************************/
