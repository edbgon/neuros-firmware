;; bobris port fix: the *_LOAD addresses are now defined by LOAD_START() in
;; Neuros200.cmd. With TI CGT 4.2, .label inside these NOLOAD overlay sections
;; resolved to the run address, so GEN_load copied every overlay onto itself.
	.ref	_AUDIOMENU_CODE_LOAD
	.ref	_AUTOFF_CODE_LOAD
	.ref	_AUTOSCAN_CODE_LOAD
	.ref	_BACKLIGHT_CODE_LOAD
	.ref	_BKPKSWAP_CODE_LOAD
	.ref	_CONTRAST_CODE_LOAD
	.ref	_DATETIME_CODE_LOAD
	.ref	_DBMENU_CODE_LOAD
	.ref	_DBRECORDINFO_CODE_LOAD
	.ref	_DECODER_CODE_LOAD
	.ref	_DIAGNOSIS_CODE_LOAD
	.ref	_DIAG_HDD_CODE_LOAD
	.ref	_DIAG_NAND_CODE_LOAD
	.ref	_DISKDB_CODE_LOAD
	.ref	_DISKDB_CONST_LOAD
	.ref	_DJMENU_CODE_LOAD
	.ref	_ENCODERINIT_CODE_LOAD
	.ref	_ENCODER_CODE_LOAD
	.ref	_EQMENU_CODE_LOAD
	.ref	_HISIDONE_CODE_LOAD
	.ref	_HISIMENU_CODE_LOAD
	.ref	_HISI_CODE_LOAD
	.ref	_MAINMENU_CODE_LOAD
	.ref	_MP3_CODE_LOAD
	.ref	_MP3_CONST_LOAD
	.ref	_MPR_CODE_LOAD
	.ref	_MPR_CONST_LOAD
	.ref	_MSGBOX_CODE_LOAD
	.ref	_MYFICHANNEL_CODE_LOAD
	.ref	_MYFIMENU_CODE_LOAD
	.ref	_MYFI_IPROG_CODE_LOAD
	.ref	_OGG_CODE_LOAD
	.ref	_OGG_CONST_LOAD
	.ref	_FLAC_CODE_LOAD
	.ref	_PLAYQMENU_CODE_LOAD
	.ref	_PLAY_CODE_LOAD
	.ref	_PLAY_IPROG_CODE_LOAD
	.ref	_POWERUP_CODE_LOAD
	.ref	_PRESETREVIEW_CODE_LOAD
	.ref	_PROPERTIES_CODE_LOAD
	.ref	_RADIO_CODE_LOAD
	.ref	_RECORDDONE_CODE_LOAD
	.ref	_RECORD_CODE_LOAD
	.ref	_RECQUALITY_CODE_LOAD
	.ref	_REPEAT_CODE_LOAD
	.ref	_SETTINGS_CODE_LOAD
	.ref	_SHUFFLE_CODE_LOAD
	.ref	_SLEEP_CODE_LOAD
	.ref	_SMENU_CODE_LOAD
	.ref	_SYNCLOG_CODE_LOAD
	.ref	_SYNC_CODE_LOAD
	.ref	_SYNC_CONST_LOAD
	.ref	_TUNER_CODE_LOAD
	.ref	_USB_CODE_LOAD
	.ref	_USB_CONST_LOAD
	.ref	_VOLUME_CODE_LOAD
	.ref	_WAVR_CODE_LOAD
	.ref	_WAV_CODE_LOAD
	.ref	_WAV_CONST_LOAD
	.ref	_WMA_CODE_LOAD
	.ref	_WMA_CONST_LOAD
	.ref	_XIM_CODE_LOAD
;******************************************************************************
;                           A S M   M O D U L E   F I L E
;
;    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.
;
;-------------------------------------------------------------------------------
;REVISIONS:
;
;			2003/10/12		Michael Gao
;					Recreated to merge into task support.
;			2004/03/11		Michael Gao
;					Union MyFi and normal playback IPROG code.
;
;******************************************************************************/
;	
;/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
	.include "../feature.inc"
	

; This will mark the module load and run address.
;
	.sect 	".sync_mark"
	.ref		_SYNC_CODE_RUN
	.ref		_SYNC_CODE_LENGTH
	.sect 	".sync_const_mark"
	.ref		_SYNC_CONST_RUN
	.ref		_SYNC_CONST_LENGTH

	.sect 	".usb_mark"
	.ref		_USB_CODE_RUN
	.ref		_USB_CODE_LENGTH
	.sect 	".usb_const_mark"
	.ref		_USB_CONST_RUN
	.ref		_USB_CONST_LENGTH

	.sect 	".diskdb_mark"
	.ref		_DISKDB_CODE_RUN
	.ref		_DISKDB_CODE_LENGTH
	.sect 	".diskdb_const_mark"
	.ref		_DISKDB_CONST_RUN
	.ref		_DISKDB_CONST_LENGTH
	
	.sect 	".mp3_mark"
	.ref		_MP3_CODE_RUN
	.ref		_MP3_CODE_LENGTH
	.sect 	".mp3_const_mark"
	.ref		_MP3_CONST_RUN
	.ref		_MP3_CONST_LENGTH

	.sect 	".autoscan_mark"
	.ref		_AUTOSCAN_CODE_RUN
	.ref		_AUTOSCAN_CODE_LENGTH

	.sect 	".decoder_mark"
	.ref		_DECODER_CODE_RUN
	.ref		_DECODER_CODE_LENGTH

	.sect 	".play_mark"
	.ref		_PLAY_CODE_RUN
	.ref		_PLAY_CODE_LENGTH

	.sect 	".myfi_iprog_mark"
	.ref		_MYFI_IPROG_CODE_RUN
	.ref		_MYFI_IPROG_CODE_LENGTH
	
	.sect 	".play_iprog_mark"
	.ref		_PLAY_IPROG_CODE_RUN
	.ref		_PLAY_IPROG_CODE_LENGTH
	
	.sect 	".radio_mark"
	.ref		_RADIO_CODE_RUN
	.ref		_RADIO_CODE_LENGTH

	.sect 	".tuner_mark"
	.ref		_TUNER_CODE_RUN
	.ref		_TUNER_CODE_LENGTH

	.if WAV_SUPPORT
	.sect 	".wav_mark"
	.ref		_WAV_CODE_RUN
	.ref		_WAV_CODE_LENGTH
	.sect 	".wav_const_mark"
	.ref		_WAV_CONST_RUN
	.ref		_WAV_CONST_LENGTH
	.sect 	".wavr_mark"
	.ref		_WAVR_CODE_RUN
	.ref		_WAVR_CODE_LENGTH
	.endif

	.if WMA_SUPPORT
	.sect 	".wma_mark"
	.ref		_WMA_CODE_RUN
	.ref		_WMA_CODE_LENGTH
	.sect 	".wma_const_mark"
	.ref		_WMA_CONST_RUN
	.ref		_WMA_CONST_LENGTH
	.endif
	
	.if OGG_SUPPORT
	.sect 	".ogg_const_mark"
	.ref		_OGG_CONST_RUN
	.ref		_OGG_CONST_LENGTH
	.endif
	
	.sect 	".mpr_const_mark"
	.ref		_MPR_CONST_RUN
	.ref		_MPR_CONST_LENGTH

	.sect 	".mpr_mark"
	.ref		_MPR_CODE_RUN
	.ref		_MPR_CODE_LENGTH

	.if OGG_SUPPORT
	.sect 	".ogg_mark"
	.ref		_OGG_CODE_RUN
	.ref		_OGG_CODE_LENGTH
	.endif

	.if FLAC_SUPPORT
	.sect 	".flac_mark"
	.ref		_FLAC_CODE_RUN
	.ref		_FLAC_CODE_LENGTH
	.endif
	
	.sect 	".encoder_mark"
	.ref		_ENCODER_CODE_RUN
	.ref		_ENCODER_CODE_LENGTH
	
	.sect 	".encoderinit_mark"
	.ref		_ENCODERINIT_CODE_RUN
	.ref		_ENCODERINIT_CODE_LENGTH

	.sect 	".record_mark"
	.ref		_RECORD_CODE_RUN
	.ref		_RECORD_CODE_LENGTH
	
	.sect 	".recorddone_mark"
	.ref		_RECORDDONE_CODE_RUN
	.ref		_RECORDDONE_CODE_LENGTH

	.sect 	".hisi_mark"
	.ref		_HISI_CODE_RUN
	.ref		_HISI_CODE_LENGTH

	.sect 	".hisidone_mark"
	.ref		_HISIDONE_CODE_RUN
	.ref		_HISIDONE_CODE_LENGTH

	.sect 	".sleep_mark"
	.ref		_SLEEP_CODE_RUN
	.ref		_SLEEP_CODE_LENGTH

	.sect 	".volume_mark"
	.ref		_VOLUME_CODE_RUN
	.ref		_VOLUME_CODE_LENGTH

	.sect 	".myfichannel_mark"
	.ref		_MYFICHANNEL_CODE_RUN
	.ref		_MYFICHANNEL_CODE_LENGTH

	.sect 	".msgbox_mark"
	.ref		_MSGBOX_CODE_RUN
	.ref		_MSGBOX_CODE_LENGTH

	.sect 	".xim_mark"
	.ref		_XIM_CODE_RUN
	.ref		_XIM_CODE_LENGTH

	.sect 	".dbmenu_mark"
	.ref		_DBMENU_CODE_RUN
	.ref		_DBMENU_CODE_LENGTH
			
	.sect 	".powerup_mark"
	.ref		_POWERUP_CODE_RUN
	.ref		_POWERUP_CODE_LENGTH

	.sect 	".smenu_mark"
	.ref		_SMENU_CODE_RUN
	.ref		_SMENU_CODE_LENGTH


	.sect 	".autoff_mark"
	.ref		_AUTOFF_CODE_RUN
	.ref		_AUTOFF_CODE_LENGTH

	.sect 	".backlight_mark"
	.ref		_BACKLIGHT_CODE_RUN
	.ref		_BACKLIGHT_CODE_LENGTH

	.sect 	".bkpkswap_mark"
	.ref		_BKPKSWAP_CODE_RUN
	.ref		_BKPKSWAP_CODE_LENGTH

	.sect 	".contrast_mark"
	.ref		_CONTRAST_CODE_RUN
	.ref		_CONTRAST_CODE_LENGTH

	.sect 	".datetime_mark"
	.ref		_DATETIME_CODE_RUN
	.ref		_DATETIME_CODE_LENGTH

	.sect 	".dbrecordinfo_mark"
	.ref		_DBRECORDINFO_CODE_RUN
	.ref		_DBRECORDINFO_CODE_LENGTH

	.if DJ_SUPPORT
	.sect 	".djmenu_mark"
	.ref		_DJMENU_CODE_RUN
	.ref		_DJMENU_CODE_LENGTH
	.endif
	
	.if M3U_SUPPORT
	.sect 	".playqmenu_mark"
	.ref		_PLAYQMENU_CODE_RUN
	.ref		_PLAYQMENU_CODE_LENGTH
	.endif
	
	.sect 	".eqmenu_mark"
	.ref		_EQMENU_CODE_RUN
	.ref		_EQMENU_CODE_LENGTH

	.sect 	".hisimenu_mark"
	.ref		_HISIMENU_CODE_RUN
	.ref		_HISIMENU_CODE_LENGTH

	.sect 	".mainmenu_mark"
	.ref		_MAINMENU_CODE_RUN
	.ref		_MAINMENU_CODE_LENGTH

	.sect 	".myfimenu_mark"
	.ref		_MYFIMENU_CODE_RUN
	.ref		_MYFIMENU_CODE_LENGTH

	.sect 	".presetreview_mark"
	.ref		_PRESETREVIEW_CODE_RUN
	.ref		_PRESETREVIEW_CODE_LENGTH

	.sect 	".properties_mark"
	.ref		_PROPERTIES_CODE_RUN
	.ref		_PROPERTIES_CODE_LENGTH

	.sect 	".recquality_mark"
	.ref		_RECQUALITY_CODE_RUN
	.ref		_RECQUALITY_CODE_LENGTH

	.sect 	".repeat_mark"
	.ref		_REPEAT_CODE_RUN
	.ref		_REPEAT_CODE_LENGTH

	.sect 	".settings_mark"
	.ref		_SETTINGS_CODE_RUN
	.ref		_SETTINGS_CODE_LENGTH

	.sect 	".shuffle_mark"
	.ref		_SHUFFLE_CODE_RUN
	.ref		_SHUFFLE_CODE_LENGTH

	.sect 	".synclog_mark"
	.ref		_SYNCLOG_CODE_RUN
	.ref		_SYNCLOG_CODE_LENGTH

	.if SP_SUPPORT
	.sect 	".audiomenu_mark"
	.ref 		_AUDIOMENU_CODE_RUN
	.ref		_AUDIOMENU_CODE_LENGTH
	.endif
	
	.sect 	".diagnosis_mark"
	.ref		_DIAGNOSIS_CODE_RUN
	.ref		_DIAGNOSIS_CODE_LENGTH

	.sect 	".diaghdd_mark"
	.ref		_DIAG_HDD_CODE_RUN
	.ref		_DIAG_HDD_CODE_LENGTH

	.sect 	".diagnand_mark"
	.ref		_DIAG_NAND_CODE_RUN
	.ref		_DIAG_NAND_CODE_LENGTH

;~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
; Various code load/run address table.
;
	.sect		".sram0_resident"
	
	.def __LOAD_TABLE
	
__LOAD_TABLE:	

; SYNC_CODE
	.long	_SYNC_CODE_RUN
	.long	_SYNC_CODE_LOAD
	.long _SYNC_CODE_LENGTH
; SYNC_CONST
	.long	_SYNC_CONST_RUN
	.long	_SYNC_CONST_LOAD
	.long _SYNC_CONST_LENGTH

; USB_CODE
	.long	_USB_CODE_RUN
	.long	_USB_CODE_LOAD
	.long _USB_CODE_LENGTH
; USB_CONST
	.long	_USB_CONST_RUN
	.long	_USB_CONST_LOAD
	.long _USB_CONST_LENGTH

; DISKDB_CODE
	.long	_DISKDB_CODE_RUN
	.long	_DISKDB_CODE_LOAD
	.long _DISKDB_CODE_LENGTH
; DISKDB_CONST
	.long	_DISKDB_CONST_RUN
	.long	_DISKDB_CONST_LOAD
	.long _DISKDB_CONST_LENGTH

; MP3_CODE
	.long	_MP3_CODE_RUN
	.long	_MP3_CODE_LOAD
	.long _MP3_CODE_LENGTH
; MP3_CONST
	.long	_MP3_CONST_RUN
	.long	_MP3_CONST_LOAD
	.long _MP3_CONST_LENGTH
	
; PLAY_CODE
	.long	_PLAY_CODE_RUN
	.long	_PLAY_CODE_LOAD
	.long _PLAY_CODE_LENGTH

; PLAY_IPROG_CODE
	.long 	_PLAY_IPROG_CODE_RUN
	.long 	_PLAY_IPROG_CODE_LOAD
	.long _PLAY_IPROG_CODE_LENGTH

; MYFI_IPROG_CODE
	.long 	_MYFI_IPROG_CODE_RUN
	.long 	_MYFI_IPROG_CODE_LOAD
	.long _MYFI_IPROG_CODE_LENGTH

; SLEEP_CODE	
	.long	_SLEEP_CODE_RUN
	.long	_SLEEP_CODE_LOAD
	.long _SLEEP_CODE_LENGTH
	
; VOLUME_CODE,
	.long	_VOLUME_CODE_RUN
	.long	_VOLUME_CODE_LOAD
	.long _VOLUME_CODE_LENGTH

; MYFICHANNEL_CODE,
	.long	_MYFICHANNEL_CODE_RUN
	.long	_MYFICHANNEL_CODE_LOAD
	.long _MYFICHANNEL_CODE_LENGTH

; MSGBOX_CODE,
	.long	_MSGBOX_CODE_RUN
	.long	_MSGBOX_CODE_LOAD
	.long _MSGBOX_CODE_LENGTH

; XIM_CODE,	
	.long	_XIM_CODE_RUN
	.long	_XIM_CODE_LOAD
	.long _XIM_CODE_LENGTH

; DBMENU_CODE,
	.long	_DBMENU_CODE_RUN
	.long	_DBMENU_CODE_LOAD
	.long _DBMENU_CODE_LENGTH

; SMENU_CODE,
	.long	_SMENU_CODE_RUN
	.long	_SMENU_CODE_LOAD
	.long _SMENU_CODE_LENGTH

	.if SP_SUPPORT
; AUDIOMENU_CODE,
	.long 	_AUDIOMENU_CODE_RUN
	.long 	_AUDIOMENU_CODE_LOAD
	.long _AUDIOMENU_CODE_LENGTH
	.endif
	
; AUTOSCAN_CODE
	.long	_AUTOSCAN_CODE_RUN
	.long	_AUTOSCAN_CODE_LOAD
	.long _AUTOSCAN_CODE_LENGTH

; DECODER_CODE
	.long	_DECODER_CODE_RUN
	.long	_DECODER_CODE_LOAD
	.long _DECODER_CODE_LENGTH

; RADIO_CODE
	.long	_RADIO_CODE_RUN
	.long	_RADIO_CODE_LOAD
	.long _RADIO_CODE_LENGTH

; TUNER_CODE
	.long	_TUNER_CODE_RUN
	.long	_TUNER_CODE_LOAD
	.long _TUNER_CODE_LENGTH
	
	.if WAV_SUPPORT
; WAV_CODE
	.long	_WAV_CODE_RUN
	.long	_WAV_CODE_LOAD
	.long _WAV_CODE_LENGTH
; WAV_CONST
	.long	_WAV_CONST_RUN
	.long	_WAV_CONST_LOAD
	.long _WAV_CONST_LENGTH
	.endif
	
	.if WMA_SUPPORT
; WMA_CODE	
	.long	_WMA_CODE_RUN
	.long	_WMA_CODE_LOAD
	.long _WMA_CODE_LENGTH
; WMA_CONST
	.long	_WMA_CONST_RUN
	.long	_WMA_CONST_LOAD
	.long _WMA_CONST_LENGTH
	.endif
	
	.if OGG_SUPPORT
; OGG_CODE	
	.long	_OGG_CODE_RUN
	.long	_OGG_CODE_LOAD
	.long _OGG_CODE_LENGTH
; OGG_CONST
	.long	_OGG_CONST_RUN
	.long	_OGG_CONST_LOAD
	.long _OGG_CONST_LENGTH
	.endif

	.if FLAC_SUPPORT
; FLAC_CODE	(bobris)
	.long	_FLAC_CODE_RUN
	.long	_FLAC_CODE_LOAD
	.long _FLAC_CODE_LENGTH
	.endif

; ENCODER_CODE
	.long	_ENCODER_CODE_RUN
	.long	_ENCODER_CODE_LOAD
	.long _ENCODER_CODE_LENGTH

; ENCODERINIT_CODE
	.long	_ENCODERINIT_CODE_RUN
	.long	_ENCODERINIT_CODE_LOAD
	.long _ENCODERINIT_CODE_LENGTH
	
; RECORD_CODE
	.long	_RECORD_CODE_RUN
	.long	_RECORD_CODE_LOAD
	.long _RECORD_CODE_LENGTH

; RECORDDONE_CODE
	.long	_RECORDDONE_CODE_RUN
	.long	_RECORDDONE_CODE_LOAD
	.long _RECORDDONE_CODE_LENGTH

; HISI_CODE
	.long	_HISI_CODE_RUN
	.long	_HISI_CODE_LOAD
	.long _HISI_CODE_LENGTH

; HISIDONE_CODE
	.long	_HISIDONE_CODE_RUN
	.long	_HISIDONE_CODE_LOAD
	.long _HISIDONE_CODE_LENGTH

; MPR_CODE
	.long	_MPR_CODE_RUN
	.long	_MPR_CODE_LOAD
	.long _MPR_CODE_LENGTH

; MPR_CONST
	.long	_MPR_CONST_RUN
	.long	_MPR_CONST_LOAD
	.long _MPR_CONST_LENGTH
	
	.if WAV_SUPPORT
; WAVR_CODE
	.long	_WAVR_CODE_RUN
	.long	_WAVR_CODE_LOAD
	.long _WAVR_CODE_LENGTH	
	.endif

; POWERUP_CODE,
	.long	_POWERUP_CODE_RUN
	.long	_POWERUP_CODE_LOAD
	.long _POWERUP_CODE_LENGTH

; AUTOFF_CODE,
	.long	_AUTOFF_CODE_RUN
	.long	_AUTOFF_CODE_LOAD
	.long _AUTOFF_CODE_LENGTH

; BACKLIGHT_CODE,
	.long	_BACKLIGHT_CODE_RUN
	.long	_BACKLIGHT_CODE_LOAD
	.long _BACKLIGHT_CODE_LENGTH

; BKPKSWAP_CODE,
	.long	_BKPKSWAP_CODE_RUN
	.long	_BKPKSWAP_CODE_LOAD
	.long _BKPKSWAP_CODE_LENGTH

; CONTRAST_CODE,
	.long	_CONTRAST_CODE_RUN
	.long	_CONTRAST_CODE_LOAD
	.long _CONTRAST_CODE_LENGTH

; DATETIME_CODE,
	.long	_DATETIME_CODE_RUN
	.long	_DATETIME_CODE_LOAD
	.long _DATETIME_CODE_LENGTH
	
; DBRECORDINFO_CODE,
	.long	_DBRECORDINFO_CODE_RUN
	.long	_DBRECORDINFO_CODE_LOAD
	.long _DBRECORDINFO_CODE_LENGTH

	.if DJ_SUPPORT
; DJMENU_CODE,
	.long	_DJMENU_CODE_RUN
	.long	_DJMENU_CODE_LOAD
	.long _DJMENU_CODE_LENGTH
	.endif
	
	.if M3U_SUPPORT
; PLAYQMENU_CODE,
	.long	_PLAYQMENU_CODE_RUN
	.long	_PLAYQMENU_CODE_LOAD
	.long _PLAYQMENU_CODE_LENGTH
	.endif

; EQMENU_CODE,
	.long	_EQMENU_CODE_RUN
	.long	_EQMENU_CODE_LOAD
	.long _EQMENU_CODE_LENGTH

; HISIMENU_CODE,
	.long	_HISIMENU_CODE_RUN
	.long	_HISIMENU_CODE_LOAD
	.long _HISIMENU_CODE_LENGTH

; MAINMENU_CODE,
	.long	_MAINMENU_CODE_RUN
	.long	_MAINMENU_CODE_LOAD
	.long _MAINMENU_CODE_LENGTH

; MYFIMENU_CODE,
	.long	_MYFIMENU_CODE_RUN
	.long	_MYFIMENU_CODE_LOAD
	.long _MYFIMENU_CODE_LENGTH

; PRESETREVIEW_CODE,
	.long	_PRESETREVIEW_CODE_RUN
	.long	_PRESETREVIEW_CODE_LOAD
	.long _PRESETREVIEW_CODE_LENGTH

; PROPERTIES_CODE,
	.long	_PROPERTIES_CODE_RUN
	.long	_PROPERTIES_CODE_LOAD
	.long _PROPERTIES_CODE_LENGTH

; RECQUALITY_CODE,
	.long	_RECQUALITY_CODE_RUN
	.long	_RECQUALITY_CODE_LOAD
	.long _RECQUALITY_CODE_LENGTH

; REPEAT_CODE,
	.long	_REPEAT_CODE_RUN
	.long	_REPEAT_CODE_LOAD
	.long _REPEAT_CODE_LENGTH

; SETTINGS_CODE,
	.long	_SETTINGS_CODE_RUN
	.long	_SETTINGS_CODE_LOAD
	.long _SETTINGS_CODE_LENGTH

; SHUFFLE_CODE,
	.long	_SHUFFLE_CODE_RUN
	.long	_SHUFFLE_CODE_LOAD
	.long _SHUFFLE_CODE_LENGTH

; SYNCLOG_CODE,
	.long	_SYNCLOG_CODE_RUN
	.long	_SYNCLOG_CODE_LOAD
	.long _SYNCLOG_CODE_LENGTH

;;----------------------------------
; DIAGNOSIS_CODE,
	.long	_DIAGNOSIS_CODE_RUN
	.long	_DIAGNOSIS_CODE_LOAD
	.long _DIAGNOSIS_CODE_LENGTH
; DIAG_HDD_CODE
	.long	_DIAG_HDD_CODE_RUN
	.long	_DIAG_HDD_CODE_LOAD
	.long _DIAG_HDD_CODE_LENGTH
; DIAG_NAND_CODE
	.long	_DIAG_NAND_CODE_RUN
	.long	_DIAG_NAND_CODE_LOAD
	.long _DIAG_NAND_CODE_LENGTH

;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
;*****************************************************************************/
