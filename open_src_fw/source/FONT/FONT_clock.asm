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
	
;/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
;

		.global	FONT_CTR
		.ref	nullCHAR

		.sect ".font_sect"
		.even				; long word alignment

FONT_CTR:
							; FONT_CTR Header
		.word 0x003A		; table	length
		.word 0x0000		; reserved

;FONT_CTR Font	Address	table start:

		.ulong	nullCHAR		; any customized figures can be	replaced here
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR

;Space Character
		.ulong	Space
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	ascii_30
		.ulong	ascii_31
		.ulong	ascii_32
		.ulong	ascii_33
		.ulong	ascii_34
		.ulong	ascii_35
		.ulong	ascii_36
		.ulong	ascii_37
		.ulong	ascii_38
		.ulong	ascii_39
		.ulong	ascii_3A

;Font bitmap data start:
;Space
		.include "Clock\Numbers\Space.dat"
		.include "Clock\Numbers\ascii_30_90.dat"
		.include "Clock\Numbers\ascii_31_90.dat"
		.include "Clock\Numbers\ascii_32_90.dat"
		.include "Clock\Numbers\ascii_33_90.dat"
		.include "Clock\Numbers\ascii_34_90.dat"
		.include "Clock\Numbers\ascii_35_90.dat"
		.include "Clock\Numbers\ascii_36_90.dat"
		.include "Clock\Numbers\ascii_37_90.dat"
		.include "Clock\Numbers\ascii_38_90.dat"
		.include "Clock\Numbers\ascii_39_90.dat"
		.include "Clock\Numbers\ascii_3A_90.dat"

;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
;*****************************************************************************/
