;******************************************************************************
;                 A S M   H E A D E R    M O D U L E   F I L E
;
;    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.
;
;-------------------------------------------------------------------------------
;REVISIONS:
;		10/26/2003      Michael Gao
;		Initial Creation.
;		03/29/2004		Michael Gao
;		Added DJ XIM definition.
;******************************************************************************/
;
;
;/*-- HEADER FILE INCLUDES ----------------------------------------------------*/
	.include "../feature.inc"

;;------------------------------------------------------------------------------
;; XIM display template enumeration.
XIM_SIM_TXT	.set 0		;simple text
XIM_COM_TXT .set 100h	;composite text


;;------------------------------------------------------------------------------
;; XIM header type enumeration.
XIM_ACT_DEV		.set 0		;device completed
XIM_ACT_PC 		.set 4000h	;PC completed
XIM_ACT_INT		.set 8000h	;interactive

;;------------------------------------------------------------------------------
;; XIM device completed action ID enumeration.
XIM_DEV_POWEROFF		.set 0		;power down device
XIM_DEV_REBOOT			.set 1		;reboot unit.
XIM_DEV_FMOUT			.set 2		;turn on/off FM out.
XIM_DEV_SHUFFLE			.set 3 		;control player shuffle playmode
XIM_DEV_REPEAT			.set 4		;control player repeat mode.
XIM_DEV_EQ				.set 5		; EQ controls.
XIM_DEV_MYFIGAIN		.set 6		; MyFi gain controls.
XIM_DEV_PLAY			.set 20h	;play active file.
XIM_DEV_DELETE			.set 21h	;delete active file.
XIM_DEV_REMOVE			.set 22h	;remove active file
XIM_DEV_ADD2QUEUE		.set 23h	;add active file to playlist.
XIM_DEV_OPEN			.set 24h	;open detailed info of active file
XIM_DEV_DELETEHISICLIP	.set 25h	;delete hisi clip file.
XIM_DEV_DELETEHISIINFO	.set 26h	;delete hisi meta data.
XIM_DEV_STOP_PLAY		.set 27h	;stop current audio playback.
XIM_DEV_DJ				.set 28h	;bring up DJ control.
XIM_DEV_ADD2Q			.set 29h	;bring up add to queue control.
XIM_DEV_REMOVEALL		.set 30h	;remove all records.
XIM_DEV_DELETEALL		.set 31h	;delete all records.
XIM_DEV_MOVEUP			.set 32h	;move item up.
XIM_DEV_MOVEDOWN		.set 33h	;move item down.
XIM_DEV_BROWSEARTIST	.set 34h	;bobris: tracks by this artist.
XIM_DEV_BROWSEALBUM		.set 35h	;bobris: tracks of this album.
XIM_DEV_SONGMAP			.set 36h	;bobris: Song Map of this track.
XIM_DEV_LYRICS			.set 37h	;bobris: Lyrics of this track.
XIM_DEV_COVER			.set 38h	;bobris: Album cover of this track.

XIM_DEV_EXIT			.set 3FFFh	;exit current XIM.

;;------------------------------------------------------------------------------
;; XIM PC completed action ID enumeration.

;;------------------------------------------------------------------------------
;; XIM interactive action ID enumeration.
XIM_INT_FGET			.set 0	;get specified file from PC
XIM_INT_EMAIL2			.set 1	;Email active file to.
XIM_INT_DELETE_ONSYNC   .set 2  ;delete file upon synchronization.

;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
;*****************************************************************************/
