;******************************************************************************
;                 A S M   H E A D E R    M O D U L E   F I L E
;
;    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.
;
;-------------------------------------------------------------------------------
;REVISIONS:
;		11/18/2003      Michael Gao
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
	.sect ".tmplt_diagnosis"

;;------------------------------------------------------------------------------
;; Function reference.
	
;;------------------------------------------------------------------------------
;; Text defintions. 	
_text_diagnosis:	.pstring "DIAGNOSIS"
						.word	ENDL
_text_nand:			.pstring "NAND Disk"
						.word	ENDL
_text_hdd:			.pstring "Hard Drive"
						.word	ENDL
_text_exit:			.pstring "Exit"
						.word	ENDL
						
_text_hddformat:	.pstring "Format File System"
						.word ENDL

_text_hddmediaformat:	.pstring "Format Media"
						.word ENDL

_text_nandformat:	.pstring "Format NAND Disk"
						.word ENDL						

_text_nandrevive:	.pstring "Revive Bad Blocks"
						.word ENDL						

;;------------------------------------------------------------------------------
;; Icon defintions. 	
					
;;------------------------------------------------------------------------------
;; Templates have to be aligned on a long word boundary.  
;;
	.align 2	

;;------------------------------------------------------------------------------
;;------------------------------------------------------------------------------
;; Diagnosis menu value menu template.  
;;
;;------------------------------------------------------------------------------
	.def _VMENU_DIAGNOSIS

_VMENU_DIAGNOSIS:		.word 	4, 0
						.long		_text_diagnosis
						.long 		_text_nand
						.long		_text_hdd
						.long		_text_exit						

	.def _VMENU_DIAG_NAND

_VMENU_DIAG_NAND:		.word 	3, 0
						.long		_text_nand
						.long 		_text_nandformat
						.long		_text_nandrevive

	.def _VMENU_DIAG_HDD

_VMENU_DIAG_HDD:		.word 	3, 0
						.long		_text_hdd
						.long 		_text_hddformat
						.long 		_text_hddmediaformat


;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
;*****************************************************************************/
