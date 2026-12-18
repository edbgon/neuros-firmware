;******************************************************************************
;                 A S M   H E A D E R    M O D U L E   F I L E
;
;    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.
;
;-------------------------------------------------------------------------------
;REVISIONS:
;		10/26/2003      Michael Gao
;		Initial Creation.
;		01/30/2004		Michael Gao
;		Added media format and duration display support in play menu.
;		03/29/2004		Michael Gao
;		Added DJ control GUI.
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
	.sect ".tmplt_player"

;;------------------------------------------------------------------------------
;; Function reference.
	.ref _MENU__create
	.ref _MENU__nullAction
	.ref _MENU__createListMenu, 	_MENU__listMenuAction
	.ref _MENU__createPlayMenu,		_MENU__playMenuAction
	.ref _MENU__createContrastMenu, _MENU__setContrast
	.ref _MENU__createBatCalMenu, _MENU__batCalAction	; bobris
	.ref _MENU__createEqMenu, 		_MENU__setEq
	.ref _MENU__createPresetMenu
	.ref _MENU__createDateTimeMenu,	_MENU__setDateTime
	.ref _MENU__createPropertiesMenu
	.ref _MENU__createSynclogMenu
	.ref _MENU__createDbRecordInfoMenu
	
	.if  DJ_SUPPORT
	.ref _MENU__createDjMenu, _MENU__djControl	
	.endif
	
	.if  M3U_SUPPORT
	.ref _MENU__createPlayQueueMenu, _MENU__playQueueControl	
	.endif

;;------------------------------------------------------------------------------
;; Text defintions. 	
	.def _text_mem
	
	.def _text_randomCAP
	.def _text_sequentialCAP

	.def _text_null, _graf_icon_null
_graf_icon_null:	.word   0, 0, 0, 0	
_text_null:			.word	ENDL

	.def _text_unknownArtist, _text_unIdedArtist, _text_toBeIdedArtist
	.def _text_invalidDbRecord
_text_unknownArtist: .pstring "Unknown"
					.word ENDL
_text_unIdedArtist:	.pstring "Unidentified"
					.word ENDL					
_text_toBeIdedArtist: .pstring "To Be Identified"
					.word ENDL
_text_invalidDbRecord: .pstring "INVALID ENTRY!"
					.word ENDL
		
_text_recordInfo:	.pstring "FILE INFORMATION"
						.word		ENDL
			
_text_mem:			.pstring "MEM"
					.word 	ENDL	

_text_myzbox:		.pstring "NEUROS"
					.word 	ENDL						
_text_audio:		.pstring "Neuros Audio"
					.word 	ENDL
_text_fmradio:		.pstring "FM Radio"
					.word	ENDL					
_text_hisi:			.pstring "HiSi"
					.word 	ENDL
_text_pcaudio:		.pstring "PC Library"
					.word	ENDL						
_text_setup:		.pstring "Settings"
					.word 	ENDL		
_text_nowplaying:	.pstring "Now Playing"
					.word	ENDL
_text_randomCAP:	.pstring "RANDOM"
					.word 	ENDL					
_text_random:		.pstring "Random"
					.word 	ENDL
_text_sequentialCAP: .pstring "SEQUENTIAL"
					.word 	ENDL
_text_sequential: .pstring "Sequential"
					.word 	ENDL
_text_identified:	.pstring "Identified"
					.word		ENDL
_text_unidentified: .pstring "To Be Identified"
					.word		ENDL
_text_unsuccessful:	.pstring "Unsuccessful"
					.word		ENDL						
																		
_text_auto_off:	.pstring "Auto-OFF"
					.word 	ENDL
_text_backlight:	.pstring "Backlight"
					.word 	ENDL
_text_10seconds:	.pstring "10 Seconds"
					.word		ENDL
_text_30seconds:	.pstring "30 Seconds"
					.word		ENDL
_text_fmout:		.pstring "NeuroCast"
					.word 	ENDL
_text_autoscan:	.pstring "Auto Scan"
					.word		ENDL						
_text_recordQuality .pstring "Record Quality"
					.word		ENDL
_text_64kbps:		.pstring "64 KBPS MP3"
					.word		ENDL
_text_96kbps:		.pstring "96 KBPS MP3"
					.word		ENDL
_text_128kbps:		.pstring "128 KBPS MP3"
					.word		ENDL
_text_160kbps:		.pstring "160 KBPS MP3"
					.word		ENDL
    .if WAV_SUPPORT	
_text_8khz_wav:		.pstring "8 KHz WAV"
					.word		ENDL
_text_44khz_wav:	.pstring "44.1 KHz WAV"
					.word		ENDL
_text_48khz_wav:	.pstring "48 KHz WAV"
					.word		ENDL																																										
	.if $isdefed("REC_FLAC")
_text_8khz_flac:		.pstring "8 KHz FLAC"
					.word		ENDL
_text_44khz_flac:	.pstring "44.1 KHz FLAC"
					.word		ENDL
_text_48khz_flac:	.pstring "48 KHz FLAC"
					.word		ENDL
	.endif
    .endif
	
	.if ALARM_SUPPORT
_text_alarm:		.pstring "Timed Recordings"
					.word		ENDL
_text_Prog1:		.pstring "Program1"
					.word		ENDL
_text_Prog2:		.pstring "Program2"
					.word		ENDL
_text_Prog3:		.pstring "Program3"
					.word		ENDL
_text_Prog4:		.pstring "Program4"
					.word		ENDL
_text_Prog5:		.pstring "Program5"
					.word		ENDL
_text_alarmSetup: .pstring "Program"
					.word		ENDL
_text_alarmActivate: .pstring "Activate"
					.word		ENDL
_text_alarmInfo: .pstring "Program Info"
					.word		ENDL
_text_alarmTimeStart:.pstring "Time Start"
					.word		ENDL
_text_alarmTimeEnd:	.pstring "Time End"
					.word		ENDL
_text_alarmFM: 		.pstring "FM Channel"
					.word		ENDL
_text_alarmLine:	.pstring "Line In"
					.word		ENDL
_text_alarmMic:		.pstring "Microphone"
					.word		ENDL
_text_alarmSource	.pstring "Source"
					.word		ENDL
_text_alarmProgOptions	.pstring "Options"
					.word		ENDL
_text_alarmOptions: .pstring "Alarm Options"
					.word		ENDL
_text_contrRecurr:	.pstring "Recurrence"
					.word		ENDL
_text_contrPreset:	.pstring "Preset"
					.word		ENDL
_text_contrPresetnone:	.pstring "None"
					.word		ENDL
_text_contrArchive: .pstring "Archive"
					.word		ENDL
_text_contrQuality: .pstring "Quality"
					.word		ENDL
_text_alarmcontrRecurr:	.pstring "Alarm Recurrence"
					.word		ENDL
_text_contrReDaily:	.pstring "Daily"
					.word 		ENDL
_text_contrReWeek:	.pstring "Weekly"
					.word		ENDL
_text_contrReOne:	.pstring "One-time"
					.word		ENDL

_text_alarmcontrArch: .pstring "Alarm Archive"
					.word		ENDL
_text_contrArchOver: .pstring "Overwrite"
					.word		ENDL
_text_contrArchKeep: .pstring "Keep old recordings"
					.word		ENDL
_text_alarmcontrQual: .pstring "Alarm Record Quality"
					.word		ENDL

	.def _text_alarmTimeStart
	.def _text_alarmTimeEnd
	.def _text_fmradio
	.def _text_contrReDaily
	.def _text_contrReWeek
	.def _text_contrReOne
	.def _text_contrArchKeep
	.def _text_contrArchOver
	.def _text_alarmcontrQual

	.endif

	.def _text_preset01, _text_preset02, _text_preset03, _text_preset04, _text_preset05 
_text_presetMgmt:	.pstring "Presets"
					.word		ENDL
_text_preset01:	.pstring "Preset 01"
					.word		ENDL
_text_preset02:	.pstring "Preset 02"
					.word		ENDL
_text_preset03:	.pstring "Preset 03"
					.word		ENDL
_text_preset04:	.pstring "Preset 04"
					.word		ENDL
_text_preset05:	.pstring "Preset 05"
					.word		ENDL
_text_preset_idx01:	.pstring "1"
					.word		ENDL
_text_preset_idx02:	.pstring "2"
					.word		ENDL
_text_preset_idx03:	.pstring "3"
					.word		ENDL
_text_preset_idx04:	.pstring "4"
					.word		ENDL
_text_preset_idx05:	.pstring "5"
					.word		ENDL

	.def _text_invalidPreset
_text_invalidPreset:	.pstring "---"
					.word		ENDL

_text_bkpkSwap: 	.pstring "Backpack Swap"
					.word 	ENDL
_text_bkpkSwapCtls: .pstring "Controls"
					.word 	ENDL
_text_bkpkSCauto:	.pstring "Auto Detect"
					.word 	ENDL
_text_bkpkSCnever:	.pstring "Off"
					.word 	ENDL										
_text_restoreFlash: .pstring "Restore Flash"
					.word 	ENDL

_text_restoreDefault: .pstring "Restore Default"
					.word 	ENDL
_text_shuffle:		.pstring "Shuffle"
					.word		ENDL
_text_repeat:		.pstring	"Repeat"
					.word 	ENDL						
_text_repeatOne:	.pstring "Repeat One"
					.word		ENDL
_text_repeatAll:	.pstring "Repeat All"
					.word 	ENDL
_text_contrast:		.pstring "Contrast"
					.word		ENDL
_text_eq:			.pstring "Equalizer"
					.word		ENDL
_text_time:			.pstring "Date & Time"
					.word 	ENDL		
_text_synclog:		.pstring "Sync Log"
					.word		ENDL
_text_properties:	.pstring "Properties"
					.word		ENDL
_text_memFree:		.pstring "Mem. Free"
					.word		ENDL
_text_memSync:		.pstring "Mem. Sync"
					.word		ENDL					
_text_version:		.pstring "Version"
					.word		ENDL
	.if DJ_SUPPORT
	.def _text_ab
_text_myDJ:			.pstring "DJ Controls"
					.word		ENDL
_text_speed:		.pstring "Speed"
					.word		ENDL	
_text_ab:			.pstring "A/B"
					.word		ENDL
_text_setA:			.pstring "Set A"
					.word 		ENDL
_text_setB:			.pstring "Set B"
					.word 		ENDL																				
	.endif

	.include "../version.inc"
_text_SN:			.pstring "S/N"
					.word 	ENDL
_text_owner:		.pstring "User ID"
					.word	ENDL																							
_text_on			.pstring "On"
					.word 	ENDL
_text_eq0			.pstring "Off"
					.word		ENDL
_text_eq1			.pstring "Custom"
					.word 	ENDL
_text_eq2			.pstring "Rock"
					.word 	ENDL
_text_eq3			.pstring "Pop"
					.word 	ENDL
_text_eq4			.pstring "Jazz"
					.word 	ENDL
_text_eq5			.pstring "Bass Boost"
					.word 	ENDL
_text_eq6			.pstring "Classical"
					.word 	ENDL
_text_eq7			.pstring "Restore Defaults"
					.word 	ENDL						
_text_L				.pstring "L"
					.word 	ENDL						
_text_M				.pstring "M"
					.word 	ENDL
_text_H				.pstring "H"
					.word 	ENDL						
_text_positive		.pstring "+"
					.word 	ENDL						
_text_flat			.pstring "0"
					.word 	ENDL						
_text_negative		.pstring "-"
					.word 	ENDL																		

_text_off			.pstring "Off"
					.word		ENDL
_text_5min			.pstring "5 Minutes"
					.word 	ENDL
_text_10min			.pstring "10 Minutes"
					.word 	ENDL
_text_15min			.pstring "15 Minutes"
					.word 	ENDL
_text_30min			.pstring "30 Minutes"
					.word 	ENDL
_text_60min			.pstring "60 Minutes"
					.word 	ENDL

_text_mode:			.pstring "Mode"
					.word		ENDL
_text_gain:			.pstring "Gain"
					.word		ENDL
_text_fmout_mode:	.pstring "NCast. Mode"
					.word		ENDL
_text_autodetect:	.pstring "Auto Detect"
					.word 	ENDL
_text_quality:		.pstring "Quality"
					.word		ENDL
_text_fmout_quality: .pstring "NCast. Quality"
					.word		ENDL
_text_myfiGain:		.pstring "NCast. Gain"
					.word		ENDL
_text_mono:			.pstring "Mono"
					.word		ENDL
_text_stereo:		.pstring "Stereo"
					.word		ENDL				
_text_comma:		.pstring ","
					.word 	ENDL
_text_colon:		.pstring ":"
					.word		ENDL	

	.def _text_time_am, _text_time_pm
_text_time_am:		.pstring "AM"
					.word		ENDL						
_text_time_pm:		.pstring "PM"
					.word 	ENDL	
_text_pending:		.pstring "Pending"
					.word		ENDL
_text_completed:	.pstring "Completed"
					.word		ENDL
_text_failed:		.pstring "Failed"
					.word		ENDL

	.def _text_month_jan
	
_text_month_jan:	.pstring "Jan."
					.word		ENDL
_text_month_feb:	.pstring "Feb."
					.word		ENDL
_text_month_mar:	.pstring "Mar."
					.word		ENDL
_text_month_apr:	.pstring "Apr."
					.word		ENDL
_text_month_may:	.pstring "May"
					.word		ENDL
_text_month_jun:	.pstring "Jun."
					.word		ENDL
_text_month_jul:	.pstring "Jul."
					.word		ENDL
_text_month_aug:	.pstring "Aug."
					.word		ENDL
_text_month_sep:	.pstring "Sep."
					.word		ENDL
_text_month_oct:	.pstring "Oct."
					.word		ENDL
_text_month_nov:	.pstring "Nov."
					.word		ENDL
_text_month_dec:	.pstring "Dec."
					.word		ENDL

_text_zeroTime:		.pstring "0:00"
					.word 		ENDL
_text_slash:		.word 		0x2f	;.pstring "/"
					.word		ENDL					
					
_text_neurosAudio:	.pstring "Neuros Audio"
					.word		ENDL
_text_songs:		.pstring "Songs"
					.word 		ENDL
_text_playlists:	.pstring "Playlists"
					.word 		ENDL
_text_artists:		.pstring "Artists"
					.word		ENDL
_text_albums:		.pstring "Albums"
					.word 		ENDL
_text_genres:		.pstring "Genres"
					.word 		ENDL
_text_recordings:	.pstring "Recordings"
					.word 		ENDL
					
;;------------------------------------------------------------------------------
;; Icon defintions. 	
	.def _graf_icon_neuroslogo					
_graf_icon_neuroslogo: .include "../icon/icon_neuros.dat"
	
	.def _graf_icon_status1					
	.def _graf_icon_status2
;	.def _graf_icon_status3
;	.def _graf_icon_status4

_graf_icon_status1	.include "../icon/icon_status1.dat"
_graf_icon_status2	.include "../icon/icon_status2.dat"
;_graf_icon_status3	.include "../icon/icon_status3.dat"
;_graf_icon_status4	.include "../icon/icon_status4.dat"

	.def _graf_icon_dir
	.def _graf_icon_xim_small
	.def _graf_icon_xim_large

_graf_icon_dir			.include "../icon/icon_dir.dat"
_graf_icon_xim_small	.include "../icon/icon_xim_small.dat"
_graf_icon_xim_large	.include "../icon/icon_xim_large.dat"	

	.def _graf_icon_seek1
	.def _graf_icon_seek2
	.def _graf_icon_seek3
	.def _graf_icon_seek4
	.def _graf_icon_seek5
	.def _graf_icon_seek6
	.def _graf_icon_seek7
	.def _graf_icon_seek8
	.def _graf_icon_seek9
	.def _graf_icon_seek10
	.def _graf_icon_seek11
	.def _graf_icon_seek12

_graf_icon_seek1:	.include "../icon/icon_seek_01.dat"
_graf_icon_seek2:	.include "../icon/icon_seek_02.dat"
_graf_icon_seek3:	.include "../icon/icon_seek_03.dat"
_graf_icon_seek4:	.include "../icon/icon_seek_04.dat"
_graf_icon_seek5:	.include "../icon/icon_seek_05.dat"
_graf_icon_seek6:	.include "../icon/icon_seek_06.dat"
_graf_icon_seek7:	.include "../icon/icon_seek_07.dat"
_graf_icon_seek8:	.include "../icon/icon_seek_08.dat"
_graf_icon_seek9:	.include "../icon/icon_seek_09.dat"
_graf_icon_seek10:	.include "../icon/icon_seek_10.dat"
_graf_icon_seek11:	.include "../icon/icon_seek_11.dat"
_graf_icon_seek12:	.include "../icon/icon_seek_12.dat"

	.def _graf_icon_membar, _graf_icon_memindicator
_graf_icon_membar:			.include "../icon/icon_membar.dat"
_graf_icon_memindicator:	.include "../icon/icon_memindicator.dat"

	.def _graf_icon_play, _graf_icon_pause
	
_graf_icon_play:	.include "../icon/icon_play.dat"
_graf_icon_pause:	.include "../icon/icon_pause.dat"

	.def _graf_icon_repeatall, _graf_icon_repeatone, _graf_icon_repeatoff

_graf_icon_repeatall .include "../icon/icon_repeatall.dat"
_graf_icon_repeatone .include "../icon/icon_repeatone.dat"
_graf_icon_repeatoff .include "../icon/icon_repeatoff.dat"

_graf_icon_contrast  .include "../icon/icon_contrast.dat"

	.def _graf_icon_fm_preset, _graf_icon_track_preset
	.def _graf_icon_playlist_preset, _graf_icon_artist_preset
	.def _graf_icon_album_preset, _graf_icon_genre_preset
	.def _graf_icon_recording_preset

_graf_icon_fm_preset 		.include "../icon/icon_fm_preset.dat"
_graf_icon_track_preset 	.include "../icon/icon_track_preset.dat"
_graf_icon_playlist_preset 	.include "../icon/icon_playlist_preset.dat"
_graf_icon_artist_preset 	.include "../icon/icon_artist_preset.dat"
_graf_icon_album_preset		.include "../icon/icon_album_preset.dat"
_graf_icon_genre_preset 	.include "../icon/icon_genre_preset.dat"
_graf_icon_recording_preset .include "../icon/icon_recording_preset.dat"

	.def _graf_icon_batteryNull
	.def _graf_icon_batteryLevel1
	.def _graf_icon_batteryLevel2
	.def _graf_icon_batteryFull

_graf_icon_batteryNull:		.include "../icon/icon_bat_null.dat"
_graf_icon_batteryLevel1:	.include "../icon/icon_bat_level1.dat"
_graf_icon_batteryLevel2:	.include "../icon/icon_bat_level2.dat"
_graf_icon_batteryFull: 	.include "../icon/icon_bat_full.dat"


	.def _graf_icon_anim_batteryClear
	.def _graf_icon_anim_batteryNull
	.def _graf_icon_anim_batteryLevel1
	.def _graf_icon_anim_batteryLevel2
	.def _graf_icon_anim_batteryFull
	
_graf_icon_anim_batteryClear:	.include "../icon/icon_anim_bat_clear.dat"
_graf_icon_anim_batteryNull:	.include "../icon/icon_anim_bat_null.dat"
_graf_icon_anim_batteryLevel1:	.include "../icon/icon_anim_bat_level1.dat"
_graf_icon_anim_batteryLevel2:	.include "../icon/icon_anim_bat_level2.dat"
_graf_icon_anim_batteryFull: 	.include "../icon/icon_anim_bat_full.dat"

	.def _graf_icon_myfi
_graf_icon_myfi:			.include "../icon/icon_myfi.dat"

	.if DJ_SUPPORT
	.def _graf_icon_speedbar
	.def _graf_icon_speedbarptr
	.def _graf_icon_radioselect
	.def _graf_icon_radiodeselect
	.def _graf_icon_abbar
	.def _graf_icon_aptr
	.def _graf_icon_bptr
_graf_icon_speedbar:		.include "../icon/icon_speedbar.dat"
_graf_icon_speedbarptr:		.include "../icon/icon_speedbarptr.dat"
_graf_icon_radioselect:		.include "../icon/icon_radioselect.dat"
_graf_icon_radiodeselect:	.include "../icon/icon_radiodeselect.dat"
_graf_icon_abbar:			.include "../icon/icon_abbar.dat"
_graf_icon_aptr:			.include "../icon/icon_aptr.dat"
_graf_icon_bptr:			.include "../icon/icon_bptr.dat"
	.endif
	
	.sect ".tmplt_player2"
;;------------------------------------------------------------------------------
;; Default EQ parameter table.
EQ_DEFAULT	.set	15

	.def _default_eq_params

_default_eq_params:

; Custom
	.WORD EQ_DEFAULT, EQ_DEFAULT, EQ_DEFAULT, EQ_DEFAULT, EQ_DEFAULT
; Rock	
	.WORD 20, 20, 18, 18, 15 
; Pop
	.WORD 15, 15, 18, 18, 20 
; Jazz
	.WORD 15, 15, 15, 12, 12 
; Bassboost
	.WORD 20, 19, 15, 15, 15 
; Classical
	.WORD 15, 15, 15, 18, 18 

;;------------------------------------------------------------------------------
;; Templates have to be aligned on a long word boundary.  
;;
	.align 2	

;;------------------------------------------------------------------------------
	
	.def _TMPLT_PLAYER

_TMPLT_PLAYER:

	; Creating function
	.long	_MENU__createPlayMenu
	
	; Action function.
	.long 	_MENU__playMenuAction

	; Number of fields in template. 
	.if DJ_SUPPORT
	.word 17, 17 
	.else
	.word 16, 16 
	.endif

	; List MENU envelope. 
	.word 0, 0, 127, 113
	
	; Player.
	.word 0, 	0, 	127, 	12
	.word ALIGN_HCENT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 		FLD_TXTFLD|FONT_MAIN14
	.long _text_nowplaying
	
	; XIM icon
	.word 115, 	0,		127,	13
	.word 0, 0
	.long _graf_icon_xim_large
	
	; Artist
	.word 0,		20,	127,	38
	.word	ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_BR17
	.long 0
	
	; Music name
	.word 0,		38,	127,	48
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long 0
	
	; Album
	.word 0,		49,	127,	59
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long 0
	
	; Play/Pause Icon
	.word 15,	73, 	30,		85
	.word 0, 0
	.long _graf_icon_play
	
	; Remain time
	.word 30,	73,		88,		83
	.word ALIGN_RIGHT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_CLOCK8
	.long _text_zeroTime
	
	; Randam
	.word 0,	107,	60,	112
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_MODE6
	.long 0
	
	; BPS (bobris: moved up to 97-103: the NeuroCast channel field below
	; (60,104)-(100,112) is redrawn and blanked the bottom rows of the digits)
	.word 60,	97, 	127,	103
	.word ALIGN_RIGHT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_MODE6
	.long 0
		.if 1 
	; reserved for FM out channel instead
	.word 60,	104,	100,	112
	.word	ALIGN_HCENT|ALIGN_BOTTOM|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long 0
		.else	
	; Genre/playlist
	.word 60,	107,	127,	112
	.word	ALIGN_RIGHT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_MODE6
	.long 0
		.endif
	; Value bar
	.word 15,	87,	112,	92
	.word 0, 	0
	.long 0
	
	; Repeat icon
	.word	1,	96,	30, 106
	.word	0,		0
	.long	0
	
	; Genre/playlist
	.word 0,	60,	127,	70
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long 0
	
	; Format
	.word 100,	107,	127,	112
	.word ALIGN_RIGHT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, FLD_TXTFLD|FONT_MODE6
	.long 0
	
	; Duration
	.word 94,	73,	127,	83
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_CLOCK8
	.long 0
	
	; /
	.word 90,	72,	95,		82
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long _text_slash
	
	; A/B
	.if DJ_SUPPORT
	.word 100,	99,	127,	104
	.word ALIGN_RIGHT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_MODE6
	.long 0
	.endif
;;------------------------------------------------------------------------------
	.def _TMPLT_LISTMENU
	
_TMPLT_LISTMENU
	; Creating function
	.long _MENU__createListMenu
	
	; Action function.
	.long _MENU__listMenuAction

	; Number of fields in template. 
	.word 0, 0 

	; List MENU envelope. 
	.word 0, 0, 127, 113

;;------------------------------------------------------------------------------
;;------------------------------------------------------------------------------
;; bobris: Xtra Gear > Battery Cal (MENU__batCal.c).
	.align 2	; templates are long-word aligned
	.def _TMPLT_BATCAL

_TMPLT_BATCAL:
	.long	_MENU__createBatCalMenu
	.long	_MENU__batCalAction
	.word 7, 7
	.word 0, 0, 127, 113
	; Title
	.word 0, 	0, 	127, 	12
	.word ALIGN_HCENT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_batCal
	; "Player reads"
	.word 4,	26,	78,	36
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long _text_calReads
	; measured value
	.word 79,	26,	124,	36
	.word ALIGN_RIGHT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long 0
	; "Battery is"
	.word 4,	44,	78,	54
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long _text_calActual
	; value being set
	.word 79,	44,	124,	54
	.word ALIGN_RIGHT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long 0
	; hints
	.word 4,	72,	124,	82
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long 0
	.word 4,	86,	124,	96
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long _text_calHint2

;;------------------------------------------------------------------------------
;; bobris: Xtra Gear > Guitar Tuner (MENU__gtuner.c). The needle field is
;; drawn by the code, so 5 of the 6 fields are printed.
	.align 2	; templates are long-word aligned
	.def _TMPLT_GTUNER

_TMPLT_GTUNER:
	.long	_MENU__createGTunerMenu
	.long	_MENU__gtunerAction
	.word 6, 5
	.word 0, 0, 127, 113
	; Title
	.word 0, 	0, 	127, 	12
	.word ALIGN_HCENT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_gtuner
	; note
	.word 24,	20,	103,	34
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_MAIN14
	.long 0
	; frequency
	.word 4,	38,	124,	48
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long 0
	; cents
	.word 4,	51,	124,	61
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long 0
	; hint
	.word 4,	88,	124,	98
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long _gtPlay
	; needle (drawn in MENU__gtuner.c)
	.word 8,	66,	119,	80
	.word 0,	0
	.long 0

;;------------------------------------------------------------------------------
;; bobris: Now Playing > Song Map (MENU__songmap.c). In .tmplt_bobris (PFLASH3):
;; own section: the flash blocks of .tmplt_player/2 (PFLASH0/2) are full.
	.sect ".tmplt_bobris"
	.align 2
_text_songmap:		.pstring "Song Map"
					.word ENDL
	.def _smJump, _smNoMap
_smJump:			.pstring "Right: jump here"
					.word ENDL
_smNoMap:			.pstring "No map: sync with neuros-db"
					.word ENDL
	.def _TMPLT_SONGMAP
	.ref _MENU__createSongmapMenu
	.ref _MENU__songmapAction
	.align 2
_TMPLT_SONGMAP:
	.long	_MENU__createSongmapMenu
	.long	_MENU__songmapAction
	.word 4, 3
	.word 0, 0, 127, 113
	; Title
	.word 0, 	0, 	127, 	12
	.word ALIGN_HCENT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_songmap
	; time at the cursor / length
	.word 0,	92,	127,	102
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long 0
	; hint
	.word 0,	103,	127,	113
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long 0
	; picture (drawn in MENU__songmap.c), cursor marks 3 rows above and below
	.word 0,	18,	127,	87
	.word 0,	0
	.long 0
;;------------------------------------------------------------------------------
;; bobris: Now Playing > Lyrics (MENU__lyrics.c).
	.align 2
_text_lyrics:		.pstring "Lyrics"
					.word ENDL
	.def _lyKeys, _lyNone
_lyKeys:			.pstring "Select: timing"
					.word ENDL
_lyNone:			.pstring "No lyrics: sync with neuros-db"
					.word ENDL

	.def _TMPLT_LYRICS
	.ref _MENU__createLyricsMenu
	.ref _MENU__lyricsAction
	.align 2
_TMPLT_LYRICS:
	.long	_MENU__createLyricsMenu
	.long	_MENU__lyricsAction
	.word 11, 10
	.word 0, 0, 127, 113
	; Title
	.word 0, 	0, 	127, 	12
	.word ALIGN_HCENT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_lyrics
	; row 0
	.word 4,	15,	127,	25
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long 0
	; row 1
	.word 4,	26,	127,	36
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long 0
	; row 2
	.word 4,	37,	127,	47
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long 0
	; row 3
	.word 4,	48,	127,	58
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long 0
	; row 4
	.word 4,	59,	127,	69
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long 0
	; row 5
	.word 4,	70,	127,	80
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long 0
	; row 6
	.word 4,	81,	127,	91
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long 0
	; row 7
	.word 4,	92,	127,	102
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long 0
	; hint
	.word 0,	103,	127,	113
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long 0
	; bar beside the current line (drawn in MENU__lyrics.c)
	.word 0,	15,	2,	102
	.word 0,	0
	.long 0
;;------------------------------------------------------------------------------
;; bobris: Main menu > Tools (moved here from .tmplt_player2, which is full).
	.align 2
_VMENU_TOOLS:		.word 4, 0
					.long _text_tools
					.long _text_gtuner
					.long _text_metro
					.long _text_spectrum
_text_metro:		.pstring "Metronome"
					.word ENDL
_text_spectrum:		.pstring "Spectrum"
					.word ENDL

;;------------------------------------------------------------------------------
;; bobris: Tools > Metronome (MENU__metro.c).
	.def _metStart, _metTap, _metKeys
_metStart:			.pstring "Play: start"
					.word ENDL
_metTap:			.pstring "Select: tap the tempo"
					.word ENDL
_metKeys:			.pstring "FF/REW: beats, hold: volume"
					.word ENDL
	.def _TMPLT_METRO
	.ref _MENU__createMetroMenu
	.ref _MENU__metroAction
	.align 2
_TMPLT_METRO:
	.long	_MENU__createMetroMenu
	.long	_MENU__metroAction
	.word 6, 4
	.word 0, 0, 127, 113
	; Title
	.word 0, 	0, 	127, 	12
	.word ALIGN_HCENT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_metro
	; beats a bar, volume
	.word 0,	51,	127,	61
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long 0
	; hint
	.word 0,	88,	127,	98
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long _metStart
	; keys
	.word 0,	103,	127,	113
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long _metKeys
	; tempo digits (drawn in MENU__metro.c)
	.word 0,	16,	127,	47
	.word 0,	0
	.long 0
	; beat boxes (drawn)
	.word 4,	66,	123,	82
	.word 0,	0
	.long 0

;;------------------------------------------------------------------------------
;; bobris: Tools > Spectrum (MENU__spectrum.c).
_spLo:				.pstring "100"
					.word ENDL
_spMid:				.pstring "1k"
					.word ENDL
_spHi:				.pstring "10k"
					.word ENDL
	.def _TMPLT_SPECTRUM
	.ref _MENU__createSpectrumMenu
	.ref _MENU__spectrumAction
	.align 2
_TMPLT_SPECTRUM:
	.long	_MENU__createSpectrumMenu
	.long	_MENU__spectrumAction
	.word 6, 5
	.word 0, 0, 127, 113
	; Title
	.word 0, 	0, 	127, 	12
	.word ALIGN_HCENT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_spectrum
	; scale: 100 Hz under band 0-1, 1 kHz under band 9, 10 kHz under band 18
	.word 0,	89,	24,	99
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long _spLo
	.word 48,	89,	72,	99
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long _spMid
	.word 102,	89,	127,	99
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long _spHi
	; hint
	.word 0,	103,	127,	113
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long 0
	; bars (drawn): scale ticks at x 0-1, 20 bars x 4-123, y 15-86
	.word 0,	15,	127,	87
	.word 0,	0
	.long 0
	.sect ".tmplt_player2"

;;------------------------------------------------------------------------------
;; bobris: Now Playing > Cover (MENU__cover.c); here, PFLASH3 is full.
	.align 2
	.def _cvNone
_cvNone:			.pstring "No cover: sync with neuros-db"
					.word ENDL

	.def _TMPLT_COVER
	.ref _MENU__createCoverMenu
	.ref _MENU__coverAction
	.align 2
_TMPLT_COVER:
	.long	_MENU__createCoverMenu
	.long	_MENU__coverAction
	.word 2, 1
	.word 0, 0, 127, 113
	; message (no cover)
	.word 0,	51,	127,	61
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long 0
	; picture, 112 x 112 (drawn in MENU__cover.c)
	.word 8,	1,	119,	112
	.word 0,	0
	.long 0

;;------------------------------------------------------------------------------
	.def _TMPLT_CONTRAST

_TMPLT_CONTRAST:

	; Creating function
	.long	_MENU__createContrastMenu
	
	; Action function.
	.long _MENU__setContrast

	; Number of fields in template. 
	.word 3, 2 

	; Menu envelope. 
	.word 0, 0, 127, 113
	
	; Contrast.
	.word 0, 	0, 	127, 	12
	.word ALIGN_HCENT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_contrast
	
	; Contrast icon
	.word 15, 	40,		60,	60
	.word 0, 0
	.long _graf_icon_contrast
		
	; Contrast value bar
	.word 15,	70,	112,	80
	.word 0, 	0
	.long 0

	.if DJ_SUPPORT
;;------------------------------------------------------------------------------
	.def _TMPLT_DJ
	
_TMPLT_DJ:

	; Creating function
	.long _MENU__createDjMenu
	
	; Action function.
	.long _MENU__djControl

	; Number of fields in template. 
	.word 9, 1 

	; Menu envelope. 
	.word 0, 0, 127, 113

	; Title-"MY DJ"
	.word 0, 	0, 	127, 	12
	.word ALIGN_HCENT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_myDJ
	
	; Speed
	.word 1, 	21,	31,		32
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long _text_speed
	
	; A/B
	.word 35, 	21,	62,		32
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long _text_ab
	
	; Set A
	.word 67, 	21,	94,		32
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long _text_setA
				
	; SetB
	.word 97, 	21,	126,	32
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long _text_setB

	; On
	.word 47, 	36,	60,	46
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long _text_on
	
	; Off
	.word 47, 	50,	60,	60
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long _text_off

	; Speed Percentage
	.word 1, 	103,	31, 113
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, FLD_TXTFLD|FONT_TITLE10
	.long 0
	
	; Speed bar
	.word 8,	36,		25,	95
	.word 0, 	0
	.long 0

	; Speed
	;.word 1, 	29,	25,	39
	;.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	;.long _text_speed
	
	; Speed bar
	;.word 32,	29,	90,	39
	;.word 0, 	0
	;.long 0

	; Speed Percentage
	;.word 90, 	29,	126,39
	;.word ALIGN_RIGHT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, FLD_TXTFLD|FONT_TITLE10
	;.long 0
	
	.endif
	
;;------------------------------------------------------------------------------
	.def _TMPLT_EQ
	
_TMPLT_EQ:

	; Creating function
	.long _MENU__createEqMenu
	
	; Action function.
	.long _MENU__setEq

	; Number of fields in template. 
	.word 12, 12 

	; Menu envelope. 
	.word 0, 0, 127, 113

	; Title-"EQ"
	.word 0, 	0, 	127, 	12
	.word ALIGN_HCENT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_eq
	
	; BAR1
	.word 20, 	29,		30,	95
	.word 0, 0
	.long 0
		
	; BAR2
	.word 40,	29,	50,	95
	.word 0, 	0
	.long 0

	; BAR3
	.word 60, 	29,		70,	95
	.word 0, 0
	.long 0
		
	; BAR4
	.word 80,	29,	90,	95
	.word 0, 	0
	.long 0
	
	; BAR5
	.word 100,	29,	110,	95
	.word 0, 	0
	.long 0

	; Label-"L"
	.word 21, 	17, 	31, 	29
	.word ALIGN_HCENT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_L

	; Label-"M"
	.word 61, 	17, 	71, 	29
	.word ALIGN_HCENT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_M
	
	; Label-"H"
	.word 101, 	17, 	111, 	29
	.word ALIGN_HCENT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_H
	
	; Label-"+"
	.word 10, 	29, 	20, 	41
	.word ALIGN_HCENT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_positive	
	
	; Label-"0"
	.word 10, 	58, 	20, 	70
	.word ALIGN_HCENT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_flat
	
	; Label-"-"
	.word 10, 	83, 	20, 	95
	.word ALIGN_HCENT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_negative			

;;------------------------------------------------------------------------------
	.def _TMPLT_DATETIME

_TMPLT_DATETIME:

	; Creating function
	.long	_MENU__createDateTimeMenu
	
	; Action function.
	.long 	_MENU__setDateTime

	; Number of fields in template. 
	.word 9, 9 

	; Menu envelope. 
	.word 0, 0, 127, 113
	
	; Date/time.
	.word 0, 	0, 	127, 	12
	.word ALIGN_HCENT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_time
	
	; Month
	.word 10, 	40,		44,	60
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_BR17
	.long 0
		
	; day
	.word 46, 	40,		64,	60
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_BR17
	.long 0
		
	; Year
	.word 72, 	40,		108,	60
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_BR17
	.long 0
		
	; Hour
	.word 12, 	70,		30,	90
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_BR17
	.long 0
		
	; Minute
	.word 38, 	70,		58,	90
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_BR17
	.long 0
		
	; AM/PM	
	.word 60, 	70,		86,	90
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_BR17
	.long 0

	; Comma between day/year
	.word 64, 	40,		72,	60
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_BR17
	.long _text_comma

	; Colon
	.word 30, 	70,		40,	90
	.word ALIGN_HCENT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_BR17
	.long _text_colon

;;------------------------------------------------------------------------------
	.def _TMPLT_DBRECORDINFO

_TMPLT_DBRECORDINFO:

	; Creating function
	.long	_MENU__createDbRecordInfoMenu
	
	; Action function.
	.long _MENU__nullAction

	; Number of fields in template. 
	.word 6, 6 

	; List DIM envelope. 
	.word 0, 0, 127, 113
	
	; Record info.
	.word 0, 	0, 	127, 	12
	.word ALIGN_HCENT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 		FLD_TXTFLD|FONT_MAIN14
	.long _text_recordInfo
	
	; Artist
	.word 0,		22,	127,	40
	.word	ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_BR17
	.long 0
	
	; Music name
	.word 0,		42,	127,	72
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_WORD, 				FLD_TXTFLD|FONT_TITLE10
	.long 0
	
	; Album
	.word 0,		74,	127,	84
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_TITLE10
	.long 0
	
	; time
	.word 0,		92,	70,	112
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_MAIN14
	.long 0
	
	; size
	.word 40,	92,	127,	112
	.word ALIGN_RIGHT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_MAIN14
	.long 0

;;------------------------------------------------------------------------------
	.def _TMPLT_SYNCLOG

_TMPLT_SYNCLOG:

	; Creating function
	.long	_MENU__createSynclogMenu
	
	; Action function.
	.long 	_MENU__nullAction

	; Number of fields in template. 
	.word 7, 7 

	; Menu envelope. 
	.word 0, 0, 127, 113
	
	; Sync log.
	.word 0, 	0, 	127, 	12
	.word ALIGN_HCENT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_synclog
	
	; Pending
	.word 1, 	16,		80,	32
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_pending
		
	; Pending num
	.word 80, 	16,		126,	32
	.word ALIGN_RIGHT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_MAIN14
	.long 0

	; Completed
	.word 1, 	33,		80,	49
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_completed

	; Completed num
	.word 80, 	33,		126,	49
	.word ALIGN_RIGHT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_MAIN14
	.long 0

	; Failed
	.word 1, 	50,		80,	66
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_failed

	; Failed num
	.word 80, 	50,		126,	66
	.word ALIGN_RIGHT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_MAIN14
	.long 0

;;------------------------------------------------------------------------------
	.def _TMPLT_PROPERTIES

_TMPLT_PROPERTIES:

	; Creating function
	.long 	_MENU__createPropertiesMenu
	
	; Action function.
	.long 	_MENU__nullAction

	; Number of fields in template. 
	.word 11, 11 

	; Menu envelope. 
	.word 0, 0, 127, 113
	
	; Properties.
	.word 0, 	0, 	127, 	12
	.word ALIGN_HCENT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_properties
	
	; Memory Free
	.word 1, 	16,		62,		32
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_memFree
		
	; Memory Free Size
	.word 62, 	16,		126,	32
	.word ALIGN_RIGHT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_MAIN14
	.long 0
	
	; Memory Sync
	.word 1, 	32,		66,		48
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_memSync
		
	; Memory Pending Size
	.word 66, 	32,		126,	48
	.word ALIGN_RIGHT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_MAIN14
	.long 0
	
	; Version
	.word 1, 	48,		60,		64
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_version
		
	; Version number
	.word 50, 	48,		126,	64
	.word ALIGN_RIGHT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_MAIN14
	;.long _text_OSversion
	.long 0	

	; S/N
	.word 1, 	64,		25,		80
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_SN

	; S/N number
	.word 25, 	64,		126,	80
	.word ALIGN_RIGHT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_defaultSN

	; Owner
	.word 1, 	80,		50,		96
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_owner

	; Owner ID
	.word 50, 	80,		126,	96
	.word ALIGN_RIGHT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_MAIN14
	.long 0

;;------------------------------------------------------------------------------
	.def _TMPLT_PRESETREVIEW

_TMPLT_PRESETREVIEW:

	; Creating function
	.long	_MENU__createPresetMenu
	
	; Action function.
	.long 	_MENU__nullAction

	; Number of fields in template. 
	.word 16, 16 

	; Menu envelope. 
	.word 0, 0, 127, 113
	
	; Preset review.
	.word 0, 	0, 	127, 	12
	.word ALIGN_HCENT|ALIGN_TOP|WRAP_OFF|FLD_PARTDSP, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_presetMgmt
	
	; Preset 01 
	.word 0, 	16,		8,		32
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_preset_idx01

	; preset icon
	.word 8, 	17,		22,	30
	.word 0, 0
	.long 0
		
	; Preset 01 display
	.word 24, 	16,		127,	32
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_MAIN14
	.long 0

	; Preset 02 
	.word 0, 	33,		8,		49
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_preset_idx02

	; preset icon
	.word 8, 	34,		22,	47
	.word 0, 0
	.long 0
		
	; Preset 02 display
	.word 24, 	33,		127,	49
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_MAIN14
	.long 0

	; Preset 03 
	.word 0, 	50,		8,		66
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_preset_idx03
		
	; preset icon
	.word 8, 	51,		22,	64
	.word 0, 0
	.long 0

	; Preset 03 display
	.word 24, 	50,		127,	66
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_MAIN14
	.long 0

	; Preset 04 
	.word 0, 	67,		8,		83
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_preset_idx04
		
	; preset icon
	.word 8, 	68,		22,	81
	.word 0, 0
	.long 0

	; Preset 04 display
	.word 24, 	67,		127,	83
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_MAIN14
	.long 0

	; Preset 05 
	.word 0, 	84,		8,		100
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_MAIN14
	.long _text_preset_idx05

	; preset icon
	.word 8, 	85,		22,	98
	.word 0, 0
	.long 0
		
	; Preset 05 display
	.word 24, 	84,		127,	100
	.word ALIGN_LEFT|ALIGN_VCENT|WRAP_OFF, 	FLD_TXTFLD|FONT_MAIN14
	.long 0

;;------------------------------------------------------------------------------
;; Settings menu value menu template.  
;;

;;------------------------------------------------------------------------------
	.def _VMENU_SETTINGS
	
; This definition assumes that ALARM_MGMT_SETUP is 0 or 1

_VMENU_SETTINGS_SIZE	.set (16+ALARM_SUPPORT)
	
_VMENU_SETTINGS:		.word _VMENU_SETTINGS_SIZE, 0		
						.long		_text_setup
						.long		_text_auto_off
						.long		_text_fmout
						.long 		_text_shuffle
						.long 		_text_repeat
						.long		_text_eq
						.long       _text_bkpkSwap
						.long		_text_presetMgmt
						.long		_text_backlight
						.long		_text_contrast
						.long		_text_synclog
						.long		_text_recordQuality
						.long		_text_time
							.if ALARM_SUPPORT
						.long 	_text_alarm						
							.endif
						.long		_text_restoreDefault
						.long		_text_properties
						.long		_text_xtraGear		; bobris

;;------------------------------------------------------------------------------
;; bobris: Settings > Xtra Gear and its value menus (1-based values).
;;
	.def _VMENU_XTRAGEAR
	.def _VMENU_SCROLLWRAP
	.def _VMENU_FMSTEP
	.def _VMENU_AUTOSCANMUTE
	.def _VMENU_HIGHLIGHT
	.def _VMENU_PLAYCACHE
	.def _VMENU_HISIKEY
	.def _VMENU_TOOLS
	.def _VMENU_BATDISPLAY
	.def _VMENU_CHARGER
	.def _VMENU_CROSSFEED

_text_xtraGear:		.pstring "Xtra Gear"
					.word ENDL
_text_scrollWrap:	.pstring "Scroll Wrap"
					.word ENDL
_text_granularity:	.pstring "Granularity"
					.word ENDL
_text_fm100k:		.pstring "100 kHz"
					.word ENDL
_text_fm200k:		.pstring "200 kHz"
					.word ENDL
_text_autoscanMute:	.pstring "Autoscan Mute"
					.word ENDL
_text_highlight:	.pstring "Now Playing"
					.word ENDL
_text_playCache:	.pstring "Play Cache"
					.word ENDL
_text_hisiKey:		.pstring "HiSi Key"
					.word ENDL
_text_hisiRecord:	.pstring "Record"
					.word ENDL
_text_batDisplay:	.pstring "Battery Display"
					.word ENDL
_text_batIcon:		.pstring "Icon"
					.word ENDL
_text_batVoltage:	.pstring "Voltage"
					.word ENDL
_text_batPercent:	.pstring "Percent"
					.word ENDL
_text_charger:		.pstring "Charger Switch"
					.word ENDL
_text_crossfeed:	.pstring "Crossfeed"
					.word ENDL
_text_xfLow:		.pstring "Low"
					.word ENDL
_text_xfHigh:		.pstring "High"
					.word ENDL
_text_chgDetect:	.pstring "Detect"
					.word ENDL
_text_chgIgnore:	.pstring "Ignore"
					.word ENDL
_text_batCal:		.pstring "Battery Calibration"
					.word ENDL
_text_calReads:		.pstring "Raw reading"
					.word ENDL
	.def _calPts0, _calPts1, _calPts2, _calReset
_calPts0:			.pstring "No points saved"
					.word ENDL
_calPts1:			.pstring "1 point saved"
					.word ENDL
_calPts2:			.pstring "2 points saved"
					.word ENDL
_calReset:			.pstring "Reset"
					.word ENDL
_text_calActual:	.pstring "Battery is"
					.word ENDL
_text_calHint2:		.pstring "Select saves a point"
					.word ENDL
_text_gtuner:		.pstring "Guitar Tuner"
					.word ENDL
_text_tools:		.pstring "Tools"
					.word ENDL
	.def _gtPlay, _gtBusy, _gtRadio, _gtInTune, _gtUp, _gtDown
_gtPlay:			.pstring "Play one string"
					.word ENDL
_gtBusy:			.pstring "Stopping the music"
					.word ENDL
_gtRadio:			.pstring "Turn the radio off"
					.word ENDL
_gtInTune:			.pstring "In tune"
					.word ENDL
_gtUp:				.pstring "Flat: tune up"
					.word ENDL
_gtDown:			.pstring "Sharp: tune down"
					.word ENDL
	.align 2	; bobris: .word,.word then .long must stay contiguous
_VMENU_XTRAGEAR:	.word 12, 0
					.long _text_xtraGear
					.long _text_scrollWrap
					.long _text_granularity
					.long _text_autoscanMute
					.long _text_highlight
					.long _text_lockSwitch
					.long _text_playCache
					.long _text_hisiKey
					.long _text_batDisplay
					.long _text_charger
					.long _text_batCal
					.long _text_crossfeed
_VMENU_SCROLLWRAP:	.word 3, 0
					.long _text_scrollWrap
					.long _text_on
					.long _text_off
_VMENU_FMSTEP:		.word 3, 0
					.long _text_granularity
					.long _text_fm100k
					.long _text_fm200k
_VMENU_AUTOSCANMUTE: .word 3, 0
					.long _text_autoscanMute
					.long _text_on
					.long _text_off
_VMENU_HIGHLIGHT:	.word 3, 0
					.long _text_highlight
					.long _text_songs
					.long _text_artists
_VMENU_PLAYCACHE:	.word 3, 0
					.long _text_playCache
					.long _text_on
					.long _text_off
_VMENU_HISIKEY:		.word 3, 0
					.long _text_hisiKey
					.long _text_hisiRecord
					.long _text_off
_VMENU_BATDISPLAY:	.word 4, 0
					.long _text_batDisplay
					.long _text_batIcon
					.long _text_batVoltage
					.long _text_batPercent
_VMENU_CHARGER:		.word 3, 0
					.long _text_charger
					.long _text_chgDetect
					.long _text_chgIgnore
_VMENU_CROSSFEED:	.word 4, 0
					.long _text_crossfeed
					.long _text_off
					.long _text_xfLow
					.long _text_xfHigh

;;------------------------------------------------------------------------------
;; bobris: lock switch value menu template (1 = On, 2 = Off/ignored;
;; bobris: 3 = Backlight, the switch keeps the light on).
;;
	.def _VMENU_LOCKSWITCH

_text_lockSwitch:	.pstring "Lock Switch"
					.word ENDL
	.align 2	; bobris: .word,.word then .long must stay contiguous
_VMENU_LOCKSWITCH:	.word 4, 0
					.long _text_lockSwitch
					.long _text_on
					.long _text_off
					.long _text_backlight

;;------------------------------------------------------------------------------
;; Backpack swap value menu template.  
;;

;;------------------------------------------------------------------------------
	.def _VMENU_BKPKSWAP

_VMENU_BKPKSWAP:	.word 3, 0
					.long _text_bkpkSwap
					.long _text_bkpkSwapCtls
					.long _text_restoreFlash
					
;;------------------------------------------------------------------------------
;; Backpack swap controls value menu template.  
;;

;;------------------------------------------------------------------------------
	.def _VMENU_BKPKSWAPCTLS

_VMENU_BKPKSWAPCTLS: .word 3, 0
					.long _text_bkpkSwapCtls
					.long _text_bkpkSCauto
					.long _text_bkpkSCnever

;;------------------------------------------------------------------------------
;; Auto off menu value menu template.  
;;

;;------------------------------------------------------------------------------
	.def _VMENU_AUTOOFF

_VMENU_AUTOOFF:		.word 7, 0
						.long		_text_auto_off
						.long		_text_off
						.long		_text_5min	
						.long		_text_10min
						.long		_text_15min
						.long		_text_30min
						.long		_text_60min



;;------------------------------------------------------------------------------
;; EQ menu value menu template.  
;;

;;------------------------------------------------------------------------------
	.def _VMENU_EQ

_VMENU_EQ:		.word 9, 0
						.long		_text_eq
						.long		_text_eq0
						.long		_text_eq1
						.long		_text_eq2	
						.long		_text_eq3
						.long		_text_eq4
						.long		_text_eq5
						.long		_text_eq6
						.long       _text_eq7

;;------------------------------------------------------------------------------
;; Backlight menu value menu template.  
;;

;;------------------------------------------------------------------------------
	.def _VMENU_BACKLIGHT

_VMENU_BACKLIGHT:	.word 4, 0
						.long		_text_backlight
						.long		_text_off
						.long		_text_10seconds
						.long		_text_30seconds
						
						
;;------------------------------------------------------------------------------
;; FM out menu value menu template.  
;;

;;------------------------------------------------------------------------------
	.def _VMENU_MYFI

_VMENU_MYFI:		.word 5, 0
						.long		_text_fmout
						.long		_text_mode
						.long		_text_quality
						.long		_text_gain
						.long		_text_autoscan
						
	.def _VMENU_MYFI_MODE
	
_VMENU_MYFI_MODE:	.word 3, 0
						.long 	_text_fmout_mode
						.long		_text_off
;;						.long		_text_on
						.long		_text_autodetect
	
	.def _VMENU_MYFI_QUALITY
						
_VMENU_MYFI_QUALITY:	.word 3, 0
						.long		_text_fmout_quality
						.long		_text_mono
						.long		_text_stereo


;;------------------------------------------------------------------------------
;; Alarm management menu value menu template.  
;;
;;------------------------------------------------------------------------------
	.if ALARM_SUPPORT
	
	.def _VMENU_ALARM_MENU
_VMENU_ALARM_MENU:		.word 7,0
						.long		_text_alarmSetup
						.long		_text_alarmActivate
						.long		_text_alarmInfo
						.long		_text_alarmTimeStart
						.long		_text_alarmTimeEnd
						.long		_text_alarmSource
						.long		_text_alarmProgOptions

	.def _VMENU_ALARM_ACTIVATE
_VMENU_ALARM_ACTIVATE:	.word 3, 0
						.long 		_text_alarmActivate
						.long		_text_off
						.long		_text_on
						
	.def _VMENU_ALARM_PROGCTRL
_VMENU_ALARM_PROGCTRL:	.word 5,0
						.long		_text_alarmOptions
						.long		_text_contrRecurr
						.long		_text_contrPreset		
						.long		_text_contrArchive								
						.long		_text_contrQuality																	

	.def _VMENU_ALARM_SOURCE
_VMENU_ALARM_SOURCE:		.word 4, 0
						.long 		_text_alarmSource
						.long		_text_alarmLine
						.long		_text_alarmMic
						.long		_text_fmradio

	.def _VMENU_ALARM_RECURR												
_VMENU_ALARM_RECURR:		.word 4,0													
						.long		_text_alarmcontrRecurr
						.long		_text_contrReDaily
						.long		_text_contrReWeek
						.long		_text_contrReOne

	.def _VMENU_ALARM_PRESETS												
_VMENU_ALARM_PRESETS:	.word 7,0
						.long		_text_presetMgmt
						.long 		_text_contrPresetnone
						.long		_text_preset01
						.long		_text_preset02
						.long		_text_preset03
						.long		_text_preset04
						.long		_text_preset05

	.def _VMENU_ALARM_ARCHIVE												
_VMENU_ALARM_ARCHIVE:	.word 3,0
						.long		_text_alarmcontrArch
						.long		_text_contrArchOver
						.long		_text_contrArchKeep		

	.def _VMENU_ALARM_QUALITY																		
_VMENU_ALARM_QUALITY:	.word 5,0
						.long		_text_alarmcontrQual								
						.long		_text_64kbps
						.long		_text_96kbps
						.long		_text_128kbps
						.long		_text_160kbps
			

	.endif		
;;------------------------------------------------------------------------------
;; Shuffle menu value menu template.  
;;

;;------------------------------------------------------------------------------
	.def _VMENU_SHUFFLE

_VMENU_SHUFFLE:	.word 3, 0
						.long		_text_shuffle
						.long		_text_sequential
						.long		_text_random

;;------------------------------------------------------------------------------
;; Repeat menu value menu template.  
;;

;;------------------------------------------------------------------------------
	.def _VMENU_REPEAT

_VMENU_REPEAT:	.word 4, 0
						.long		_text_repeat
						.long		_text_off
						.long		_text_repeatOne
						.long		_text_repeatAll
						
							
;;------------------------------------------------------------------------------
;; HiSi menu value menu template.  
;;

;;------------------------------------------------------------------------------
	.def _VMENU_HISI

_VMENU_HISI:		.word 4, 0
					.long		_text_hisi
					.long		_text_identified
					.long		_text_unidentified
					.long		_text_unsuccessful

;;------------------------------------------------------------------------------
;; Record quality value menu template.  
;;

;;------------------------------------------------------------------------------
	.def _VMENU_RECORDQUALITY

_VMENU_RECORDQUALITY:
				.if WAV_SUPPORT
				.if $isdefed("REC_FLAC")
					.word 11, 0
				.else
					.word 8, 0
				.endif
				.else
					.word 5, 0
				.endif
				
					.long		_text_recordQuality
					.long		_text_64kbps
					.long		_text_96kbps
					.long		_text_128kbps
					.long		_text_160kbps
				.if WAV_SUPPORT
					.long		_text_8khz_wav
					.long		_text_44khz_wav
					.long		_text_48khz_wav
				.if $isdefed("REC_FLAC")
					.long		_text_8khz_flac
					.long		_text_44khz_flac
					.long		_text_48khz_flac
				.endif
				.endif


;;------------------------------------------------------------------------------
;; Neuros audio value menu template.  
;;

;;------------------------------------------------------------------------------
	.def _VMENU_AUDIO

_VMENU_AUDIO:
					.word 7, 0
				
					.long		_text_neurosAudio
					.long		_text_songs
					.long		_text_playlists
					.long		_text_artists
					.long		_text_albums
					.long		_text_genres
					.long		_text_recordings


;;------------------------------------------------------------------------------	


;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
;*****************************************************************************/
