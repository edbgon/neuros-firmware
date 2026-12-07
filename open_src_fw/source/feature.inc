;******************************************************************************
;                 A S M   H E A D E R    M O D U L E   F I L E
;
;    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.
;
;-------------------------------------------------------------------------------
;REVISIONS:
;		09/26/2003      Michael Gao
;		Initial Creation.
;
;******************************************************************************/
;
;
;/*-- HEADER FILE INCLUDES ----------------------------------------------------*/
	.include 	std.h54	
	.include    c54.h54 
	.include    gbl.h54 
	.include    hwi.h54 
	.include    swi.h54 
	.include	prd.h54 
	.include 	tsk.h54
	.include 	sem.h54
	.include 	lck.h54

	.mmregs

;/*#############################################################################*/
;/*-- SHARED DEFINITIONS ------------------------------------------------------*/

;;
;; If 1, bootloader code will be enabled.
_BOOTLOADER			.set 0

;;
;; Compiler control for WMA support
WMA_SUPPORT     	.set 1

;;
;; Compiler control for OGG support
OGG_SUPPORT			.set 1

;;
;; Compiler control for WAV support
WAV_SUPPORT			.set 1

;;
;; bobris: FLAC support (DECODER/DECODER__flac.c)
FLAC_SUPPORT		.set 1

;;
;; Compiler control for DJ feature.
DJ_SUPPORT			.set 1

;; Compiler control for m3u feature.
M3U_SUPPORT			.set 1


;; Compiler control for self-profiler.
SP_SUPPORT			.set 0

;; Compiler control for mixer.
MIXER_SUPPORT		.set 0

;;
;; Alarm control
ALARM_SUPPORT		.set 0


;/*----------------------------------------------------------------------------*/


;*******************************************************************************
;* Font enumerations.                                                          *
;*******************************************************************************
FONT_BR17		.set 0	;	/* Band/Artist info. */
FONT_CLOCK8		.set 1	;	/* System clock. */
FONT_MAIN14		.set 2	;	/* Main menu font. */
FONT_MODE6		.set 3	;	/* Playmode font. */
FONT_TITLE10	.set 4	;	/* Music title. */
FONT_FM32		.set 5	;	/* FM numbers. */

;******************************************************************************
;* LCD field attribute bit definitions.                                       *
;******************************************************************************
ALIGN_HCUR		.set 0		;/* Use current alignment. */
ALIGN_LEFT		.set 10h	;/* Align left. */
ALIGN_RIGHT		.set 20h	;/* Align right. */
ALIGN_HCENT		.set 30h	;/* Align center. */

ALIGN_VCUR		.set 0		;/* Use current alignment. */
ALIGN_TOP		.set 40h	;/* Align top. */
ALIGN_BOTTOM	.set 80h	;/* Align bottom. */
ALIGN_VCENT		.set 0C0h	;/* Align center. */

WRAP_CUR		.set 0		;/* Use current wrap control. */
WRAP_OFF		.set 100h	;/* Wrap tured off. */
WRAP_CHAR		.set 200h	;/* Wrap on character. */
WRAP_WORD		.set 300h	;/* Wrap on word. */

FLD_PARTDSP		.set 400h	;/* Partially display character if not fit. */
FLD_CURSOR		.set 800h	;/* If clear, reset LCD cursor postion per to field's 
							;** attribute, otherwise use LCD cursor as it was
							;** and field attribute will default to top
							;** aligned in vertical direction. 
							;*/

FLD_TXTFLD		.set 8000h	;/* If set, field is in text mode. */



;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
;*****************************************************************************/
