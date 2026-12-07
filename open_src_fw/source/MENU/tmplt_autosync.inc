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
	.sect ".tmplt_autosync"

;;------------------------------------------------------------------------------
;; Function reference.
	.ref _MENU__create
	.ref _MENU__nullAction

	
;;------------------------------------------------------------------------------
;; Text defintions. 	
	.def _text_autosync
					
_text_autosync:		.pstring "SYNCHRONIZATION"
					.word		ENDL	

_text_mediaWriting: .pstring "Do not disconnect"
					.word	 	ENDL						
;;------------------------------------------------------------------------------
;; Graphics.
	
	.def _graf_icon_autosync 	
	.def _graf_icon_autosync1 
	.def _graf_icon_autosync2 
	.def _graf_icon_autosync3
	.def _graf_icon_autosync4
	.def _graf_icon_autosync5
	.def _graf_icon_autosync6
	.def _graf_icon_autosync7
	.def _graf_icon_autosync8
	.def _graf_icon_autosync9
	.def _graf_icon_autosync10
	.def _graf_icon_autosync11
	.def _graf_icon_autosync12
	.def _graf_icon_autosync13
	.def _graf_icon_autosync14
	.def _graf_icon_autosync15
	.def _graf_icon_autosync16
	.def _graf_icon_autosync17
	.def _graf_icon_autosync18
	.def _graf_icon_autosync19
	.def _graf_icon_autosync20
	.def _graf_icon_autosync21
	.def _graf_icon_autosync22
	.def _graf_icon_autosync23
	.def _graf_icon_autosync24
	.def _graf_icon_autosync25
	.def _graf_icon_autosync26
	.def _graf_icon_autosync27
	.def _graf_icon_autosync28
	.def _graf_icon_autosync29
	.def _graf_icon_autosync30
	.def _graf_icon_autosync31
	.def _graf_icon_autosync32
	.def _graf_icon_disconnectNotAllowed
	
_graf_icon_autosync:	.include "../icon/icon_sync_full.dat"
_graf_icon_autosync1:	.include "../icon/icon_sync_01.dat" 
_graf_icon_autosync2:	.include "../icon/icon_sync_02.dat"
_graf_icon_autosync3:	.include "../icon/icon_sync_03.dat"
_graf_icon_autosync4:	.include "../icon/icon_sync_04.dat"
_graf_icon_autosync5:	.include "../icon/icon_sync_05.dat"
_graf_icon_autosync6:	.include "../icon/icon_sync_06.dat"
_graf_icon_autosync7:	.include "../icon/icon_sync_07.dat"
_graf_icon_autosync8:	.include "../icon/icon_sync_08.dat"
_graf_icon_autosync9:	.include "../icon/icon_sync_09.dat"
_graf_icon_autosync10:	.include "../icon/icon_sync_10.dat"
_graf_icon_autosync11:	.include "../icon/icon_sync_11.dat"
_graf_icon_autosync12:	.include "../icon/icon_sync_12.dat"
_graf_icon_autosync13:	.include "../icon/icon_sync_13.dat"
_graf_icon_autosync14:	.include "../icon/icon_sync_14.dat"
_graf_icon_autosync15:	.include "../icon/icon_sync_15.dat"
_graf_icon_autosync16:	.include "../icon/icon_sync_16.dat"
_graf_icon_autosync17:	.include "../icon/icon_sync_17.dat"
_graf_icon_autosync18:	.include "../icon/icon_sync_18.dat"
_graf_icon_autosync19:	.include "../icon/icon_sync_19.dat"
_graf_icon_autosync20:	.include "../icon/icon_sync_20.dat"
_graf_icon_autosync21:	.include "../icon/icon_sync_21.dat"
_graf_icon_autosync22:	.include "../icon/icon_sync_22.dat"
_graf_icon_autosync23:	.include "../icon/icon_sync_23.dat"
_graf_icon_autosync24:	.include "../icon/icon_sync_24.dat"
_graf_icon_autosync25:	.include "../icon/icon_sync_25.dat"
_graf_icon_autosync26:	.include "../icon/icon_sync_26.dat"
_graf_icon_autosync27:	.include "../icon/icon_sync_27.dat"
_graf_icon_autosync28:	.include "../icon/icon_sync_28.dat"
_graf_icon_autosync29:	.include "../icon/icon_sync_29.dat"
_graf_icon_autosync30:	.include "../icon/icon_sync_30.dat"
_graf_icon_autosync31:	.include "../icon/icon_sync_31.dat"
_graf_icon_autosync32:	.include "../icon/icon_sync_32.dat"
_graf_icon_disconnectNotAllowed:	.include "../icon/icon_usb_removenotallowed.dat"
_graf_icon_connected:				.include "../icon/icon_usb_connected.dat"	

;;------------------------------------------------------------------------------
;; Templates have to be aligned on a long word boundary.  
;;
	.align 2	

;;------------------------------------------------------------------------------

	.def _TMPLT_AUTOSYNC

_TMPLT_AUTOSYNC:

	; Creating function
	.long	_MENU__create
	
	; Action function.
	.long 0

	; Number of fields in template. 
	.word 6, 2 

	; List DIM envelope. 
	.word 0, 0, 127, 113
	
	; Autosync.
	.word 0, 	0, 	127, 	12
	.word ALIGN_HCENT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 		FLD_TXTFLD|FONT_MAIN14
	.long _text_autosync
	
	; Sync Icon
	.word 35,	30, 	95,	105
	.word 0, 0
	.long _graf_icon_autosync
	
	; Media writing
	.word 0, 	100, 	127, 	112
	.word ALIGN_HCENT|ALIGN_BOTTOM|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long _text_mediaWriting
	
	; Clear media writing.
	.word 0, 	92, 	127, 	112
	.word ALIGN_HCENT|ALIGN_BOTTOM|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long 0
	
	; 'Do not disconnect' Icon
	.word 106,	92, 	127, 	112
	.word 0, 0
	.long _graf_icon_disconnectNotAllowed
	
	; Connected Icon
	.word 106,	92, 	127, 	112
	.word 0, 0
	.long _graf_icon_connected


;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
;*****************************************************************************/
