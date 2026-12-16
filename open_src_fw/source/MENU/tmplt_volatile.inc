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
;; Location definitions. Templates included here are volatile, they are 
;; subject to change at run time.
;;
	.sect ".tmplt_volatile"

;;------------------------------------------------------------------------------
;; Function reference.
	
;;------------------------------------------------------------------------------
;; Text defintions. 	

	.def _text_defaultSN
	.def _text_playQueue
	
;; This defines the default serial number.
_text_defaultSN: 	.pstring "AA000001K2"
					.word   0

_text_playQueue:	.pstring "Play Queue"
					.word 	0
					
;; Assert error code place holder.
	.def _text_assert
_text_assert: 			.pstring "0000"
						.word ENDL
_mbx_text_fatalerr:		.pstring "ERROR: 0x"
						.word ENDL
_mbx_text_bail:			.pstring "Hold PLAY button to restart..."
						.word ENDL

_mbx_text_asserthw:		.pstring "Hardware is not compatible! "
						.pstring "Please use older version firmware or"
						.pstring " do a hardware upgrade."
						.word ENDL
						
;;------------------------------------------------------------------------------
;; Icon defintions. 	
					
;;------------------------------------------------------------------------------
;; Templates have to be aligned on a long word boundary.  
;;
	.align 2	

;;------------------------------------------------------------------------------
;;------------------------------------------------------------------------------
;; Main menu value menu template.  
;;
;;------------------------------------------------------------------------------
	.def _VMENU_MAIN

; bobris: HiSi removed from the main menu (its web service no longer exists).
_VMENU_MAIN:			.word 	6+M3U_SUPPORT, 0	; bobris: + Tools
						.long		_text_myzbox
						.long 		_text_audio
						.if M3U_SUPPORT
						.long		_text_playQueue
						.endif
						.long		_text_fmradio
						.long		_text_pcaudio
						.long		_text_setup
						.long		_text_tools
						.long		_text_nowplaying

;;------------------------------------------------------------------------------
_msgbx_assert_tmplt:
	
; Number of fields in template. 
	.word 3, 0 

	; fatal error.
	.word 21,	40,		114,	55
	.word ALIGN_LEFT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, FLD_TXTFLD|FONT_MAIN14
	.long _mbx_text_fatalerr
		
	; error code
	.word 79,	40,		117,	55
	.word ALIGN_LEFT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, FLD_TXTFLD|FONT_MAIN14
	.long _text_assert

	; bail text
	.word 12,	60,		114,	92
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_WORD|FLD_PARTDSP, FLD_TXTFLD|FONT_TITLE10
	.long _mbx_text_bail

;;------------------------------------------------------------------------------
_msgbx_asserthw_tmplt:
	
; Number of fields in template. 
	.word 0, 0 
	.long _mbx_text_asserthw

;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
;*****************************************************************************/
