;******************************************************************************
;                           A S M   M O D U L E   F I L E
;
;    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.
;
;-------------------------------------------------------------------------------
;REVISIONS:
;		09/26/2003      Michael Gao
;		Initial Creation.
;
;******************************************************************************/

;/*-- HEADER FILE INCLUDES ----------------------------------------------------*/
	.include "..\feature.inc"
	
	.sect ".font_table"

;;------------------------------------------------------------------------------
	.def _FONT_TABLES

	.if _BOOTLOADER	

		;; Boot loader will only use the main font.
		.ref	FONT_Main
	.else
		.ref	FONT_Band
		.ref	FONT_CTR
		.ref	FONT_Main
		.ref	FONT_SAT
		.ref	FONT_RKBPS
		.ref	FONT_FMN
	.endif
	
	
_FONT_TABLES:
	
	.if _BOOTLOADER	

		.ulong	FONT_Main		; start	address
		.word	0x000E			; font height
		.word	0x000D			; font max width
		.word	0x0001			; default character space
		.word	0x0001			; default line space

	.else
	
		.ulong	FONT_Band		; start	address
		.word	0x0011			; font height
		.word	0x0010			; font max width
		.word	0x0001			; default character space
		.word	0x0001			; default line space
	
		.ulong	FONT_CTR		; start	address
		.word	0x0008			; font height
		.word	0x0005			; font max width
		.word	0x0001			; default character space
		.word	0x0001			; default line space
	
		.ulong	FONT_Main		; start	address
		.word	0x000E			; font height
		.word	0x000D			; font max width
		.word	0x0001			; default character space
		.word	0x0001			; default line space
	
		.ulong	FONT_RKBPS		; start	address
		.word	0x0006			; font height
		.word	0x0005			; font max width
		.word	0x0001			; default character space
		.word	0x0001			; default line space
	
		.ulong	FONT_SAT		; start	address
		.word	0x000A			; font height
		.word	0x0009			; font max width
		.word	0x0001			; default character space
		.word	0x0001			; default line space
	
		.ulong	FONT_FMN		; start	address
		.word	0x0020			; font height
		.word	0x0012			; font max width
		.word	0x0004			; default character space
		.word	0x0001			; default line space
	
	.endif	

;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
;*****************************************************************************/
