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
;;
	.sect ".tmplt_hisi"

;; Define to enable HiSi auto-gain control GUI.
;;  NOTE: Whoever changes this definition shall go to UI_SF_hisi.c
;;  		 to change cENABLE_HISI_GAIN_GUI there.
asmENABLE_HISI_GAIN_GUI .set 0

;;------------------------------------------------------------------------------
;; Function reference.
	.ref _MENU__create

	
;;------------------------------------------------------------------------------
;; Text defintions. 	

_text_done_hisi: 	.pstring "HiSi Finished"
						.word 	ENDL

	.if asmENABLE_HISI_GAIN_GUI						
_text_hisi_gain:	.pstring "Gain(dB):"
						.word	ENDL
_text_hisi_level:	.pstring "Level(dB):"
						.word	ENDL

_text_hisi_leveleval: .pstring "Level Eval."
						.word	ENDL
	.endif																																
;;------------------------------------------------------------------------------
;; Graphics.
	
	.def _graf_icon_hisi1
	.def _graf_icon_hisi2
	.def _graf_icon_hisi3
	.def _graf_icon_hisi4
	.def _graf_icon_hisi5
	.def _graf_icon_hisi6
	.def _graf_icon_hisi7
	.def _graf_icon_hisi8
	.def _graf_icon_hisi9
	.def _graf_icon_hisi10
	.def _graf_icon_hisi11
	.def _graf_icon_hisi12
	
_graf_icon_hisi1:		.include "../icon/icon_hisi1.dat"
_graf_icon_hisi2:		.include "../icon/icon_hisi2.dat"
_graf_icon_hisi3:		.include "../icon/icon_hisi3.dat"
_graf_icon_hisi4:		.include "../icon/icon_hisi4.dat"
_graf_icon_hisi5:		.include "../icon/icon_hisi5.dat"
_graf_icon_hisi6:		.include "../icon/icon_hisi6.dat"
_graf_icon_hisi7:		.include "../icon/icon_hisi7.dat"
_graf_icon_hisi8:		.include "../icon/icon_hisi8.dat"
_graf_icon_hisi9:		.include "../icon/icon_hisi9.dat"
_graf_icon_hisi10:		.include "../icon/icon_hisi10.dat"
_graf_icon_hisi11:		.include "../icon/icon_hisi11.dat"
_graf_icon_hisi12:		.include "../icon/icon_hisi12.dat"

							
;;------------------------------------------------------------------------------
;; Templates have to be aligned on a long word boundary.  
;;
	.align 2	

;;------------------------------------------------------------------------------

	.def _TMPLT_HISI

_TMPLT_HISI:

	; Creating function
	.long	_MENU__create
	
	; Action function.
	.long 0

		.if asmENABLE_HISI_GAIN_GUI						
	; Total Number of fields in template. 
	.word 10
	
	; Displayed fields number on creation.
	.word 9
		.else
	; Total Number of fields in template. 
	.word 5
	
	; Displayed fields number on creation.
	.word 3
		.endif
		
	; List MENU envelope. 
	.word 0, 0, 127, 113
	
	; HISI.
	.word 0, 	0, 	127, 	12
	.word ALIGN_HCENT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_hisi
	
	; file name
	.word 0,		19,	127,	30
	.word	ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_TITLE10
	.long 0

	; source name
	.word 0,	60,	30,		72
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, FLD_TXTFLD|FONT_MAIN14
	.long 0
	
		.if asmENABLE_HISI_GAIN_GUI						
	; hisi Icon
	.word 36,	32, 	90,	90
	.word 0, 0
	.long 0
		.else
	; hisi Icon
	.word 36,	40, 	94,	110
	.word 0, 0
	.long 0
		.endif
	
	; Record time
	.word 94,	60,	126,	72
	.word ALIGN_RIGHT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, FLD_TXTFLD|FONT_MAIN14
	.long 0
		
		.if asmENABLE_HISI_GAIN_GUI						
	; HISI Level Text
	.word 0, 	92, 	45, 	102
	.word ALIGN_RIGHT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long _text_hisi_level

	; HISI Level 
	.word 47, 	92, 	70, 	102
	.word ALIGN_LEFT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long 0

	; HISI Gain Text
	.word 0, 	103, 	45, 	113
	.word ALIGN_RIGHT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long _text_hisi_gain

	; HISI Gain
	.word 47, 	103, 	70, 	113
	.word ALIGN_LEFT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long 0

	; Level Eval
	.word 64,	103,	127,	113
	.word ALIGN_RIGHT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, FLD_TXTFLD|FONT_TITLE10
	.long _text_hisi_leveleval
	
	; Level Eval Clear
	.word 64,	103,	127,	113
	.word 0,	0
	.long 0
		.endif
	

	.def _TMPLT_HISI_DONE

_TMPLT_HISI_DONE:

	; Creating function
	.long	_MENU__create
	
	; Action function.
	.long 0

	; Total Number of fields in template. 
	.word 4
	
	; Displayed fields number on creation.
	.word 4 

	; List MENU envelope. 
	.word 0, 0, 127, 113
	
	; Recorder.
	.word 0, 	0, 	127, 	12
	.word ALIGN_HCENT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_hisi

	; file name
	.word 0,		19,	127,	30
	.word	ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_TITLE10
	.long 0
	
	; XIM icon
	.word 115, 	0,		127,	12
	.word 0, 0
	.long _graf_icon_xim_large
	
	; Done HiSi
	.word 30,	70,	97,	112
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_WORD|FLD_PARTDSP, FLD_TXTFLD|FONT_MAIN14
	.long _text_done_hisi
	

;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
;*****************************************************************************/
