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
;		Added My DJ support.
;		06/29/2004		Michael Gao
;		Add2Mymix support from playback menu.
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
	.sect ".tmplt_ximtxt"

;;------------------------------------------------------------------------------
;; Function reference.
	.ref _MENU__createXIM
	.ref _MENU__XIMaction

	
;;------------------------------------------------------------------------------
;; XIM display data defintions. 	
_text_xim_stop:		.word		3
							.pstring "Stop"
							.word		ENDL
	.if DJ_SUPPORT
_text_xim_dj:		.word 		7
							.pstring "DJ Controls"
							.word		ENDL	
	.endif							

_text_xim_add2q:	.word 		7
							.pstring "Add To Queue"
							.word		ENDL	

_text_xim_add2mymix: .word   	8
							.pstring "Add To My Mix"
							.word		ENDL

_text_xim_browseartist: .word	8				; bobris
							.pstring "Browse Artist"
							.word		ENDL

_text_xim_browsealbum: .word	7				; bobris
							.pstring "Browse Album"
							.word		ENDL

_text_xim_songmap: .word	5				; bobris
							.pstring "Song Map"
							.word		ENDL

_text_xim_lyrics: .word	3				; bobris
							.pstring "Lyrics"
							.word		ENDL

_text_xim_cover: .word	3				; bobris
							.pstring "Cover"
							.word		ENDL
								
_text_xim_shuffle:	.word		5
							.pstring "Shuffle"
							.word		ENDL

_text_xim_repeat:	.word		4
							.pstring "Repeat"
							.word		ENDL

_text_xim_play:		.word		3
							.pstring	"Play"
							.word		ENDL						

_text_xim_FM_out:	.word 		7
							.pstring "NCast. Mode"
							.word		ENDL
						
_text_xim_delete:	.word   	4
							.pstring "Delete"
							.word		ENDL
												
_text_xim_remove:	.word 		4
							.pstring "Remove"
							.word		ENDL
						
_text_xim_exit:		.word 		3
							.pstring "Exit"
							.word		ENDL

_text_xim_removeall: .word		6 
							.pstring "Remove All"
							.word		ENDL

_text_xim_deleteall: .word		6
							.pstring "Delete All"
							.word 		ENDL
							
_text_xim_moveup:	.word 		5
							.pstring "Move Up"
							.word		ENDL

_text_xim_movedown:	.word		6
							.pstring "Move Down"
							.word		ENDL

;;EQ

_text_xim_eq:		.word 		6
							.pstring "Equalizer"
							.word		ENDL

;;MyFi gain

_text_xim_myfigain:	.word 		7
							.pstring "NCast. Gain"
							.word		ENDL

;;
;; Default mymix record definition.
	.def _mymixRecord
_mymixRecord:	.word 		8000h
				.pstring 	"!My Mix"
				.word 		0
				.word       '%'			;DB_RECDLMT
																																				
;;------------------------------------------------------------------------------
;; Graphics.
	
	.def _graf_icon_ximuparrow, _graf_icon_ximdownarrow
	
_graf_icon_ximuparrow:		.include "../icon/icon_ximuparrow.dat"
_graf_icon_ximdownarrow:	.include "../icon/icon_ximdownarrow.dat"
					
;;------------------------------------------------------------------------------
;; Templates have to be aligned on a long word boundary.  
;;
	.align 2	

;;------------------------------------------------------------------------------

	.def _TMPLT_XIMTXT

_TMPLT_XIMTXT:

	; Creating function
	.long	_MENU__createXIM
	
	; Action function.
	.long _MENU__XIMaction

	; Number of fields in template. 
	.word 0, 0 

	; XIM envelope. 
	.word 15, 18, 113, 106
	
;;------------------------------------------------------------------------------
;; Various XIM defintions that are fixed to the device.
;; Has to be aligned on a long word boundary.
;;
	.include "../ui/xim.inc"
;;------------------------------------------------------------------------------

	.def _XIM_PLAYER

_XIM_PLAYER:
	
	.word 0								;	reserved
	.word XIM_SIM_TXT | (12+DJ_SUPPORT)	;  dspTmplt | itemNum (bobris: +Song Map, Lyrics, Cover)
	
	; Stop play
	.word XIM_ACT_DEV | XIM_DEV_STOP_PLAY		; type | actionID
	.word 0
	.long _text_xim_stop						; pDspData
	.long 0											; pActionData
	
	; shuffle.
	.word XIM_ACT_DEV | XIM_DEV_SHUFFLE		; type | actionID
	.word 0
	.long _text_xim_shuffle						; pDspData
	.long 0											; pActionData
	
	; repeat.
	.word XIM_ACT_DEV | XIM_DEV_REPEAT		; type | actionID
	.word 0
	.long _text_xim_repeat						; pDspData
	.long 0	

	; bobris: browse the playing track's artist / album.
	.word XIM_ACT_DEV | XIM_DEV_BROWSEARTIST	; type | actionID
	.word 0
	.long _text_xim_browseartist				; pDspData
	.long 0											; pActionData

	.word XIM_ACT_DEV | XIM_DEV_BROWSEALBUM	; type | actionID
	.word 0
	.long _text_xim_browsealbum					; pDspData
	.long 0											; pActionData

	; bobris: Song Map of the playing track.
	.word XIM_ACT_DEV | XIM_DEV_SONGMAP		; type | actionID
	.word 0
	.long _text_xim_songmap						; pDspData
	.long 0											; pActionData

	; bobris: Lyrics of the playing track.
	.word XIM_ACT_DEV | XIM_DEV_LYRICS		; type | actionID
	.word 0
	.long _text_xim_lyrics						; pDspData
	.long 0											; pActionData

	; bobris: album cover of the playing track.
	.word XIM_ACT_DEV | XIM_DEV_COVER		; type | actionID
	.word 0
	.long _text_xim_cover						; pDspData
	.long 0											; pActionData

	; eq.
	.word XIM_ACT_DEV | XIM_DEV_EQ		; type | actionID
	.word 0
	.long _text_xim_eq						; pDspData
	.long 0											; pActionData
										; pActionData

	; FM out control.
	.word XIM_ACT_DEV | XIM_DEV_FMOUT		; type | actionID
	.word 0
	.long _text_xim_FM_out						; pDspData
	.long 0											; pActionData

	.if DJ_SUPPORT
	; My DJ
	.word XIM_ACT_DEV | XIM_DEV_DJ				; type | actionID
	.word 0
	.long _text_xim_dj							; pDspData
	.long 0											; pActionData
	.endif
	
	; Delete.
	.word XIM_ACT_DEV | XIM_DEV_DELETE		; type | actionID
	.word 0
	.long _text_xim_delete						; pDspData
	.long 0											; pActionData

	; Exit.
	.word XIM_ACT_DEV | XIM_DEV_EXIT			; type | actionID
	.word 0
	.long _text_xim_exit							; pDspData
	.long 0											; pActionData

;;------------------------------------------------------------------------------

	.def _XIM_PLAYER_ADD2MYMIX

_XIM_PLAYER_ADD2MYMIX:
	
	.word 0								;	reserved
	.word XIM_SIM_TXT | (13+DJ_SUPPORT)	;  dspTmplt | itemNum (bobris: +Song Map, Lyrics, Cover)
	
	; Stop play
	.word XIM_ACT_DEV | XIM_DEV_STOP_PLAY		; type | actionID
	.word 0
	.long _text_xim_stop						; pDspData
	.long 0											; pActionData
	
	; shuffle.
	.word XIM_ACT_DEV | XIM_DEV_SHUFFLE		; type | actionID
	.word 0
	.long _text_xim_shuffle						; pDspData
	.long 0											; pActionData
	
	; repeat.
	.word XIM_ACT_DEV | XIM_DEV_REPEAT		; type | actionID
	.word 0
	.long _text_xim_repeat						; pDspData
	.long 0	

	; bobris: browse the playing track's artist / album.
	.word XIM_ACT_DEV | XIM_DEV_BROWSEARTIST	; type | actionID
	.word 0
	.long _text_xim_browseartist				; pDspData
	.long 0											; pActionData

	.word XIM_ACT_DEV | XIM_DEV_BROWSEALBUM	; type | actionID
	.word 0
	.long _text_xim_browsealbum					; pDspData
	.long 0											; pActionData

	; bobris: Song Map of the playing track.
	.word XIM_ACT_DEV | XIM_DEV_SONGMAP		; type | actionID
	.word 0
	.long _text_xim_songmap						; pDspData
	.long 0											; pActionData

	; bobris: Lyrics of the playing track.
	.word XIM_ACT_DEV | XIM_DEV_LYRICS		; type | actionID
	.word 0
	.long _text_xim_lyrics						; pDspData
	.long 0											; pActionData

	; bobris: album cover of the playing track.
	.word XIM_ACT_DEV | XIM_DEV_COVER		; type | actionID
	.word 0
	.long _text_xim_cover						; pDspData
	.long 0											; pActionData

	; eq.
	.word XIM_ACT_DEV | XIM_DEV_EQ		; type | actionID
	.word 0
	.long _text_xim_eq						; pDspData
	.long 0											; pActionData
										; pActionData

	; FM out control.
	.word XIM_ACT_DEV | XIM_DEV_FMOUT		; type | actionID
	.word 0
	.long _text_xim_FM_out						; pDspData
	.long 0											; pActionData
	
	; Add to mymix.
	.word XIM_ACT_DEV | XIM_DEV_ADD2QUEUE		; type | actionID
	.word 0
	.long _text_xim_add2mymix						; pDspData
	.long 0	
	
	.if DJ_SUPPORT
	; My DJ
	.word XIM_ACT_DEV | XIM_DEV_DJ				; type | actionID
	.word 0
	.long _text_xim_dj							; pDspData
	.long 0											; pActionData
	.endif
	
	; Delete.
	.word XIM_ACT_DEV | XIM_DEV_DELETE		; type | actionID
	.word 0
	.long _text_xim_delete						; pDspData
	.long 0											; pActionData

	; Exit.
	.word XIM_ACT_DEV | XIM_DEV_EXIT			; type | actionID
	.word 0
	.long _text_xim_exit							; pDspData
	.long 0											; pActionData

;;------------------------------------------------------------------------------
	.def _XIM_PLAYERQ

_XIM_PLAYERQ:
	
	.word 0								;	reserved
	.word XIM_SIM_TXT | (13+DJ_SUPPORT)	;  dspTmplt | itemNum (bobris: +Song Map, Lyrics, Cover)
	
	; Stop play
	.word XIM_ACT_DEV | XIM_DEV_STOP_PLAY		; type | actionID
	.word 0
	.long _text_xim_stop						; pDspData
	.long 0											; pActionData
	
	; shuffle.
	.word XIM_ACT_DEV | XIM_DEV_SHUFFLE		; type | actionID
	.word 0
	.long _text_xim_shuffle						; pDspData
	.long 0											; pActionData
	
	; repeat.
	.word XIM_ACT_DEV | XIM_DEV_REPEAT		; type | actionID
	.word 0
	.long _text_xim_repeat						; pDspData
	.long 0	

	; bobris: browse the playing track's artist / album.
	.word XIM_ACT_DEV | XIM_DEV_BROWSEARTIST	; type | actionID
	.word 0
	.long _text_xim_browseartist				; pDspData
	.long 0											; pActionData

	.word XIM_ACT_DEV | XIM_DEV_BROWSEALBUM	; type | actionID
	.word 0
	.long _text_xim_browsealbum					; pDspData
	.long 0											; pActionData

	; bobris: Song Map of the playing track.
	.word XIM_ACT_DEV | XIM_DEV_SONGMAP		; type | actionID
	.word 0
	.long _text_xim_songmap						; pDspData
	.long 0											; pActionData

	; bobris: Lyrics of the playing track.
	.word XIM_ACT_DEV | XIM_DEV_LYRICS		; type | actionID
	.word 0
	.long _text_xim_lyrics						; pDspData
	.long 0											; pActionData

	; bobris: album cover of the playing track.
	.word XIM_ACT_DEV | XIM_DEV_COVER		; type | actionID
	.word 0
	.long _text_xim_cover						; pDspData
	.long 0											; pActionData

	; eq.
	.word XIM_ACT_DEV | XIM_DEV_EQ		; type | actionID
	.word 0
	.long _text_xim_eq						; pDspData
	.long 0											; pActionData
										; pActionData

	; FM out control.
	.word XIM_ACT_DEV | XIM_DEV_FMOUT		; type | actionID
	.word 0
	.long _text_xim_FM_out						; pDspData
	.long 0											; pActionData

	; Add to mymix.
	.word XIM_ACT_DEV | XIM_DEV_ADD2QUEUE		; type | actionID
	.word 0
	.long _text_xim_add2mymix						; pDspData
	.long 0		
	
	.if DJ_SUPPORT
	; My DJ
	.word XIM_ACT_DEV | XIM_DEV_DJ				; type | actionID
	.word 0
	.long _text_xim_dj							; pDspData
	.long 0											; pActionData
	.endif

	; Remove.
	.word XIM_ACT_DEV | XIM_DEV_REMOVE		; type | actionID
	.word 0
	.long _text_xim_remove						; pDspData
	.long 0											; pActionData

	; Exit.
	.word XIM_ACT_DEV | XIM_DEV_EXIT			; type | actionID
	.word 0
	.long _text_xim_exit							; pDspData
	.long 0											; pActionData

;;------------------------------------------------------------------------------
	.def _XIM_PLAYER_MYFI_ADD2MYMIX

_XIM_PLAYER_MYFI_ADD2MYMIX:
	
	.word 0								;	reserved
	.word XIM_SIM_TXT | 8			;  dspTmplt | itemNum
	
	; Stop play
	.word XIM_ACT_DEV | XIM_DEV_STOP_PLAY		; type | actionID
	.word 0
	.long _text_xim_stop						; pDspData
	.long 0											; pActionData
	
	; shuffle.
	.word XIM_ACT_DEV | XIM_DEV_SHUFFLE		; type | actionID
	.word 0
	.long _text_xim_shuffle						; pDspData
	.long 0											; pActionData
	
	; repeat.
	.word XIM_ACT_DEV | XIM_DEV_REPEAT		; type | actionID
	.word 0
	.long _text_xim_repeat						; pDspData
	.long 0	

	; myfi gain.
	.word XIM_ACT_DEV | XIM_DEV_MYFIGAIN		; type | actionID
	.word 0
	.long _text_xim_myfigain					; pDspData
	.long 0											; pActionData
										; pActionData

	; FM out control.
	.word XIM_ACT_DEV | XIM_DEV_FMOUT		; type | actionID
	.word 0
	.long _text_xim_FM_out						; pDspData
	.long 0											; pActionData

	; Add to mymix.
	.word XIM_ACT_DEV | XIM_DEV_ADD2QUEUE		; type | actionID
	.word 0
	.long _text_xim_add2mymix						; pDspData
	.long 0	
	
	; Delete.
	.word XIM_ACT_DEV | XIM_DEV_DELETE		; type | actionID
	.word 0
	.long _text_xim_delete						; pDspData
	.long 0										; pActionData
	
	; Exit.
	.word XIM_ACT_DEV | XIM_DEV_EXIT			; type | actionID
	.word 0
	.long _text_xim_exit						; pDspData
	.long 0										; pActionData

;;------------------------------------------------------------------------------
	.def _XIM_PLAYER_MYFI

_XIM_PLAYER_MYFI:
	
	.word 0								;	reserved
	.word XIM_SIM_TXT | 7			;  dspTmplt | itemNum
	
	; Stop play
	.word XIM_ACT_DEV | XIM_DEV_STOP_PLAY		; type | actionID
	.word 0
	.long _text_xim_stop						; pDspData
	.long 0											; pActionData
	
	; shuffle.
	.word XIM_ACT_DEV | XIM_DEV_SHUFFLE		; type | actionID
	.word 0
	.long _text_xim_shuffle						; pDspData
	.long 0											; pActionData
	
	; repeat.
	.word XIM_ACT_DEV | XIM_DEV_REPEAT		; type | actionID
	.word 0
	.long _text_xim_repeat						; pDspData
	.long 0	

	; myfi gain.
	.word XIM_ACT_DEV | XIM_DEV_MYFIGAIN		; type | actionID
	.word 0
	.long _text_xim_myfigain					; pDspData
	.long 0											; pActionData
										; pActionData

	; FM out control.
	.word XIM_ACT_DEV | XIM_DEV_FMOUT		; type | actionID
	.word 0
	.long _text_xim_FM_out						; pDspData
	.long 0											; pActionData

	; Delete.
	.word XIM_ACT_DEV | XIM_DEV_DELETE		; type | actionID
	.word 0
	.long _text_xim_delete						; pDspData
	.long 0										; pActionData
	
	; Exit.
	.word XIM_ACT_DEV | XIM_DEV_EXIT			; type | actionID
	.word 0
	.long _text_xim_exit						; pDspData
	.long 0										; pActionData

;;------------------------------------------------------------------------------
	.def _XIM_PLAYER_MYFIQ

_XIM_PLAYER_MYFIQ:
	
	.word 0								;	reserved
	.word XIM_SIM_TXT | 8			;  dspTmplt | itemNum
	
	; Stop play
	.word XIM_ACT_DEV | XIM_DEV_STOP_PLAY		; type | actionID
	.word 0
	.long _text_xim_stop						; pDspData
	.long 0											; pActionData
	
	; shuffle.
	.word XIM_ACT_DEV | XIM_DEV_SHUFFLE		; type | actionID
	.word 0
	.long _text_xim_shuffle						; pDspData
	.long 0											; pActionData
	
	; repeat.
	.word XIM_ACT_DEV | XIM_DEV_REPEAT		; type | actionID
	.word 0
	.long _text_xim_repeat						; pDspData
	.long 0	

	; myfi gain.
	.word XIM_ACT_DEV | XIM_DEV_MYFIGAIN		; type | actionID
	.word 0
	.long _text_xim_myfigain					; pDspData
	.long 0											; pActionData
										; pActionData

	; FM out control.
	.word XIM_ACT_DEV | XIM_DEV_FMOUT		; type | actionID
	.word 0
	.long _text_xim_FM_out						; pDspData
	.long 0											; pActionData

	; Add to mymix.
	.word XIM_ACT_DEV | XIM_DEV_ADD2QUEUE		; type | actionID
	.word 0
	.long _text_xim_add2mymix						; pDspData
	.long 0	
	
	; Remove.
	.word XIM_ACT_DEV | XIM_DEV_REMOVE		; type | actionID
	.word 0
	.long _text_xim_remove						; pDspData
	.long 0										; pActionData
	
	; Exit.
	.word XIM_ACT_DEV | XIM_DEV_EXIT			; type | actionID
	.word 0
	.long _text_xim_exit						; pDspData
	.long 0										; pActionData

;;------------------------------------------------------------------------------
	.def _XIM_RADIO

_XIM_RADIO:
	
	.word 0								;	reserved
	.word XIM_SIM_TXT | 3				;  dspTmplt | itemNum
	
	; Stop play
	.word XIM_ACT_DEV | XIM_DEV_STOP_PLAY		; type | actionID
	.word 0
	.long _text_xim_stop						; pDspData
	.long 0											; pActionData
	
	;EQ
	; eq.
	.word XIM_ACT_DEV | XIM_DEV_EQ				; type | actionID
	.word 0
	.long _text_xim_eq							; pDspData
	.long 0										; pActionData

	; Exit.
	.word XIM_ACT_DEV | XIM_DEV_EXIT			; type | actionID
	.word 0
	.long _text_xim_exit						; pDspData
	.long 0										; pActionData


;;------------------------------------------------------------------------------
	.def _XIM_RECORD_DONE
	.def _XIM_HISI_DONE

_XIM_HISI_DONE:
_XIM_RECORD_DONE:

	.word 0								;	reserved
	.word XIM_SIM_TXT | 3				;  dspTmplt | itemNum

	; Play.
	.word XIM_ACT_DEV | XIM_DEV_PLAY			; type | actionID
	.word 0
	.long _text_xim_play						; pDspData
	.long 0										; pActionData
	
	; Delete.
	.word XIM_ACT_DEV | XIM_DEV_DELETE			; type | actionID
	.word 0
	.long _text_xim_delete						; pDspData
	.long 0										; pActionData

	; Exit.
	.word XIM_ACT_DEV | XIM_DEV_EXIT			; type | actionID
	.word 0
	.long _text_xim_exit						; pDspData
	.long 0										; pActionData

	
;;------------------------------------------------------------------------------
	.if M3U_SUPPORT

	.def _XIM_PLAYQ

_XIM_PLAYQ:

	.word 0								;	reserved
	.word XIM_SIM_TXT | 6				;  dspTmplt | itemNum

	; Play.
	.word XIM_ACT_DEV | XIM_DEV_PLAY			; type | actionID
	.word 0
	.long _text_xim_play						; pDspData
	.long 0										; pActionData
	
	; Move Up
	.word XIM_ACT_DEV | XIM_DEV_MOVEUP			; type | actionID
	.word 0
	.long _text_xim_moveup						; pDspData
	.long 0										; pActionData

	; Move Down.
	.word XIM_ACT_DEV | XIM_DEV_MOVEDOWN		; type | actionID
	.word 0
	.long _text_xim_movedown					; pDspData
	.long 0										; pActionData

	; Remove.
	.word XIM_ACT_DEV | XIM_DEV_REMOVE			; type | actionID
	.word 0
	.long _text_xim_remove						; pDspData
	.long 0										; pActionData

	; Remove all.
	.word XIM_ACT_DEV | XIM_DEV_REMOVEALL		; type | actionID
	.word 0
	.long _text_xim_removeall					; pDspData
	.long 0										; pActionData
	
	; Exit
	.word XIM_ACT_DEV | XIM_DEV_EXIT			; type | actionID
	.word 0
	.long _text_xim_exit						; pDspData
	.long 0										; pActionData
	
	.endif
;;------------------------------------------------------------------------------
;; XIM item definitions.

	.def _XIM_DEF_devRemoveFromQueue
	
_XIM_DEF_devRemoveFromQueue:

	.word XIM_ACT_DEV | XIM_DEV_REMOVE		; type | actionID
	.word 0
	.long _text_xim_remove					; pDspData
	.long 0									; pActionData

	.def _XIM_DEF_devAdd2Queue
	
_XIM_DEF_devAdd2Queue:

	.word XIM_ACT_DEV | XIM_DEV_ADD2Q		; type | actionID
	.word 0
	.long _text_xim_add2q					; pDspData
	.long 0									; pActionData

;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
;*****************************************************************************/
