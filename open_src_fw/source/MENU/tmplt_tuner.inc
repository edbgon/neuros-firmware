;******************************************************************************
;                 A S M   H E A D E R    M O D U L E   F I L E
;
;    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.
;
;-------------------------------------------------------------------------------
;REVISIONS:
;		10/26/2003      Michael Gao
;		Initial Creation.
;		02/13/2004		Michael Gao
;		LinkIt text definition.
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
	.sect ".tmplt_tuner"

;;------------------------------------------------------------------------------
;; Function reference.
	.ref _MENU__create
	.ref _MENU__nullAction
	
;;------------------------------------------------------------------------------
;; Text defintions. 	
	.def _text_radio, _text_MHz
	.def _text_tunermuted
	.def _text_linkit

_text_radio:		.pstring "RADIO"
					.word 	ENDL
_text_MHz:			.pstring "MHz"
					.word 	ENDL
_text_tunermuted:	.pstring "MUTE"
					.word	ENDL

_text_neuros_autoscanDone: .pstring "MyFi has been programmed to above channel!"	
                           .word     ENDL

_text_linkit:		.pstring "LinkIt MyFi"
					.word	ENDL
					
;;------------------------------------------------------------------------------
;; Icon defintions. 	
					
	.def _graf_icon_preset	
	
_graf_icon_preset:	.include "../icon/icon_preset.dat"
				
;;------------------------------------------------------------------------------
;; Templates have to be aligned on a long word boundary.  
;;
	.align 2	

;;------------------------------------------------------------------------------
	.def _TMPLT_AUTOSCAN

_TMPLT_AUTOSCAN:

	; Creating function
	.long	_MENU__create
	
	; Action function.
	.long 0

	; Number of fields in template. 
	.word 6, 5 

	; List MENU envelope. 
	.word 0, 0, 127, 113
	
	; Auto scan.
	.word 0, 	0, 	127, 	12
	.word ALIGN_HCENT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_autoscan
	
	; Auto scan icon
	.word 36,	54, 100,	110
	.word 0, 0
	.long 0

	; FM
	.word 3,		22,	18,	32
	.word	ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP,FLD_TXTFLD|FONT_TITLE10
	.long _text_FM

	; channel 
	.word 18,	22,	102,	54
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP,FLD_TXTFLD|FONT_FM32
	.long 0
	
	; MHz
	.word 102,	44, 	124,	54
	.word ALIGN_RIGHT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP,	FLD_TXTFLD|FONT_TITLE10
	.long _text_MHz

	.word 8, 	64, 	120, 	112
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_WORD|FLD_PARTDSP,FLD_TXTFLD|FONT_MAIN14
	.long _text_neuros_autoscanDone
	
;;------------------------------------------------------------------------------	
	.def _TMPLT_RADIO

_TMPLT_RADIO:

	; Creating function
	.long	_MENU__create
	
	; Action function.
	.long 0

	; Number of fields in template. 
	.word 8, 5 

	; List MENU envelope. 
	.word 0, 0, 127, 113
	
	; Radio.
	.word 0, 	0, 	127, 	12
	.word ALIGN_HCENT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_radio
	
	; XIM icon
	.word 115, 	0,		127,	12
	.word 0, 0
	.long 0
	
	; FM
	.word 15,	35,	50,	43
	.word	ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP,	FLD_TXTFLD|FONT_TITLE10
	.long _text_FM
	
	; station 
	.word 15,	48,	96,	81
	.word ALIGN_RIGHT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP,FLD_TXTFLD|FONT_FM32
	.long 0
	
	; MHz
	.word 100,	73, 	127,	80
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP,	FLD_TXTFLD|FONT_TITLE10
	.long _text_MHz
	
	; Preset icon
	.word 54,	87,	117,	104
	.word 0, 0
	.long _graf_icon_preset
	
	; Preset text
	.word 56,	90,	114,	101
	.word ALIGN_HCENT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, FLD_TXTFLD|FONT_MAIN14
	.long 0

	; Muted text
	.word 0,	94,	30,	104
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP,	FLD_TXTFLD|FONT_MODE6
	.long _text_tunermuted


;;------------------------------------------------------------------------------	
	.def _TMPLT_LINKIT

_TMPLT_LINKIT:

	; Creating function
	.long	_MENU__create
	
	; Action function.
	.long 0

	; Number of fields in template. 
	.word 8, 5 

	; List MENU envelope. 
	.word 0, 0, 127, 113
	
	; Radio.
	.word 0, 	0, 	127, 	12
	.word ALIGN_HCENT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_linkit
	
	; XIM icon
	.word 115, 	0,		127,	12
	.word 0, 0
	.long 0
	
	; FM
	.word 15,	35,	50,	43
	.word	ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP,	FLD_TXTFLD|FONT_TITLE10
	.long _text_FM
	
	; station 
	.word 15,	48,	96,	81
	.word ALIGN_RIGHT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP,FLD_TXTFLD|FONT_FM32
	.long 0
	
	; MHz
	.word 100,	73, 	127,	80
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP,	FLD_TXTFLD|FONT_TITLE10
	.long _text_MHz
	
	; Preset icon
	.word 54,	87,	117,	104
	.word 0, 0
	.long _graf_icon_preset
	
	; Preset text
	.word 56,	90,	114,	101
	.word ALIGN_HCENT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, FLD_TXTFLD|FONT_MAIN14
	.long 0

	; Muted text
	.word 0,	94,	30,	104
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP,	FLD_TXTFLD|FONT_MODE6
	.long _text_tunermuted


;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
;*****************************************************************************/
