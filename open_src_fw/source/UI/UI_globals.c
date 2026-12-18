/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module defines all UI module globals.
///
/// <B>REVISION</B>
/// @li 10/27/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/30/2004 M.GAO	<br>
///		Added various media format definition.
/// @li 03/29/2004 M.GAO	<br>
///		Added DJ support.
/// @li 05/31/2004 M.GAO	<br>
///		Added DB2.0 support.
///
/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_clock.h"
#include "../system/sys_main.h"

#include "ui.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/
		
/*-- GLOBAL DATA ------------------------------------------------------------*/
const char strMP3EXT[] = ".MP3";
const char strWMAEXT[] = ".WMA";
const char strWAVEXT[] = ".WAV";
const char strOGGEXT[] = ".OGG";
const char strFLACEXT[] = ".FLAC";	// bobris: matched without the dot (last 4 characters)

// Menu action handle definitions.
MENUFHDL	MENUFHDL_TABLE[] = 
{
			UI_MSF_autoff,
			UI_MSF_backlight,
			UI_MSF_bkpkSwap,
			UI_MSF_stay,
			UI_MSF_goup,
			UI_MSF_stay,
			UI_MSF_goup,
			UI_MSF_eq,
			UI_MSF_hisi,
			UI_MSF_main,
			UI_MSF_myfi,
			UI_MSF_goup,
			UI_MSF_myfiMode,
			UI_MSF_myfiQuality,
			UI_MSF_goup,
			UI_MSF_goup,
			UI_MSF_stay,
			UI_MSF_repeat,
			UI_MSF_stay,
			UI_MSF_settings,
			UI_MSF_shuffle,
			UI_MSF_goup,
			
			#ifdef DJ_SUPPORT
			UI_MSF_dj,
			#endif
			
			#ifdef M3U_SUPPORT
			UI_MSF_playQueue,
			#endif
			
			#ifdef SP_SUPPORT
			UI_MSF_audio,
			#endif

			UI_MSF_diagnosis,
			UI_MSF_diag_hdd,
			UI_MSF_diag_nand,
			UI_MSF_stay,		// bobris: lock switch.
			UI_MSF_xtraGear,	// bobris: Xtra Gear.
			UI_MSF_stay,		// bobris: scroll wrap.
			UI_MSF_stay,		// bobris: FM step.
			UI_MSF_stay,		// bobris: autoscan mute.
			UI_MSF_stay,		// bobris: highlight.
			UI_MSF_stay,		// bobris: play cache.
			UI_MSF_stay,		// bobris: HiSi key.
			UI_MSF_tools,		// bobris: tools.
			UI_MSF_stay,		// bobris: battery display.
			UI_MSF_stay,		// bobris: charger (BAT_main re-reads the plug sense every 0.5 s).
			UI_MSF_goup,		// bobris: battery cal (Select saves and goes back).
			UI_MSF_stay,		// bobris: crossfeed (AXF_apply reads it every block).
			UI_MSF_stay,		// bobris: guitar tuner (MENU__gtuner.c does it all).
			UI_MSF_stay,		// bobris: song map (MENU__songmap.c does it all).
			UI_MSF_stay,		// bobris: metronome (MENU__metro.c does it all).
			UI_MSF_stay,		// bobris: spectrum (MENU__spectrum.c does it all).
			UI_MSF_stay,		// bobris: lyrics (MENU__lyrics.c does it all).
			UI_MSF_stay			// bobris: cover (MENU__cover.c does it all).
};

// Menu creation handle definitions.
MENUHDL		MENUHDL_TABLE[] = 
{
			UI_MENU_autoff,
			UI_MENU_backlight,
			UI_MENU_bkpkSwap,
			UI_MENU_bkpkSwapCtls,
			UI_MENU_contrast,
			UI_MENU_dateTime,
			UI_MENU_dbRecordInfo,
			UI_MENU_eq,
			UI_MENU_hisi,
			UI_MENU_main,
			UI_MENU_myfi,
			UI_MENU_myfiGain,
			UI_MENU_myfiMode,
			UI_MENU_myfiQuality,
			UI_MENU_presets,
			UI_MENU_properties,
			UI_MENU_recordQuality,
			UI_MENU_repeat,
			UI_MENU_seteq,
			UI_MENU_settings,
			UI_MENU_shuffle,
			UI_MENU_synclog,
			
			#ifdef DJ_SUPPORT
			UI_MENU_dj,
			#endif

			#ifdef M3U_SUPPORT
			UI_MENU_playQueue,
			#endif
			
			#ifdef SP_SUPPORT
			UI_MENU_audio,
			#endif
			
			UI_MENU_diagnosis,
			UI_MENU_diag_hdd,
			UI_MENU_diag_nand,
			UI_MENU_lockSwitch,	// bobris: lock switch.
			UI_MENU_xtraGear,
			UI_MENU_scrollWrap,
			UI_MENU_fmStep,
			UI_MENU_autoscanMute,
			UI_MENU_highlight,
			UI_MENU_playCache,
			UI_MENU_hisiKey,
			UI_MENU_tools,
			UI_MENU_batDisplay,
			UI_MENU_charger,
			UI_MENU_batCal,
			UI_MENU_crossfeed,
			UI_MENU_gtuner,
			UI_MENU_songmap,
			UI_MENU_metro,
			UI_MENU_spectrum,
			UI_MENU_lyrics,
			UI_MENU_cover
};

// Menu code index table.
int			MENUCODE_IDX[] =
{
			AUTOFF_CODE,
			BACKLIGHT_CODE,
			BKPKSWAP_CODE,
			BKPKSWAP_CODE,
			CONTRAST_CODE,
			DATETIME_CODE,
			DBRECORDINFO_CODE,
			EQMENU_CODE,
			HISIMENU_CODE,
			MAINMENU_CODE,
			MYFIMENU_CODE,
			MYFIMENU_CODE,
			MYFIMENU_CODE,
			MYFIMENU_CODE,
			PRESETREVIEW_CODE,
			PROPERTIES_CODE,
			RECQUALITY_CODE,
			REPEAT_CODE,
			EQMENU_CODE,
			SETTINGS_CODE,
			SHUFFLE_CODE,
			SYNCLOG_CODE,
			
			#ifdef DJ_SUPPORT
			DJMENU_CODE,
			#endif
			
			#ifdef M3U_SUPPORT
			PLAYQMENU_CODE,
			#endif
			
			#ifdef SP_SUPPORT
			AUDIOMENU_CODE,
			#endif

			DIAGNOSIS_CODE,
			DIAG_HDD_CODE,
			DIAG_NAND_CODE,
			BKPKSWAP_CODE,		// bobris: lock switch (in the backpack swap overlay).
			BKPKSWAP_CODE,		// bobris: Xtra Gear menus, same overlay.
			BKPKSWAP_CODE,
			BKPKSWAP_CODE,
			BKPKSWAP_CODE,
			BKPKSWAP_CODE,
			BKPKSWAP_CODE,		// bobris: play cache.
			BKPKSWAP_CODE,		// bobris: HiSi key.
			BKPKSWAP_CODE,		// bobris: tools.
			BKPKSWAP_CODE,		// bobris: battery display.
			BKPKSWAP_CODE,		// bobris: charger.
			BKPKSWAP_CODE,		// bobris: battery cal.
			BKPKSWAP_CODE,		// bobris: crossfeed.
			BKPKSWAP_CODE,		// bobris: guitar tuner.
			BKPKSWAP_CODE,		// bobris: song map.
			BKPKSWAP_CODE,		// bobris: metronome.
			BKPKSWAP_CODE,		// bobris: spectrum.
			BKPKSWAP_CODE,		// bobris: lyrics.
			BKPKSWAP_CODE		// bobris: cover.
};

// User interface globals.
st_UI		Ui;

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_MSF_goup, ".sram3_resident")
///
/// Function serves as the special go-up menu handle, returns the menu
/// by one level up.
///
/// @param msgIN
///			Input message from UI.
/// @return
///			Next UI state.
///
STATE UI_MSF_goup( st_MSG * msgIN ){return S_MENU;}

#pragma CODE_SECTION(UI_MSF_stay, ".sram3_resident")
///
/// Function serves as the special stay menu handle, stays in current menu.
///
/// @param msgIN
///			Input message from UI.
/// @return
///			Next UI state.
///
STATE UI_MSF_stay( st_MSG * msgIN ){return S_MENU_STAY;}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
