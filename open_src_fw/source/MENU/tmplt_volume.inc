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
	.sect ".tmplt_volume"


;;------------------------------------------------------------------------------
;; Function reference.
	;.ref _MENU__createGainMenu
	;.ref _MENU__gainControl
	
	.ref _MENU__createVolumeMenu
	.ref _MENU__volumeControl
	
	.ref _MENU__createMyfiChannelMenu
	.ref _MENU__myfiChannelControl
	
	.ref _MENU__createMyfiGainMenu
	.ref _MENU__myfiGainControl

;;------------------------------------------------------------------------------
;; Text defintions. 	
_text_volume:	.pstring "Volume"
					.word 	ENDL

;_text_myfiGain:		.pstring "MyFi Gain"
;					.word 	ENDL
										
;;------------------------------------------------------------------------------
;; Graphics.
_graf_speaker:	.include "../icon/icon_speaker.dat"

_graf_myfigain:	.include "../icon/icon_myfigain.dat"					
;;------------------------------------------------------------------------------
;; Templates have to be aligned on a long word boundary.  
;;
	.align 2	

;;------------------------------------------------------------------------------
	.def _TMPLT_VOLUME

_TMPLT_VOLUME:
	
	; Creating function
	.long _MENU__createVolumeMenu
	
	; Action function.
	.long _MENU__volumeControl

	; Number of fields in template. 
	.word 3, 3 

	; MENU envelope. 
	.word 15, 18, 113, 106
	
	; Volume.
	.word 6, 	8, 	80, 	20
	.word ALIGN_LEFT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_volume
	
	; Speaker Icon. 
	.word 12, 	42, 	60, 	80
	.word 0, 0
	.long _graf_speaker
	
	; Volume bar. 
	.word 58, 	5, 	88, 	75
	.word 0, 0
	.long 0

;;------------------------------------------------------------------------------
	.def _TMPLT_MYFIGAIN

_TMPLT_MYFIGAIN:
	
	; Creating function
	.long _MENU__createMyfiGainMenu
	
	; Action function.
	.long _MENU__myfiGainControl

	; Number of fields in template. 
	.word 3, 3 

	; MENU envelope. 
	.word 15, 18, 113, 106
	
	; Volume.
	.word 10, 	8, 	80, 	20
	.word ALIGN_LEFT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_gain
	
	; Gain Icon. 
	.word 12, 	42, 	60, 	80
	.word 0, 0
	.long _graf_myfigain
	
	; Volume bar. 
	.word 58, 	5, 	88, 	75
	.word 0, 0
	.long 0


;;------------------------------------------------------------------------------
	.def _TMPLT_MYFICHANNEL

_TMPLT_MYFICHANNEL:
	
	; Creating function
	.long	_MENU__createMyfiChannelMenu
	
	; Action function.
	.long _MENU__myfiChannelControl

	; Number of fields in template. 
	.word 3, 3  

	; MENU envelope. 
	.word 15, 18, 113, 106
	
	; FM.
	.word 6, 	8, 	80, 	16
	.word ALIGN_LEFT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long _text_FM
	
	; Channel.
	.word 2,		28,	93,	65
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP,FLD_TXTFLD|FONT_FM32
	.long 0
	
	; MHz
	.word 30,	72, 	93,	82
	.word ALIGN_RIGHT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP,	FLD_TXTFLD|FONT_TITLE10
	.long _text_MHz
	

;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
;*****************************************************************************/
