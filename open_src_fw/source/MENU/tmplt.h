/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// Menu module template definition header file.
///
/// <B>REVISION</B>
/// @li 10/27/2003 M.GAO	<br>
///     Initial creation.
/// @li 02/09/2004 M.GAO	<br>
///		Added registration file name definition.
/// @li 04/27/2004 M.GAO	<br>
///		Added M3U support string definitions.
///

#ifndef TMPLT__H
#define TMPLT__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"

/*-- SHARED DEFINITIONS -----------------------------------------------------*/
extern void TMPLT_TABLE 	( void );
extern void MSGBX_TABLE		( void );

extern void VMENU_MAIN		( void );
extern void VMENU_SETTINGS	( void );
extern void VMENU_AUTOOFF	( void );
extern void VMENU_BACKLIGHT	( void );
extern void VMENU_MYFI		( void );
extern void VMENU_MYFI_MODE( void );
extern void VMENU_MYFI_QUALITY( void );
extern void VMENU_SHUFFLE	( void );
extern void VMENU_REPEAT	( void );
extern void VMENU_MEMORY	( void );
extern void VMENU_HISI		( void );
extern void VMENU_BKPKSWAP  ( void );
extern void VMENU_BKPKSWAPCTLS ( void );
extern void VMENU_LOCKSWITCH ( void );
extern void VMENU_XTRAGEAR ( void );
extern void VMENU_SCROLLWRAP ( void );
extern void VMENU_FMSTEP ( void );
extern void VMENU_AUTOSCANMUTE ( void );
extern void VMENU_HIGHLIGHT ( void );
extern void VMENU_PLAYCACHE ( void );
extern void VMENU_HISIKEY ( void );
extern void VMENU_BUSSPEED ( void );
extern void VMENU_BATDISPLAY ( void );
extern void VMENU_CHARGER ( void );
extern void VMENU_CROSSFEED ( void );
extern void VMENU_RECORDQUALITY( void );
extern void VMENU_EQ		( void );
extern void VMENU_AUDIO		( void );

extern void VMENU_DIAGNOSIS ( void );
extern void VMENU_DIAG_NAND ( void );
extern void VMENU_DIAG_HDD  ( void );

extern void graf_icon_status1 ( void );
extern void graf_icon_status2 ( void );
extern void graf_icon_status3 ( void );
extern void graf_icon_status4 ( void );

extern void graf_icon_play	( void );
extern void graf_icon_pause ( void );

extern void graf_icon_dir( void );
extern void graf_icon_xim_small ( void );
extern void graf_icon_xim_large ( void );

extern void graf_icon_membar	( void );
extern void graf_icon_memindicator( void );

extern void graf_icon_autosync	( void );
extern void graf_icon_autosync1	( void );
extern void graf_icon_autosync2	( void );
extern void graf_icon_autosync3 ( void );
extern void graf_icon_autosync4  ( void );
extern void graf_icon_autosync5  ( void );
extern void graf_icon_autosync6  ( void );
extern void graf_icon_autosync7  ( void );
extern void graf_icon_autosync8  ( void );
extern void graf_icon_autosync9  ( void );
extern void graf_icon_autosync10 ( void );
extern void graf_icon_autosync11 ( void );
extern void graf_icon_autosync12 ( void );
extern void graf_icon_autosync13 ( void );
extern void graf_icon_autosync14 ( void );
extern void graf_icon_autosync15 ( void );			
extern void graf_icon_autosync16 ( void );
extern void graf_icon_autosync17 ( void );
extern void graf_icon_autosync18 ( void );
extern void graf_icon_autosync19 ( void );
extern void graf_icon_autosync20 ( void );
extern void graf_icon_autosync21 ( void );
extern void graf_icon_autosync22 ( void );
extern void graf_icon_autosync23 ( void );
extern void graf_icon_autosync24 ( void );
extern void graf_icon_autosync25 ( void );
extern void graf_icon_autosync26 ( void );
extern void graf_icon_autosync27 ( void );
extern void graf_icon_autosync28 ( void );
extern void graf_icon_autosync29 ( void );
extern void graf_icon_autosync30 ( void );
extern void graf_icon_autosync31 ( void );
extern void graf_icon_autosync32 ( void );

extern void graf_icon_seek1		( void );
extern void graf_icon_seek2		( void );
extern void graf_icon_seek3		( void );
extern void graf_icon_seek4		( void );
extern void graf_icon_seek5		( void );
extern void graf_icon_seek6		( void );
extern void graf_icon_seek7		( void );
extern void graf_icon_seek8		( void );
extern void graf_icon_seek9		( void );
extern void graf_icon_seek10	( void );
extern void graf_icon_seek11	( void );
extern void graf_icon_seek12	( void );
extern void graf_icon_preset	( void );
extern void graf_icon_ximuparrow( void );
extern void graf_icon_ximdownarrow( void );

extern void graf_icon_repeatall ( void );
extern void graf_icon_repeatone ( void );
extern void graf_icon_repeatoff	( void );

extern void graf_icon_record1	( void );
extern void graf_icon_record2	( void );
extern void graf_icon_record3	( void );
extern void graf_icon_record4	( void );

extern void graf_icon_hisi1		( void );
extern void graf_icon_hisi2		( void );
extern void graf_icon_hisi3		( void );
extern void graf_icon_hisi4 	( void );
extern void graf_icon_hisi5		( void );
extern void graf_icon_hisi6		( void );
extern void graf_icon_hisi7		( void );
extern void graf_icon_hisi8		( void );
extern void graf_icon_hisi9		( void );
extern void graf_icon_hisi10	( void );
extern void graf_icon_hisi11	( void );
extern void graf_icon_hisi12	( void );

extern void graf_icon_batteryNull( void );
extern void graf_icon_batteryLevel1( void );
extern void graf_icon_batteryLevel2( void );
extern void graf_icon_batteryFull( void );

extern void graf_icon_anim_batteryClear( void );
extern void graf_icon_anim_batteryNull( void );
extern void graf_icon_anim_batteryLevel1( void );
extern void graf_icon_anim_batteryLevel2( void );
extern void graf_icon_anim_batteryFull( void );

extern void graf_icon_fm_preset	( void );
extern void graf_icon_track_preset( void );
extern void graf_icon_playlist_preset( void );
extern void graf_icon_artist_preset( void );
extern void graf_icon_album_preset( void );
extern void graf_icon_genre_preset( void );
extern void graf_icon_recording_preset( void );

extern void graf_icon_speedbar	( void );
extern void graf_icon_speedbarptr( void );
extern void graf_icon_radioselect( void );
extern void graf_icon_radiodeselect( void );
extern void graf_icon_abbar		( void );
extern void graf_icon_aptr		( void );
extern void graf_icon_bptr		( void );

extern void graf_icon_myfi		( void );

extern void graf_icon_null		( void );


extern void mbx_text_lowpower		( void );
extern void mbx_text_formatHDD	( void );
extern void mbx_text_formatLongTime ( void );
extern void mbx_text_pcRequestSent( void );
extern void mbx_text_pcCompleteRequestSent( void );
extern void mbx_text_add2myMix 	( void );
extern void mbx_text_low_power	( void );
extern void mbx_text_dbrecordNA	( void );
extern void mbx_text_deleteconfirm(void );
extern void mbx_text_deleteOnSyncConfirm ( void );
extern void mbx_text_removeconfirm(void );
extern void	mbx_text_audioNA		( void );
extern void mbx_text_restoreDefault(void);
extern void mbx_text_diskFull		( void );
extern void mbx_text_songsPresetSuccess( void );
extern void mbx_text_playlistPresetSuccess( void );
extern void mbx_text_artistPresetSuccess( void );
extern void mbx_text_albumPresetSuccess( void );
extern void mbx_text_genrePresetSuccess( void );
extern void mbx_text_recordingsPresetSuccess( void );
extern void mbx_text_cancelHisi	( void );
extern void mbx_text_hisiClipDeleteConfirm( void );
extern void mbx_text_recordedFileDeleteConfirm(void);
extern void mbx_text_pressPlayFirst( void );
extern void mbx_text_hpPlug         ( void );
extern void mbx_title_warning		( void );
extern void mbx_title_helptip		( void );
extern void mbx_icon_helptip		( void );
extern void mbx_icon_warning		( void );
extern void mbx_icon_success		( void );
extern void mbx_btn_ok				( void );
extern void mbx_btn_cancel			( void );
extern void mbx_btn_yes				( void );
extern void mbx_btn_no				( void );
extern void mbx_btn_pcdelete		( void );
extern void mbx_btn_neuros			( void );

extern void text_preset01			( void );
extern void text_preset02			( void );
extern void text_preset03			( void );
extern void text_preset04			( void );
extern void text_preset05			( void );

extern void text_null				( void );
extern void text_mem				( void );

extern void text_NANDBAKFNAME		( void );
extern void text_HDDSNFNAME			( void );
extern void text_CACHEFNAME			( void );
extern void text_versionFname		( void );
extern void text_snFname			( void );
extern void text_defaultSN			( void );
extern void text_OSversion			( void );
extern void text_syncDir			( void );
extern void text_dbDir				( void );
extern void text_hisiDir			( void );
extern void text_recordDir			( void );
extern void text_firmwareDir		( void );
extern void text_pc2neurosEar		( void );
extern void text_neuros2pcEar		( void );
extern void text_logfname			( void );
extern void text_regfname			( void );

extern void text_audioNdbFname		( void );
extern void text_audioMriFname		( void );
extern void text_audioSsiFname		( void );
extern void text_artistCpiFname		( void );
extern void text_artistCsiFname		( void );
extern void text_genrePsiFname		( void );
extern void text_albumPsiFname		( void );

extern void text_randomCAP 			( void );
extern void text_sequentialCAP 		( void );

extern void text_tunermuted			( void );

extern void text_mic				( void );
extern void text_FM					( void );
extern void text_line				( void );

extern void text_assert				( void );

extern void text_time_am			( void );
extern void text_time_pm			( void );
extern void text_month_jan			( void );

extern void text_unknownArtist		( void );
extern void text_toBeIdedArtist		( void );
extern void text_unIdedArtist		( void );

extern void text_invalidPreset		( void );
extern void text_invalidDbRecord	( void );

extern void text_linkit				( void );

extern void text_ab					( void );

extern void default_eq_params		( void );

extern void mymixRecord				( void );

extern void XIM_PLAYER 				( void );
extern void XIM_PLAYERQ				( void );
extern void XIM_PLAYER_ADD2MYMIX	( void );
extern void XIM_RECORD_DONE			( void );
extern void XIM_HISI_DONE			( void );
extern void XIM_PLAYER_MYFI 		( void );
extern void XIM_PLAYER_MYFIQ 		( void );
extern void XIM_PLAYER_MYFI_ADD2MYMIX( void );
extern void XIM_RADIO				( void );
extern void XIM_DEF_devRemoveFromQueue( void );
extern void XIM_DEF_devAdd2Queue	( void );

extern void text_playQueue			( void );
extern void text_NEUROSM3U			( void );
extern void text_NEUROSM3U_IDX		( void );
extern void text_NEUROSM3U_IDX_HEADER( void );
extern void text_NEUROS_PLAYLIST	( void );
extern void text_tagTITLE			( void );
extern void text_tagARTIST			( void );
extern void text_tagALBUM			( void );
extern void text_tagGENRE			( void );
extern void text_tagSIZE			( void );
extern void text_tagDURATION		( void );
extern void text_qempty				( void );

extern void XIM_PLAYQ				( void );


extern void ndb_sorting_table		( void );

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* TMPLT__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

