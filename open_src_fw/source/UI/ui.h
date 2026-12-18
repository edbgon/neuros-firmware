/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// UI module C header file.
///
/// <B>REVISION</B>
/// @li 09/26/2003 M.GAO	<br>
///     Initial creation.
///	@li 01/30/2004 M.GAO	<br>
///		Added various media format string references.
/// @li 03/22/2004 M.GAO	<br>
///		Added path name defition, fname now points to full path.
///
#ifndef UI__H
#define UI__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"
#include "../message/message.h"
#include "../keyboard/keyboard.h"
#include "../lcd/lcd.h"
#include "../fat/fat.h"
#include "../menu/menu.h"
#include "../timer/timer.h"
#include "../db/db.h"
#include "../ear/ear.h"

/*-- SHARED DEFINITIONS -----------------------------------------------------*/

///
/// Indicate the first available WAV record format in VDIM_RECORDQUALITY.
#define WAV_RECQUALITY_INDEX	5	
// bobris: FLAC recording (REC=flac): 8, 9, 10, the same rates as WAV's 5, 6, 7.
#define FLAC_RECQUALITY_INDEX	8
#define UI_isRecFlac()			(sysParam.recQuality >= FLAC_RECQUALITY_INDEX)
#define UI_recRate(q)			(((q) >= FLAC_RECQUALITY_INDEX)? (q) - 3 : (q))

#define HISI_CLIPLENGTH			30 	/* HiSi clip length in seconds. */
#define HISI_PATH_DBFLDIDX		2	/* HiSi DB path field index. */
#define AUDIO_ARTIST_DBFLDIDX	2	/* bobris: Audio DB artist key field index. */
#define AUDIO_ALBUM_DBFLDIDX	3	/* bobris: Audio DB album key field index. */
#define AUDIO_TIME_DBFLDIDX		6	/* Audio DB track duration field index. */
#define AUDIO_SIZE_DBFLDIDX		7	/* Audio DB track size field index. */
#define AUDIO_PATH_DBFLDIDX		8	/* Audio DB path field index. */

///
/// Parent state enumeration definition.
/// NOTE:
///		State has to be enumed in alphabetically order to comply with the
/// 	way the parent state function handle gets defined.
///
typedef enum
{
	P_NULL			= 0,
	P_SLEEP			= 1,
	P_AUTOSYNC 		= 2,
	P_PLAY			= 3,
	P_RADIO			= 4,
	P_RECORD		= 5,
	P_RECORDDONE	= 6,
	P_HISI			= 7,
	P_HISIDONE		= 8
} PARENT_STATE;

///
/// State enumeration definition.
/// NOTE:
///		State has to be enumed in alphabetically order to comply with the
/// 	way the state function handle gets defined.
///
typedef enum
{	
	S_NULL			= 0,
	S_MENU			= 1,
	S_AUTOSCAN		= 2,
	S_DBMENU		= 3,
	S_POWERUP		= 4,
	
	S_MENU_STAY     = 999	///< stay in current menu state, do not close window.	
} STATE;

///
/// Child state enumeration definition.
/// NOTE:
///		State has to be enumed in alphabetically order to comply with the
/// 	way the child state function handle gets defined.
///
typedef enum
{
	C_NULL			= 0,
	C_MSGBOX		= 1,
	C_XIM			= 2,
	C_VOLUME		= 3,
	C_MYFICHANNEL	= 4
} CHILD_STATE;

/// 
/// menu state enumeration definition.
///
/// NOTE: definition has to be complied with the way the menu state function 
/// 		handle gets defined.
typedef enum 
{	
	MENU_AUTOFF			= 0,
	MENU_BACKLIGHT		= 1,
	MENU_BKPKSWAP		= 2,
	MENU_BKPKSWAPCTLS	= 3,
	MENU_CONTRAST		= 4,
	MENU_DATETIME		= 5,
	MENU_DBRECORDINFO	= 6,
	MENU_EQ				= 7,
	MENU_HISI			= 8,
	MENU_MAIN			= 9,
	MENU_MYFI			= 10,
	MENU_MYFI_GAIN		= 11,
	MENU_MYFI_MODE		= 12,
	MENU_MYFI_QUALITY	= 13,
	MENU_PRESETREVIEW	= 14,
	MENU_PROPERTIES		= 15,
	MENU_RECORDQUALITY  = 16,
	MENU_REPEAT			= 17,
	MENU_SETEQ          = 18,
	MENU_SETTINGS		= 19,
	MENU_SHUFFLE		= 20,
	MENU_SYNCLOG		= 21,
	#ifdef DJ_SUPPORT
	MENU_DJ,
	#endif
	
	#ifdef M3U_SUPPORT
	MENU_PLAYQ,
	#endif

	#ifdef SP_SUPPORT
	MENU_AUDIO,	
	#endif
	
	MENU_DIAGNOSIS,
	MENU_DIAG_HDD,
	MENU_DIAG_NAND,
	MENU_LOCKSWITCH,	// bobris: appended so no other menu ID moves.
	MENU_XTRAGEAR,		// bobris: Settings > Xtra Gear and its value menus.
	MENU_SCROLLWRAP,
	MENU_FMSTEP,
	MENU_AUTOSCANMUTE,
	MENU_HIGHLIGHT,
	MENU_PLAYCACHE,		// bobris: Xtra Gear > Play Cache.
	MENU_HISIKEY,		// bobris: Xtra Gear > HiSi Key.
	MENU_TOOLS,			// bobris: Main menu > Tools (was Bus Speed, now always Fastest).
	MENU_BATDISPLAY,	// bobris: Xtra Gear > Battery Display.
	MENU_CHARGER,		// bobris: Xtra Gear > Charger Switch.
	MENU_BATCAL,		// bobris: Xtra Gear > Battery Calibration.
	MENU_CROSSFEED,		// bobris: Xtra Gear > Crossfeed.
	MENU_GTUNER,		// bobris: Tools > Guitar Tuner.
	MENU_SONGMAP,		// bobris: Now Playing > Song Map.
	MENU_METRO,			// bobris: Tools > Metronome.
	MENU_SPECTRUM,		// bobris: Tools > Spectrum.
	MENU_LYRICS,		// bobris: Now Playing > Lyrics.
	MENU_COVER,			// bobris: Now Playing > Cover.
	MENU_NULL			= 0x7FFF

} MENU_STATE;

///
/// Player source enumeration definition.
typedef enum 
{
	PLAY_FROM_RECORD_DONE,
	PLAY_FROM_HISI_DONE,
	PLAY_FROM_UNIDEDHISI,
	PLAY_FROM_IDEDHISI,
	PLAY_FROM_FAILEDHISI,
	PLAY_FROM_AUDIODB,
	PLAY_FROM_PLAYQ
} PLAY_SRC;

///
/// UI date/time structure definitions.
typedef struct 
{
	int		month;
	int		day;
	int		weekday;
	int 	year;
	int		hour;
	int		minute;
	int		am;
} st_DATETIME;

///
/// User interface global data structure definition.
typedef struct
{
	char 			path[FAT_MAXLFN];	///< Active audio file full path.
	char *			fname;				///< Active audio file name.
	int             abStart;			///< AB mode start control, 0: init, 1: wait B, 2: start.
	int             abMode;				///< AB repeat mode control.
	ULONG			abPtr;				///< AB temp fptr to calculate step.
	ULONG			abStep;				///< AB position adjust step.
	ULONG			aPtr;				///< A point.
	ULONG			bPtr;				///< B point.
	ULONG			abLen;				///< Current audio file length in words.
} st_UI;

typedef PARENT_STATE 	(* PSFHDL)		( st_MSG *);
typedef STATE 			(* SFHDL)		( st_MSG *);
typedef CHILD_STATE 	(* CSFHDL)		( st_MSG *);
typedef STATE 			(* MENUFHDL)	( st_MSG * );
typedef void			(* MENUHDL)		( void );

#if 0
#define         UI_REFRESH()  {	TSK_yield(); 			\
								SEM_reset(SEM_lcd, 0); 	\
								SEM_post(SEM_lcd); 		\
								SEM_pend(SEM_lcd, SYS_FOREVER);}
#else
#define 		UI_REFRESH()  { TSK_yield(); LCD_refreshAll(); }
#endif
/*-- GLOBAL DATA OBJECT REFERENCE -------------------------------------------*/
extern MENUFHDL			MENUFHDL_TABLE[];
extern MENUHDL			MENUHDL_TABLE[];
extern int				MENUCODE_IDX[];
extern st_UI			Ui;
#define UI_getMenuFunctionHdl(s) 	MENUFHDL_TABLE[s]
#define UI_getMenuHdl(s) 			MENUHDL_TABLE[s]
#define UI_getMenuCode(s)			MENUCODE_IDX[s]

extern PLAY_SRC playSource;
#define UI_setPlaySource(s)			{playSource = s;}
#define UI_getPlaySource()			(playSource)

extern const char strMP3EXT[];
extern const char strWMAEXT[];
extern const char strWAVEXT[];
extern const char strOGGEXT[];
extern const char strFLACEXT[];

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/
void			UI_child(void);
void 			UI_main(void);
void			UI_parent(void);
void 			UI_setupTextMenu(ULONG,UINT*,UINT*,ITEMICONCTL);

CHILD_STATE 	UI_CSF_msgbox(st_MSG *);
CHILD_STATE		UI_CSF_null(st_MSG *);
CHILD_STATE		UI_CSF_xim(st_MSG *);
CHILD_STATE		UI_CSF_volume(st_MSG *);
CHILD_STATE		UI_CSF_myfiChannel(st_MSG *);

PARENT_STATE 	UI_PSF_autosync(st_MSG *);
PARENT_STATE	UI_PSF_null(st_MSG *);
PARENT_STATE	UI_PSF_play(st_MSG *);
PARENT_STATE 	UI_PSF_sleep(st_MSG *);
PARENT_STATE 	UI_PSF_radio(st_MSG *);
PARENT_STATE 	UI_PSF_record(st_MSG *);
PARENT_STATE 	UI_PSF_recorddone(st_MSG *);
PARENT_STATE 	UI_PSF_hisi(st_MSG *);
PARENT_STATE 	UI_PSF_hisidone(st_MSG *);

STATE			UI_SF_diagnosis(st_MSG *);
STATE			UI_SF_autoscan(st_MSG *);
STATE			UI_SF_dbmenu(st_MSG *);
STATE			UI_SF_idle(st_MSG *);
STATE			UI_SF_menu(st_MSG *);
STATE			UI_SF_null(st_MSG *);
STATE			UI_SF_powerup(st_MSG *);

STATE			UI_MSF_goup(st_MSG *);
STATE			UI_MSF_stay(st_MSG *);
STATE			UI_MSF_autoff(st_MSG *);
STATE			UI_MSF_myfi(st_MSG *);
STATE			UI_MSF_shuffle(st_MSG *);
STATE			UI_MSF_repeat(st_MSG *);
STATE			UI_MSF_backlight(st_MSG *);
STATE			UI_MSF_myfiMode(st_MSG *);
STATE			UI_MSF_myfiQuality(st_MSG *);
STATE			UI_MSF_hisi(st_MSG *);
STATE			UI_MSF_settings(st_MSG *);
STATE			UI_MSF_bkpkSwap(st_MSG *);
STATE			UI_MSF_bkpkSwapCtls(st_MSG *);
STATE			UI_MSF_eq(st_MSG *);
STATE			UI_MSF_backlight(st_MSG *);
STATE 			UI_MSF_main(st_MSG *);
STATE			UI_MSF_dj(st_MSG *);
STATE			UI_MSF_playQueue(st_MSG *);
STATE			UI_MSF_audio(st_MSG *);

STATE			UI_MSF_diagnosis(st_MSG *);
STATE			UI_MSF_diag_nand(st_MSG *);
STATE			UI_MSF_diag_hdd(st_MSG *);

void			UI_MENU_autoff(void);
void			UI_MENU_myfi(void);
void			UI_MENU_shuffle(void);
void			UI_MENU_repeat(void);
void			UI_MENU_backlight(void);
void			UI_MENU_recordQuality(void);
void			UI_MENU_myfiGain(void);
void			UI_MENU_myfiMode(void);
void			UI_MENU_myfiQuality(void);
void			UI_MENU_hisi(void);
void 			UI_MENU_settings(void);
void			UI_MENU_bkpkSwap(void);
void			UI_MENU_bkpkSwapCtls(void);
void			UI_MENU_contrast(void);
void			UI_MENU_eq(void);
void			UI_MENU_seteq(void);
void			UI_MENU_synclog(void);
void			UI_MENU_presets(void);
void			UI_MENU_dateTime(void);
void 			UI_MENU_dbRecordInfo(void); 
void			UI_MENU_properties(void);
void			UI_MENU_main(void);
void			UI_MENU_dj(void);
void			UI_MENU_playQueue(void);
void			UI_MENU_audio(void);

void			UI_MENU_diagnosis(void);
void 			UI_MENU_diag_nand(void);
void			UI_MENU_lockSwitch(void);
STATE			UI_MSF_xtraGear(st_MSG *);
void			UI_MENU_xtraGear(void);
void			UI_MENU_scrollWrap(void);
void			UI_MENU_fmStep(void);
void			UI_MENU_autoscanMute(void);
void			UI_MENU_highlight(void);
void			UI_MENU_playCache(void);
void			UI_MENU_hisiKey(void);
void			UI_MENU_tools(void);
STATE			UI_MSF_tools(st_MSG *);
void			UI_MENU_batDisplay(void);
void			UI_MENU_charger(void);
void			UI_MENU_batCal(void);
void			UI_MENU_crossfeed(void);
void			UI_MENU_gtuner(void);
void			UI_MENU_songmap(void);
void			UI_MENU_metro(void);
void			UI_MENU_spectrum(void);
void			UI_MENU_lyrics(void);
void			UI_MENU_cover(void);
void 			UI_MENU_diag_hdd(void);

void 			UI_menuBrowse(MSG_DATA,MSG_DATA,MENU_STATE);
void 			UI_dbBrowse(MSG_DATA,MSG_DATA,DB_ID,DB_ENTRY,DB_ENTRY,DB_FIELDIDX);

void 			UI_msgbxCreate(MSGBX_ID);
BOOL 			UI_interpretAudioRecord(st_DBINFO *,USHORT *,char *,char *,char *,
										char *,char *,char *,char *,ULONG *,ULONG *);
BOOL 			UI_interpretIdentifiedHisiRecord(st_DBINFO *,USHORT *,char *,char *,char *,
										char *,char *,char *,char *,ULONG *,ULONG *);
BOOL 			UI_interpretUnidentifiedHisiRecord(st_DBINFO *,USHORT *,char *,char *,char *,
										char *,char *,char *,char *,ULONG *,ULONG *);
BOOL 			UI_interpretFailedHisiRecord(st_DBINFO *,USHORT *,char *,char *,char *,
										char *,char *,char *,char *,ULONG *,ULONG *);

BOOL 			UI_insertAudioRecord(const char *,const char *,const char *,const char *,
									const char *,const char *,ULONG,ULONG,const char *);
BOOL 			UI_insertHisiRecord(const char *,const char *,const char *);

void 			UI_readRTC(st_DATETIME *);
UINT 			UI_currentTimeString(char *);

BOOL 			UI_isPresetValid(int);
int 			UI_isPresetStation(USHORT);
void 			UI_presetRadio(int, USHORT);
void 			UI_presetAudio(int,DB_ID,DB_ENTRY,DB_ENTRY,DB_FIELDIDX,ULONG);

void 			UI_addXIM(int *, long, int);
void			UI_removeXIM(int *, int);

BOOL			UI_earPut(const char *,D2PEAR_ID,PEAR_DATA,USHORT,long);
long			UI_pendingEarDiskSpace(void);
void 			UI_updateMembar( void );
void 			UI_rdSynclog(void);

void 			UI_audioPresetUpdate(int);
#define 		UI_presetType(ii) 		(nandSysParam.preset[ii].type)
#define 		UI_presetStation(ii)	(nandSysParam.preset[ii].share.radio.station)
#define 		UI_presetFldIdx(ii)		(nandSysParam.preset[ii].share.audio.fldIdx)
#define 		UI_presetFldEntry(ii)	(nandSysParam.preset[ii].share.audio.fldEntry)
#define 		UI_presetDbEntry(ii)	(nandSysParam.preset[ii].share.audio.dbEntry)
#define 		UI_presetDbId(ii)		(nandSysParam.preset[ii].share.audio.dbId)
#define 		UI_presetFptr(ii)		(nandSysParam.preset[ii].share.audio.fptr)

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* UI__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

