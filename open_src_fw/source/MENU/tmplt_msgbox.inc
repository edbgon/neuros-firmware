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
;;
;; Definition has to match that in menu.h.
MBX_BTN_NULL			.set 0
MBX_BTN_OK				.set 1
MBX_BTN_OKCANCEL		.set 2
MBX_BTN_YESNO			.set 3
MBX_BTN_NEUROSCANCELPC	.set 4
MBX_BTN_PCCANCEL		.set 5

;;------------------------------------------------------------------------------
;; Location definitions. 
;;
	.sect ".tmplt_msgbox"

;;------------------------------------------------------------------------------
;; Function reference.
	.ref _MENU__createMsgBox
	.ref _MENU__msgBoxAction

	
;;------------------------------------------------------------------------------
;; Text defintions. 	

	.def _mbx_btn_ok, _mbx_btn_cancel
	.def _mbx_btn_yes, _mbx_btn_no, _mbx_btn_pcdelete
	.def _mbx_btn_neuros
;;------------------------------------------------------------------------------	
	
_mbx_text_sysbusy: 	.pstring "System busy, please try this operation later!"
					.word ENDL	
_mbx_text_syswait:	.pstring "System busy, please wait..."
					.word ENDL					
_mbx_text_hpPlug:   .pstring "Please plug in headphones before proceeding with autoscan!"
                    .word ENDL	
_mbx_text_lowpower:	.pstring "Power low, NEUROS is shutting down!"
							.word ENDL

_mbx_text_neuros_shuttingDown: .pstring "Shutting down..."
								.word		ENDL	
_mbx_title_helptip:	.pstring "HELP TIPS"
							.word		ENDL
_mbx_title_warning: 	.pstring "WARNING"
							.word		ENDL	
_mbx_text_diskFull:	.pstring "Disk full!"
							.word		ENDL

_mbx_text_pcRequestSent: .pstring "PC library request pending sync."
							.word 	ENDL
_mbx_text_pcCompleteRequestSent: .pstring "PC request pending sync."
							.word 	ENDL							
_mbx_text_add2myMix:	.pstring "Track succesfully added to My Mix."
							.word		ENDL
_mbx_text_low_power:	 .pstring "Power low, device will be shut down in 2 seconds."
							.word		ENDL
_mbx_text_dbrecordNA: .pstring "No records available!"
							.word 	ENDL					
_mbx_text_emptyQ: 		.pstring "Play queue   empty!"
							.word 	ENDL					
_mbx_text_audioNA:	.pstring "No playable contents selected!"
							.word		ENDL
_mbx_text_restoreDefault:	.pstring "Restore all default factory settings?"
							.word		ENDL							
_mbx_text_deleteconfirm: .pstring "Delete file from? (May take a few seconds)"
							.word 	ENDL
_mbx_text_deleteOnSyncConfirm: .pstring "Delete file on next synchronization?"
                            .word   ENDL
_mbx_text_removeconfirm: .pstring "Remove track from My Mix?"
							.word 	ENDL
_mbx_text_removeQconfirm: .pstring "Remove selected track from queue?"
							.word 	ENDL
_mbx_text_removeQallconfirm: .pstring "Remove all tracks from queue?"
							.word 	ENDL

_mbx_text_songsPresetSuccess: .pstring "Songs successfully preset!"
							.word 	ENDL
_mbx_text_playlistPresetSuccess: .pstring "Playlist successfully preset!"
							.word 	ENDL
_mbx_text_artistPresetSuccess: .pstring "Artist successfully preset!"
							.word 	ENDL
_mbx_text_albumPresetSuccess: .pstring "Album successfully preset!"
							.word 	ENDL
_mbx_text_genrePresetSuccess: .pstring "Genre successfully preset!"
							.word 	ENDL
_mbx_text_recordingsPresetSuccess: .pstring "Recordings successfully preset!"
							.word 	ENDL
_mbx_text_pressPlayFirst:	.pstring "Please press play or activate your radio first."
							.word		ENDL
_mbx_text_presetNA:			.pstring "Preset can only be applied to database playback or radio."
							.word		ENDL
							
_mbx_text_cancelHisi:	.pstring "Cancel HiSi recording?"
							.word 	ENDL
_mbx_text_hisiClipDeleteConfirm: .pstring "Delete recorded HiSi clip?"
							.word 	ENDL
_mbx_text_recordedFileDeleteConfirm: .pstring "Delete recorded file?"
							.word 	ENDL

;; Diagnosis messages.
_mbx_text_formatDisk:		.pstring "Data on disk will be permanently lost, continue?"
							.word ENDL
_mbx_text_formatWait:		.pstring "Process may take several minutes, please wait..."
							.word ENDL

_mbx_text_saveFlash:		.pstring "Save flash contents to the hard drive?"
							.word		ENDL
_mbx_text_nandBakWait:		.pstring "Saving flash contents to hard drive, please wait..."
							.word 		ENDL							
_mbx_text_restoreFlash:		.pstring "Restore flash contents from HD and shut down?"
							.word		ENDL							
_mbx_text_nandRestoreWait:	.pstring "Restoring flash contents from hard drive, please wait..."
							.word 		ENDL							
_mbx_text_noFlashBackup:	.pstring "Error or backup of flash not found!"
							.word		ENDL							
_mbx_text_nandSaveFailed:	.pstring "Error or HD space is not enough! continue to erase flash?"
							.word		ENDL							

_mbx_text_hddMountFailure:	.pstring "Unable to mount hard drive, entering into diagnosis mode..."
							.word		ENDL							

_mbx_btn_ok:			.pstring "OK"
							.word		ENDL	
_mbx_btn_cancel:		.pstring "CANCEL"
							.word		ENDL
_mbx_btn_yes:			.pstring "YES"
							.word		ENDL
_mbx_btn_neuros:		.pstring "NEUROS"
							.word		ENDL	
_mbx_btn_no:			.pstring "NO"
							.word		ENDL
;_mbx_btn_pcdelete:	.pstring "PC DEL"
;							.word		ENDL	
_mbx_btn_pcdelete:	.pstring "PC"
							.word		ENDL	
										
;;------------------------------------------------------------------------------
;; Graphics.
	.def _mbx_icon_warning
	.def _mbx_icon_success
	.def _mbx_icon_helptip

_mbx_icon_helptip: .include "../icon/icon_helptip.dat"

_mbx_icon_warning: .include "../icon/icon_warning.dat"

_mbx_icon_success: .include "../icon/icon_success.dat"

;;------------------------------------------------------------------------------
;; Templates have to be aligned on a long word boundary.  
;;
	.align 2	

;;------------------------------------------------------------------------------

	.def _TMPLT_MSGBOX

_TMPLT_MSGBOX:

	; Creating function
	.long _MENU__createMsgBox
	
	; Action function.
	.long _MENU__msgBoxAction

	; Number of fields in template. 
	.word 6, 6 

	; Message box envelope. 
	.word 9, 	28, 	117, 	99
	
	; title
	.word 11,	32,		114,	42
	.word ALIGN_HCENT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, FLD_TXTFLD|FONT_TITLE10
	.long 0
	
	; icon
	.word 12, 	46,		35,		66
	.word 0, 0
	.long 0
	
	; msg text
	.word 35,	45,		114,	95
	.word ALIGN_LEFT|ALIGN_TOP|WRAP_WORD, 	FLD_TXTFLD|FONT_TITLE10
	.long 0

	; button1
	.word 79,	59,		113,	69
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF, FLD_TXTFLD|FONT_MODE6
	.long 0

	; button2
	.word 79,	72,		113,	82
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF, FLD_TXTFLD|FONT_MODE6
	.long 0
	
	; button3
	.word 79,	85,		113,	95
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF, FLD_TXTFLD|FONT_MODE6
	.long 0

;;------------------------------------------------------------------------------
_msgbx_diag_formatwait_tmplt:
; Number of fields in template. 
	.word 0, 0 
	.long _mbx_text_formatWait
		
;;------------------------------------------------------------------------------
_msgbx_nandbakwait_tmplt:
; Number of fields in template. 
	.word 0, 0 
	.long _mbx_text_nandBakWait

;;------------------------------------------------------------------------------
_msgbx_nandrestorewait_tmplt:
; Number of fields in template. 
	.word 0, 0 
	.long _mbx_text_nandRestoreWait

;;------------------------------------------------------------------------------
_msgbx_syswait_tmplt:
; Number of fields in template. 
	.word 0, 0 
	.long _mbx_text_syswait

;;------------------------------------------------------------------------------
_msgbx_shutdown_tmplt:
	;.ref _graf_icon_neuroslogo
	
; Number of fields in template. 
	.word 2, 0 

	; icon
	.word 12, 	46,		117,	80
	.word 0, 0
	.long _graf_icon_neuroslogo
	
	; text
	.word 9,	56,		117,	92
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, FLD_TXTFLD|FONT_MAIN14
	.long _mbx_text_neuros_shuttingDown	


;; NOTE:
;; if fieldNum of msgbox template is 0, driver will fill text to entire
;; msgbox envelope.

;;------------------------------------------------------------------------------
_MSGBX_HEADPHONEPLUG:
	.long 0						; title
	.long _mbx_icon_warning		; icon
	.long _mbx_text_hpPlug		; text
	.word MBX_BTN_OK			; button
	.word 200 					; auto back control

;;------------------------------------------------------------------------------
_MSGBX_DBRECORDNA:
	.long 0						; title
	.long _mbx_icon_warning		; icon
	.long _mbx_text_dbrecordNA	; text
	.word MBX_BTN_OK			; button
	.word 200 					; auto back control

;;------------------------------------------------------------------------------
_MSGBX_EMPTYQ:
	.long 0						; title
	.long _mbx_icon_warning		; icon
	.long _mbx_text_emptyQ		; text
	.word MBX_BTN_OK			; button
	.word 200 					; auto back control

;;------------------------------------------------------------------------------
_MSGBX_SYSBUSY:
	.long 0						; title
	.long _mbx_icon_warning		; icon
	.long _mbx_text_sysbusy		; text
	.word MBX_BTN_OK			; button
	.word 200 					; auto back control

;;------------------------------------------------------------------------------
_MSGBX_SYSWAIT:
	.long _msgbx_syswait_tmplt	; title
	.long 0						; icon
	.long 0						; text
	.word MBX_BTN_NULL			; button
	.word 0 					; auto back control

;;------------------------------------------------------------------------------
_MSGBX_DIAG_FORMATNAND:
_MSGBX_DIAG_FORMATHDD:
_MSGBX_DIAG_FORMATDISK:
	.long 0						; title
	.long _mbx_icon_warning		; icon
	.long _mbx_text_formatDisk	; text
	.word MBX_BTN_YESNO			; button
	.word 0 					; auto back control

;;------------------------------------------------------------------------------
_MSGBX_DIAG_FORMATWAIT
	.long _msgbx_diag_formatwait_tmplt	; title
	.long 0						; icon
	.long 0						; text
	.word MBX_BTN_NULL			; button
	.word 0 					; auto back control

;;------------------------------------------------------------------------------
_MSGBX_ASSERT
	.long _msgbx_assert_tmplt	; title
	.long 0						; icon
	.long 0						; text
	.word MBX_BTN_NULL			; button
	.word 0						; auto back control
	
;;------------------------------------------------------------------------------
_MSGBX_ASSERTHW
	.long _msgbx_asserthw_tmplt	; title
	.long 0						; icon
	.long 0						; text
	.word MBX_BTN_NULL			; button
	.word 0						; auto back control

;;------------------------------------------------------------------------------
_MSGBX_HDDMOUNTFAILURE
	.long 0						; title
	.long _mbx_icon_warning		; icon
	.long _mbx_text_hddMountFailure; text
	.word MBX_BTN_OK			; button
	.word 150					; auto back control

;;------------------------------------------------------------------------------
_MSGBX_BKPKSWAPQUERY	
	.long 0						; title
	.long _mbx_icon_warning		; icon
	.long _mbx_text_saveFlash	; text
	.word MBX_BTN_YESNO			; button
	.word 0 					; auto back control

;;------------------------------------------------------------------------------
_MSGBX_NANDRESTOREQUERY	
	.long 0						; title
	.long _mbx_icon_warning		; icon
	.long _mbx_text_restoreFlash	; text
	.word MBX_BTN_YESNO			; button
	.word 0 					; auto back control

;;------------------------------------------------------------------------------
_MSGBX_NANDBAKWAIT	
	.long _msgbx_nandbakwait_tmplt	; title
	.long 0						; icon
	.long 0						; text
	.word MBX_BTN_NULL			; button
	.word 0						; auto back control

;;------------------------------------------------------------------------------
_MSGBX_NANDRESTOREWAIT	
	.long _msgbx_nandrestorewait_tmplt	; title
	.long 0						; icon
	.long 0						; text
	.word MBX_BTN_NULL			; button
	.word 0						; auto back control

;;------------------------------------------------------------------------------
_MSGBX_NONANDBAKFILE
	.long 0						; title
	.long _mbx_icon_warning		; icon
	.long _mbx_text_noFlashBackup; text
	.word MBX_BTN_OK			; button
	.word 200 					; auto back control

;;------------------------------------------------------------------------------
_MSGBX_NANDSAVEFAILED
	.long 0						; title
	.long _mbx_icon_warning		; icon
	.long _mbx_text_nandSaveFailed	; text
	.word MBX_BTN_YESNO			; button
	.word 0 					; auto back control

;;------------------------------------------------------------------------------
_MSGBX_CANCELHISI
	.long 0						; title
	.long _mbx_icon_warning		; icon
	.long _mbx_text_cancelHisi	; text
	.word MBX_BTN_YESNO			; button
	.word 200 					; auto back control

;;------------------------------------------------------------------------------
_MSGBX_TIP_PRESET
	.long 0						; title
	.long _mbx_icon_helptip		; icon
	.long _mbx_text_pressPlayFirst	; text
	.word MBX_BTN_OK			; button
	.word 200 					; auto back control

;;------------------------------------------------------------------------------
_MSGBX_TIP_PRESETNA
	.long 0						; title
	.long _mbx_icon_helptip		; icon
	.long _mbx_text_presetNA	; text
	.word MBX_BTN_OK			; button
	.word 200 					; auto back control

;;------------------------------------------------------------------------------
_MSGBX_CONTENTSNA
	.long 0						; title
	.long _mbx_icon_warning		; icon
	.long _mbx_text_audioNA		; text
	.word MBX_BTN_OK			; button
	.word 200 					; auto back control

;;------------------------------------------------------------------------------
_MSGBX_DELETEHISICLIP
	.long 0						; title
	.long _mbx_icon_warning		; icon
	.long _mbx_text_hisiClipDeleteConfirm		; text
	.word MBX_BTN_YESNO			; button
	.word 200 					; auto back control

;;------------------------------------------------------------------------------
_MSGBX_DELETERECORDFILE
	.long 0						; title
	.long _mbx_icon_warning		; icon
	.long _mbx_text_recordedFileDeleteConfirm	; text
	.word MBX_BTN_YESNO			; button
	.word 200 					; auto back control

;;------------------------------------------------------------------------------
_MSGBX_DELETERECORD
	.long 0						; title
	.long _mbx_icon_warning		; icon
	.long _mbx_text_deleteconfirm	; text
	.word MBX_BTN_NEUROSCANCELPC; button
	.word 200 					; auto back control

;;------------------------------------------------------------------------------
_MSGBX_DELETEONSYNC
	.long 0						; title
	.long _mbx_icon_warning		; icon
	.long _mbx_text_deleteOnSyncConfirm	; text
	.word MBX_BTN_YESNO			; button
	.word 200 					; auto back control

;;------------------------------------------------------------------------------
_MSGBX_REMOVERECORD
	.long 0						; title
	.long _mbx_icon_warning		; icon
	.long _mbx_text_removeconfirm	; text
	.word MBX_BTN_YESNO			; button
	.word 200 					; auto back control

;;------------------------------------------------------------------------------
_MSGBX_REMOVEQRECORD
	.long 0						; title
	.long _mbx_icon_warning		; icon
	.long _mbx_text_removeQconfirm	; text
	.word MBX_BTN_YESNO			; button
	.word 200 					; auto back control

;;------------------------------------------------------------------------------
_MSGBX_REMOVEQALL
	.long 0						; title
	.long _mbx_icon_warning		; icon
	.long _mbx_text_removeQallconfirm	; text
	.word MBX_BTN_YESNO			; button
	.word 200 					; auto back control


;;------------------------------------------------------------------------------
_MSGBX_ADD2MYMIXDONE:
	.long 0						; title
	.long _mbx_icon_success		; icon
	.long _mbx_text_add2myMix	; text
	.word MBX_BTN_OK			; button
	.word 200 					; auto back control

;;------------------------------------------------------------------------------
_MSGBX_RESTOREDEFAULT
	.long 0						; title
	.long _mbx_icon_warning		; icon
	.long _mbx_text_restoreDefault	; text
	.word MBX_BTN_YESNO			; button
	.word 200 					; auto back control

;;------------------------------------------------------------------------------
_MSGBX_DISKFULL
	.long 0						; title
	.long _mbx_icon_warning		; icon
	.long _mbx_text_diskFull	; text
	.word MBX_BTN_OK			; button
	.word 0 					; auto back control

;;------------------------------------------------------------------------------
_MSGBX_BATTERYLOW
	.long 0						; title
	.long _mbx_icon_warning		; icon
	.long _mbx_text_lowpower	; text
	.word MBX_BTN_OK			; button
	.word 0 					; auto back control

;;------------------------------------------------------------------------------
_MSGBX_PLAYLIST_PRESETDONE
	.long 0						; title
	.long _mbx_icon_success		; icon
	.long _mbx_text_playlistPresetSuccess	; text
	.word MBX_BTN_OK			; button
	.word 200 					; auto back control

;;------------------------------------------------------------------------------
_MSGBX_ARTIST_PRESETDONE
	.long 0						; title
	.long _mbx_icon_success		; icon
	.long _mbx_text_artistPresetSuccess	; text
	.word MBX_BTN_OK			; button
	.word 200 					; auto back control

;;------------------------------------------------------------------------------
_MSGBX_ALBUM_PRESETDONE
	.long 0						; title
	.long _mbx_icon_success		; icon
	.long _mbx_text_albumPresetSuccess	; text
	.word MBX_BTN_OK			; button
	.word 200 					; auto back control

;;------------------------------------------------------------------------------
_MSGBX_GENRE_PRESETDONE
	.long 0						; title
	.long _mbx_icon_success		; icon
	.long _mbx_text_genrePresetSuccess	; text
	.word MBX_BTN_OK			; button
	.word 200 					; auto back control

;;------------------------------------------------------------------------------
_MSGBX_RECORDING_PRESETDONE
	.long 0						; title
	.long _mbx_icon_success		; icon
	.long _mbx_text_recordingsPresetSuccess	; text
	.word MBX_BTN_OK			; button
	.word 200 					; auto back control

;;------------------------------------------------------------------------------
_MSGBX_SONGS_PRESETDONE
	.long 0						; title
	.long _mbx_icon_success		; icon
	.long _mbx_text_songsPresetSuccess	; text
	.word MBX_BTN_OK			; button
	.word 200 					; auto back control
	
;;------------------------------------------------------------------------------
_MSGBX_PCREQUESTSENT
	.long 0						; title
	.long _mbx_icon_success		; icon
	.long _mbx_text_pcRequestSent; text
	.word MBX_BTN_OK			; button
	.word 200 					; auto back control

;;------------------------------------------------------------------------------
_MSGBX_SHUTDOWN:
	.long _msgbx_shutdown_tmplt	; title
	.long 0						; icon
	.long 0						; text
	.word MBX_BTN_NULL			; button
	.word 0 					; auto back control

;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
;*****************************************************************************/
