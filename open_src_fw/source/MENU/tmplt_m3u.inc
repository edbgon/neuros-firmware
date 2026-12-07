;******************************************************************************
;                 A S M   H E A D E R    M O D U L E   F I L E
;
;    Copyright (c) 2004 Neuros Audio LLC, All rights reserved.
;
;-------------------------------------------------------------------------------
;REVISIONS:
;		04/27/2004      Michael Gao
;		Initial Creation.
;
;******************************************************************************/
;
;
;/*-- HEADER FILE INCLUDES ----------------------------------------------------*/
	.include "../feature.inc"

	.mmregs
	.asg	"0", 		ENDL
	.asg	"0D0Ah", 	LN_FEED

;;------------------------------------------------------------------------------
;; Location definitions.
	.sect ".tmplt_player"

;;------------------------------------------------------------------------------
;; Function reference.
	
;;------------------------------------------------------------------------------
;; Text defintions. 	
	.def _text_NEUROSM3U
	.def _text_NEUROSM3U_IDX
	.def _text_NEUROSM3U_IDX_HEADER
	.def _text_NEUROS_PLAYLIST
	
	.def _text_tagTITLE
	.def _text_tagARTIST
	.def _text_tagALBUM
	.def _text_tagGENRE
	.def _text_tagSIZE
	.def _text_tagDURATION
	
	
_text_NEUROSM3U:		.string "neuros.m3u"
						.word		0
_text_NEUROSM3U_IDX:	.string "neuros.m3u.idx"
						.word		0
						
_text_NEUROS_PLAYLIST:	.pstring "#NEUROS_PLAYLIST"
						.word 		LN_FEED

_text_NEUROSM3U_IDX_HEADER:	.pstring "NEUROS"
							.word		0
							.pstring "V1.0"
							.word		0
							.word 		0

_text_tagTITLE:			.pstring "#TITLE  "
						.word 		0
_text_tagARTIST:		.pstring "#ARTIST "
						.word 		0
_text_tagALBUM:			.pstring "#ALBUM  "
						.word 		0
_text_tagGENRE:			.pstring "#GENRE  "
						.word 		0
_text_tagSIZE:			.pstring "#SIZE "
						.word 		0
_text_tagDURATION:		.pstring "#DURATION "
						.word 		0

	.def _text_qempty
_text_qempty:			.pstring "<EMPTY!>"
						.word		0

;;------------------------------------------------------------------------------	


;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
;*****************************************************************************/
