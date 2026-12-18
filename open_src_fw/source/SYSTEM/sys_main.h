/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// Operating system support module C header file.
///
/// <B>REVISION</B>
/// @li 09/26/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/13/2004 M.GAO	<br>
///		Added powerup sequence completion flag.
/// @li 01/19/2004 M.GAO	<br>
///		Fixed CLOCK_OUT macro definition to reflect where macro
///		gets called.
/// @li 01/26/2004 M.GAO	<br>
///		Fixed flag typo for DIAGNOSIS mode.
/// @li 02/02/2004 M.GAO	<br>
///		Added low battery flag definition.
/// @li 02/09/2004 M.GAO	<br>
///		Added macro to preserve random pattern.
/// @li 03/04/2004 M.GAO	<br>
///		Added macro to report audio interface pause info.
/// @li 03/22/2004 M.GAO	<br>
///		Disable interrupt when updating SWT, padding EQ structure on
///		long word boundary.
/// @li 03/24/2004 M.GAO	<br>
///		Added audio preset record checksum support.
/// @li 03/29/2004 M.GAO	<br>
///		Added DJ parameter to system parameter block.
///
	
#ifndef SYS_MAIN__H
#define SYS_MAIN__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "stdio.h"
#include "stdlib.h"
#include "../ctype.h"
#include "../c54regs.h"
#include "../feature.h"
#include "../db/db.h"
#include "sys_param.h"

/*-- SHARED DEFINITIONS -----------------------------------------------------*/
#define  MIN_STATION 875
#define  MAX_STATION 1079

///
/// Reserve 4MB for system usage.
#define DISK_RESERVED_SPACE	(4000000L/1024L) 

///
/// System kernel state definition.
typedef enum
{
	K_IDLE,
	K_WAIT_IDLE
} KSTATE;

///
/// Various task enumeration for creation.
typedef enum
{
	DDT_STARTUP,
	DDT_SHUTDOWN,
	DDT_SYNCDB,
	DDT_SAVENAND,
	DDT_RESTORENAND,
	DDT_2SYNC,
	DDT_AFTERSYNC,
	DDT_DIAG_FORMATNAND,
	DDT_DIAG_REVIVENAND,
	DDT_DIAG_FORMATHDD,

	#ifdef SP_SUPPORT
	DDT_PROFILER,
	#endif

	DECODER_TASKS,
	ENCODER_TASKS
} DDT_HDL;


// Various system global status flag1 bit definitions.
#define F_SYS_PLAYACTIVE			0x0001
#define F_SYS_PRESETABLE			0x0002
#define F_SYS_AUDIOPAUSED			0x0004
#define F_SYS_POWERPLUGGED			0x0008
#define F_SYS_DIAGNOSISMODE			0x0010
#define F_SYS_USBENABLED			0x0020
#define F_SYS_DECODERTASKCREATED	0x0040
#define F_SYS_AUDIOACTIVE			0x0080
#define F_SYS_RADIOACTIVE			0x0100
#define F_SYS_RECORDACTIVE			0x0200
#define F_SYS_BKPKSWAPPENDING		0x0400
#define F_SYS_NANDBAKDONE			0x0800
#define F_SYS_BKPKNEWPAIR			0x1000
#define F_SYS_NANDRESTOREFAILED		0x2000
#define F_SYS_SYNCDBNEEDED			0x4000
#define F_SYS_KBDENABLED			0x8000

#define SYS_isUsbEnabled()		(sysFlag1 &   F_SYS_USBENABLED)
#define SYS_usbEnabled()		{sysFlag1 |=  F_SYS_USBENABLED;}
#define SYS_usbDisabled()		{sysFlag1 &= ~F_SYS_USBENABLED;}

#define SYS_isSyncDbNeeded()	(sysFlag1 &   F_SYS_SYNCDBNEEDED)
#define SYS_syncDbNeeded()		{sysFlag1 |=  F_SYS_SYNCDBNEEDED;}
#define SYS_syncDbNotNeeded()	{sysFlag1 &=  ~F_SYS_SYNCDBNEEDED;}

#define SYS_isBkpkNewPair()		(sysFlag1 &   F_SYS_BKPKNEWPAIR)
#define SYS_bkpkNewPair()		{sysFlag1 |=  F_SYS_BKPKNEWPAIR;}
#define SYS_bkpkNotNewPair()	{sysFlag1 &=  ~F_SYS_BKPKNEWPAIR;}

#define SYS_isNandBakDone()		(sysFlag1 &   F_SYS_NANDBAKDONE)
#define SYS_nandBakDone()		{sysFlag1 |=  F_SYS_NANDBAKDONE;}
#define SYS_nandBakNotDone()	{sysFlag1 &=  ~F_SYS_NANDBAKDONE;}

#define SYS_isNandRestoreFailed()	(sysFlag1 &   F_SYS_NANDRESTOREFAILED)
#define SYS_nandRestoreFailed()	 	{sysFlag1 |=  F_SYS_NANDRESTOREFAILED;}
#define SYS_nandRestoreNotFailed() 	{sysFlag1 &=  ~F_SYS_NANDRESTOREFAILED;}

#define SYS_isBkpkSwapPending()  (sysFlag1 &   F_SYS_BKPKSWAPPENDING)
#define SYS_bkpkSwapPending() 	 {sysFlag1 |=  F_SYS_BKPKSWAPPENDING;}
#define SYS_bkpkSwapNotPending() {sysFlag1 &= ~F_SYS_BKPKSWAPPENDING;}

#define SYS_isDiagnosisMode()	(sysFlag1 &   F_SYS_DIAGNOSISMODE)
#define SYS_diagnosisMode()		{sysFlag1 |=  F_SYS_DIAGNOSISMODE;}
#define SYS_notDiagnosisMode()	{sysFlag1 &= ~F_SYS_DIAGNOSISMODE;}

#define SYS_isAudioPaused()		(sysFlag1 &   F_SYS_AUDIOPAUSED)
#define SYS_audioPaused()		{sysFlag1 |=  F_SYS_AUDIOPAUSED;}
#define SYS_audioNotPaused()	{sysFlag1 &= ~F_SYS_AUDIOPAUSED;}
#define SYS_toggleAudioPaused()	{sysFlag1 ^=  F_SYS_AUDIOPAUSED;}

#define SYS_isPlayActive() 		(sysFlag1 &   F_SYS_PLAYACTIVE)
#define SYS_playActive()		{sysFlag1 |=  (F_SYS_PLAYACTIVE|F_SYS_AUDIOACTIVE);}
#define SYS_playNotActive()		{sysFlag1 &= ~(F_SYS_PLAYACTIVE|F_SYS_AUDIOACTIVE);}

#define SYS_isRecordActive() 	(sysFlag1 &   F_SYS_RECORDACTIVE)
#define SYS_recordActive()		{sysFlag1 |=  F_SYS_RECORDACTIVE;SYS_usbDisabled();}
#define SYS_recordNotActive()	{sysFlag1 &= ~F_SYS_RECORDACTIVE;SYS_usbEnabled();}

#define SYS_isRadioActive() 	(sysFlag1 &   F_SYS_RADIOACTIVE)
#define SYS_radioActive()		{sysFlag1 |=  (F_SYS_RADIOACTIVE|F_SYS_AUDIOACTIVE);}
#define SYS_radioNotActive()	{sysFlag1 &= ~(F_SYS_RADIOACTIVE|F_SYS_AUDIOACTIVE);}

#define SYS_isPresetable()		(sysFlag1 &   F_SYS_PRESETABLE)
#define SYS_presetable()		{sysFlag1 |=  F_SYS_PRESETABLE;}
#define SYS_notPresetable()		{sysFlag1 &= ~F_SYS_PRESETABLE;}

#define SYS_isAudioActive() 	(sysFlag1 &   F_SYS_AUDIOACTIVE)
#define SYS_audioActive()		{sysFlag1 |=  F_SYS_AUDIOACTIVE;}
#define SYS_audioNotActive()	{sysFlag1 &= ~(F_SYS_AUDIOACTIVE|F_SYS_PLAYACTIVE|F_SYS_RADIOACTIVE|\
												F_SYS_RECORDACTIVE|F_SYS_PRESETABLE);}

#define SYS_isPowerPlugged() 	(sysFlag1 &   F_SYS_POWERPLUGGED)
#define SYS_powerPlugged()		{sysFlag1 |=  F_SYS_POWERPLUGGED;}
#define SYS_powerNotPlugged()	{sysFlag1 &= ~F_SYS_POWERPLUGGED;}

#define SYS_isKbdEnabled() 		(sysFlag1 &   F_SYS_KBDENABLED)
#define SYS_kbdEnabled()		{sysFlag1 |=  F_SYS_KBDENABLED;}
#define SYS_kbdDisabled()		{sysFlag1 &= ~F_SYS_KBDENABLED;}

#define SYS_isDecoderTaskCreated()  (sysFlag1 &   F_SYS_DECODERTASKCREATED)
#define SYS_decoderTaskCreated()	{sysFlag1 |=  F_SYS_DECODERTASKCREATED;}
#define SYS_decoderTaskNotCreated() {sysFlag1 &= ~F_SYS_DECODERTASKCREATED;}

// Various system global status flag2 bit definitions.
#define F_SYS_WASFROMHISI			0x0001
#define F_SYS_USB20PLUGGED			0x0002
#define F_SYS_UNABLE2MOUNTHDD		0x0004
#define F_SYS_NORMALPOWERUP			0x0008
#define F_SYS_HISIPOWERUP			0x0010
#define F_SYS_POWERUPSEQUENCEDONE	0x0020
#define F_SYS_LOWBATTERY			0x0040
#define F_SYS_USESAVEDRANDOMPATTERN 0x0080
#define F_SYS_ENHANCEDMYFI			0x0100
#define F_SYS_NEUROSPRO				0x0200
#define F_SYS_BAT_DEAD				0x0400
#define F_SYS_FORCEMEDIAFORMAT		0x0800
#define F_SYS_BATTERYANIMATION		0x1000

#define SYS_isBatteryAnimation() 	(sysFlag2 &   F_SYS_BATTERYANIMATION)
#define SYS_batteryAnimation()		{sysFlag2 |=  F_SYS_BATTERYANIMATION;}
#define SYS_notBatteryAnimation()	{sysFlag2 &= ~F_SYS_BATTERYANIMATION;}

#define SYS_isForceMediaFormat() (sysFlag2&   F_SYS_FORCEMEDIAFORMAT)
#define SYS_forceMediaFormat()	{sysFlag2 |=  F_SYS_FORCEMEDIAFORMAT;}

#define SYS_isBatDead()			(sysFlag2 &   F_SYS_BAT_DEAD)
#define SYS_batDead()			{sysFlag2 |=  F_SYS_BAT_DEAD;}

#define SYS_isEnhancedMyfi()	(sysFlag2 &   F_SYS_ENHANCEDMYFI)
#define SYS_enhancedMyfi()		{sysFlag2 |=  F_SYS_ENHANCEDMYFI;}

#define SYS_isNeurosPro()		(sysFlag2 &   F_SYS_NEUROSPRO)
#define SYS_neurosPro()			{sysFlag2 |=  F_SYS_NEUROSPRO;}

#define SYS_isUseSavedRandomPattern()	(sysFlag2 &   F_SYS_USESAVEDRANDOMPATTERN)
#define SYS_useSavedRandomPattern()		{sysFlag2 |=  F_SYS_USESAVEDRANDOMPATTERN;}
#define SYS_notUseSavedRandomPattern() 	{sysFlag2 &= ~F_SYS_USESAVEDRANDOMPATTERN;}

#define SYS_isLowBattery()		(sysFlag2 &   F_SYS_LOWBATTERY)
#define SYS_lowBattery()		{sysFlag2 |=  F_SYS_LOWBATTERY;}
#define SYS_notLowBattery()		{sysFlag2 &= ~F_SYS_LOWBATTERY;}

#define SYS_isPowerupSequenceDone() (sysFlag2 &   F_SYS_POWERUPSEQUENCEDONE)
#define SYS_powerupSequenceDone() 	{sysFlag2 |=  F_SYS_POWERUPSEQUENCEDONE;}

#define SYS_isNormalPowerup()	(sysFlag2 &   F_SYS_NORMALPOWERUP)
#define SYS_normalPowerup()		{sysFlag2 |=  F_SYS_NORMALPOWERUP;}
#define SYS_notNormalPowerup()	{sysFlag2 &= ~F_SYS_NORMALPOWERUP;}

#define SYS_isHisiPowerup()		(sysFlag2 &   F_SYS_HISIPOWERUP)
#define SYS_hisiPowerup()		{sysFlag2 |=  F_SYS_HISIPOWERUP;}
#define SYS_notHisiPowerup()	{sysFlag2 &= ~F_SYS_HISIPOWERUP;}

#define SYS_isUnable2MountHDD() (sysFlag2 &   F_SYS_UNABLE2MOUNTHDD)
#define SYS_unable2mountHDD()	{sysFlag2 |=  F_SYS_UNABLE2MOUNTHDD;}

#define SYS_isUsb20Plugged()	(sysFlag2 &   F_SYS_USB20PLUGGED)
#define SYS_usb20Plugged()		{sysFlag2 |=  F_SYS_USB20PLUGGED;}
#define SYS_usb20Unplugged()	{sysFlag2 &= ~F_SYS_USB20PLUGGED;}

#define SYS_wasFromHisi()		(sysFlag2 &   F_SYS_WASFROMHISI)
#define SYS_fromHisi()			{sysFlag2 |=  F_SYS_WASFROMHISI;}
#define SYS_fromRecording()		{sysFlag2 &= ~F_SYS_WASFROMHISI;}

///
/// Preset type enumeration definition.
typedef enum 
{
	PRESET_RADIO,
	PRESET_AUDIO,
	PRESET_SONGS,
	PRESET_PLAYLIST,
	PRESET_ARTIST,
	PRESET_ALBUM,
	PRESET_GENRE,
	PRESET_RECORDINGS,
	PRESET_PLAYQ,
	PRESET_Invalid
} PRESET_TYPE;


///
/// System synclog structure definitions.
typedef struct 
{
	int		pending;
	int		completed;
	int 	failed;
} st_SYNCLOG;

#define EQBAR_MAXNUM			5
#define EQ_DEFAULTVALUE			15
///
/// EQ structure definition.
typedef struct
{
	int     eqBands[6][EQBAR_MAXNUM];
	int		curEqIdx;
	int 	dummyPad;
} st_EQ;

typedef struct
{
	int station;			///< Preset FM radio station
} st_RADIOPRESET;

typedef struct
{
	ULONG		fptr;		///< Bookmark file position.
	DB_FIELDIDX fldIdx;		///< Active audio DB field index.
	DB_ENTRY	fldEntry;	///< Active audio DB field entry.
	DB_ENTRY 	dbEntry;	///< Active audio DB entry.
	DB_ID		dbId;		///< Active audio DB ID.
} st_AUDIOPRESET;

///
/// System preset info structure definition.
/// NOTE: Do NOT modify this structure before checking 
///			the preset management module, otherwise the 
///			checksum might be broken.
typedef struct 
{
	union
	{
		st_AUDIOPRESET audio;
		st_RADIOPRESET radio;
	} share;
	PRESET_TYPE			type;		///< type.
	USHORT				chksum;		///< checksum.
} st_PRESET;

///
/// Player global parameter data structure definition.
typedef struct 
{
	/****************************************************************/
	/* Following parameters will be saved into EEPROM. */
	int		autoOffTime;	///< Device auto off time.
	int		backlight;		///< LCD backlight control.
	int		contrast;		///< LCD contrast control. 
	int		myfiMode;		///< MyFi function control. 
	int		myfiQuality;	///< MyFi quality specifier. 
	int		myfiChannel;	///< Active MyFi channel, in 100KHz. 
	int		shuffle;		///< shuffle.
	int		repeat;			///< repeat.
	int     micGain;		///< Mic recording gain.
	int		volume;			///< Device volume. 
	int		recQuality;		///< Recorder quality. 
	int		station;		///< Active radio station, in 100KHz. 
	int     bkpkSwap;		///< Backpack swap controls.
	int 	gain;			///< Recorder gain. 
	int		myfiGain;		///< MyFi gain, 1dB increments, 0 = 0dB gain.
	int		year;			///< Year code.
	int		randomPattern;	///< Saved random mode pattern.
	int 	sleepTimer;		///< System sleep timer startup value.
	int		sleepCount;		///< System sleep count down timer.
	st_SYNCLOG 	synclog;	///< Sync log.
	int		speed;			///< DJ playback speed.
	/*****************************************************************/
	long	memSync;		///< Disk space after pending sync.
	int		lockSwitch;		///< bobris: 1 = lock switch works, 2 = ignored, 3 = keeps the backlight on (bobris).
	int		scrollWrap;		///< bobris: 1 = lists wrap around (2.23 behaviour), 2 = stop at ends.
	int		fmStep;			///< bobris: FM tuning step, 1 = 100 kHz, 2 = 200 kHz (odd channels).
	int		autoscanMute;	///< bobris: 1 = headphones muted during NeuroCast autoscan, 2 = not.
	int		highlight;		///< bobris: Now Playing top line, 1 = song title, 2 = artist (2.23).
	int		playCache;		///< bobris: 1 = NAND play cache (2.23), 2 = read straight from the disk.
	int		hisiKey;		///< bobris: 1 = one HiSi press records, 2 = off (a double press records).
	int		busSpeed;		///< bobris: unused since bobris9 (bus always Fastest); kept for the params layout.
	int		batDisplay;		///< bobris: status bar battery, 1 = icon (2.23), 2 = voltage, 3 = percent.
	int		charger;		///< bobris: 1 = detect the charger (2.23), 2 = ignore the plug sense.
	int		calRaw1;		///< bobris: Battery Cal point 1: raw reading (V * 4096), 0 = unset.
	int		calTrue1;		///< bobris: Battery Cal point 1: real voltage (V * 4096).
	int		calRaw2;		///< bobris: Battery Cal point 2: raw reading.
	int		calTrue2;		///< bobris: Battery Cal point 2: real voltage.
	int		crossfeed;		///< bobris: headphone crossfeed, 1 = off, 2 = low, 3 = high.
} st_SYSPARAM;

///
/// Player global parameter data structure definition 2.
/// Following parameters will be saved in NAND flash.
typedef struct
{
	st_EQ		eq;			          ///< Active EQs.
	st_PRESET 	preset[6];	          ///< Preset info, the first one contains auto resume info.
	UINT		audioPresetChksum[6]; ///< Preset audio record checksum.
} st_NDSYSPARAM;

// System kernel function handle.
typedef KSTATE 		(* KSFHDL)		( st_MSG *);

#define SYS_BGDPRI		(2) /* Background task priority. */
#define SYS_DECPRI()	TSK_setpri(TSK_self(), TSK_getpri(TSK_self())-1)
#define SYS_INCPRI() 	TSK_setpri(TSK_self(), TSK_getpri(TSK_self())+1)
#define SYS_SETPRI(p) 	TSK_setpri(TSK_self(), (p))

/*-- GLOBAL DATA OBJECT REFERENCE -------------------------------------------*/

extern unsigned long		sysCacheSecNum;
extern unsigned long		sysCacheStartSec;
extern unsigned long		sysCacheEndSec;
#define SYS_cacheSecNum()		(sysCacheSecNum)
#define SYS_cacheStartSec() 	(sysCacheStartSec)
#define SYS_cacheEndSec() 		(sysCacheEndSec)
#define SYS_nextCacheSec(sec)	(((sec)==sysCacheEndSec)? sysCacheStartSec:(sec)+1)
extern unsigned int		sysFlag1;
extern unsigned int		sysFlag2;
extern st_SYSPARAM		sysParam;
extern st_NDSYSPARAM	nandSysParam;

extern TSK_Obj TSK_sys;

extern TSK_Handle TSK_battery;
extern TSK_Handle TSK_cache;
extern TSK_Handle TSK_diskdb;
extern TSK_Handle TSK_kbd;	 
extern TSK_Handle TSK_lcd;
extern TSK_Handle TSK_media;
extern TSK_Handle TSK_ui;
extern TSK_Handle TSK_uichild;
extern TSK_Handle TSK_uiparent;

extern LCK_Obj 				LCK_diskdb;
#define DISKDB_lock(tick)	LCK_pend(&LCK_diskdb, tick)
#define DISKDB_unlock()		LCK_post(&LCK_diskdb)

#define SYS_autoResumePlayEnable()	TMR_create(TMR_RESUMEPLAY, 1000, TRESUMEPLAY, 0, NO_RELOAD)
#define SYS_autoResumePlayDisable() TMR_delete(TMR_RESUMEPLAY)
#define SYS_autoResumePlayReset() 	TMR_reset(TMR_RESUMEPLAY)

#define SYS_isMyFiOff()	(1 == sysParam.myfiMode)

/// bobris: lock switch disabled in Settings (for a worn, flaky switch);
/// bobris: also when it only keeps the backlight on (it never locks then).
#define SYS_isLockSwitchIgnored()	(1 != sysParam.lockSwitch)
/// bobris: Lock Switch = Backlight: in the lock position the light stays on.
#define SYS_isLockSwitchLight()		(3 == sysParam.lockSwitch)
extern int	SYS_lockLight;			///< bobris: the lock switch holds the backlight on now

/// bobris "Xtra Gear" options (after the 2.26-os community firmware).
#define SYS_isScrollWrapOff()		(2 == sysParam.scrollWrap)
#define SYS_isFmStep200k()			(2 == sysParam.fmStep)
#define SYS_isAutoscanMute()		(1 == sysParam.autoscanMute)
#define SYS_isHighlightSongs()		(1 == sysParam.highlight)
#define SYS_isPlayCacheOff()		(2 == sysParam.playCache)
#define SYS_isHisiRecord()			(1 == sysParam.hisiKey)
#define BUSSPEED_MAX				4
#define SYS_isBatteryIcon()			((sysParam.batDisplay < 2) || (sysParam.batDisplay > 3))
#define BAT_TEXT_UPDT				0x1235	// SBATLEVEL_UPDT data: draw voltage/percent
#define SYS_isChargerIgnored()		(2 == sysParam.charger)

#define DROM_SWITCH(s) {asm(" SSBX INTM");    \
						if(s){PMST &= ~0x0008; SWWSR |=  0x0E00;}\
						else {PMST |=  0x0008; SWWSR &= ~0x0E00;}\
						asm(" RSBX INTM");    \
						asm(" nop"); asm(" nop"); asm(" nop");}

#define SYS_breakPreset(ii) {nandSysParam.preset[ii].chksum = 0xffff;}

extern USHORT softWdt;
extern USHORT swWdtEnabled;
// One second software watch dog timer.
#define SYS_swWdtEnable()		{asm(" SSBX INTM"); swWdtEnabled = 1; asm(" RSBX INTM");}
#define SYS_swWdtDisable()		{asm(" SSBX INTM"); swWdtEnabled = 0; softWdt = 0; asm(" RSBX INTM");}
#define SYS_swWdtTick()			{asm(" SSBX INTM"); if(swWdtEnabled) softWdt++; asm(" RSBX INTM");}
#define SYS_swWdtReset()		{asm(" SSBX INTM"); softWdt = 0; asm(" RSBX INTM");}
#define SYS_isWatchDogSlept(t)	(softWdt > (t))

#define SYS_NAND_DBMOD_2HDD_PENDING()	{	USHORT ii;							\
											SYS_getParams(HDD_DB_STATUS, &ii);	\
											ii &= ~SP_HDS_HDDSYNCED;			\
											SYS_setParams(HDD_DB_STATUS, &ii);}
#define SYS_NAND_DBMOD_2HDD_SYNCD()		{	USHORT ii;							\
											SYS_getParams(HDD_DB_STATUS, &ii);	\
											ii |=  SP_HDS_HDDSYNCED;			\
											SYS_setParams(HDD_DB_STATUS, &ii);}

#define SYS_NAND_CONTENTS_CHANGED()		{	USHORT ii;							\
											ii = (SP_NDC_CHANGED|SP_NDC_BUPPENDING);\
											SYS_setParams(NAND_DB_CONTENTS, &ii);}

#if 0 // DEBUG PURPOSE
#define SYS_CLOCKOUTNEEDED()	{	asm(" SSBX INTM");    	\
									BSCR |= 0x6000; 		\
									CPY_SWWSR = 0x07838; 	\
									SWCR = 1;				\
									if(*(int *)TSK_getenv(TSK_self()))\
									{SWWSR = 0x7838;}		\
									else{SWWSR = 0x7038;}	\
									asm(" nop"); 			\
									asm(" nop"); 			\
									asm(" nop");			\
									asm(" RSBX INTM"); }

#define SYS_CLOCKOUTNOTNEEDED()	{	asm(" SSBX INTM");    	\
									BSCR &= 0x9FFF; 		\
									CPY_SWWSR = 0x07838; 	\
									SWCR = 1;				\
									if(*(int *)TSK_getenv(TSK_self()))\
									{SWWSR = 0x7838;}		\
									else{SWWSR = 0x7038;}	\
									asm(" nop"); 			\
									asm(" nop"); 			\
									asm(" nop");			\
									asm(" RSBX INTM"); }
#else											
#define SYS_CLOCKOUTNEEDED()	{	asm(" SSBX INTM");    	\
									BSCR |= 0x6000; 		\
									CPY_SWWSR = 0x04420; 	\
									SWCR = 0;				\
									if(*(int *)TSK_getenv(TSK_self()))\
									{SWWSR = 0x4420;}		\
									else{SWWSR = 0x4020;}	\
									asm(" nop"); 			\
									asm(" nop"); 			\
									asm(" nop");			\
									asm(" RSBX INTM"); }

#define SYS_CLOCKOUTNOTNEEDED()	{	asm(" SSBX INTM");    	\
									BSCR &= 0x9FFF; 		\
									CPY_SWWSR = 0x07800|SYS_swwsrProg; \
									SWCR = 1;				\
									if(*(int *)TSK_getenv(TSK_self()))\
									{SWWSR = 0x7800|SYS_swwsrProg;}	\
									else{SWWSR = 0x7000|SYS_swwsrProg;}	\
									asm(" nop"); 			\
									asm(" nop"); 			\
									asm(" nop");			\
									asm(" RSBX INTM"); }
#endif
/// bobris: program-space bits of SWWSR (XPA and both program fields) for
/// bus speed; 0x0038 is the 2.23 value. See SYS_setBusSpeed.
extern int SYS_swwsrProg;
/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/
void 		SYS_main(void);
void 		SYS_setBusy(void);
void 		SYS_clearBusy(void);
void 		SYS_createResidentTask(void);
void 		SYS_createDecoderTask(void);
void 		SYS_createEncoderTask(void);
void 		SYS_loadParams(void);
void		SYS_validateParams(void);	
void 		SYS_validateEqParams(void);	
void		SYS_loadDefaultEq(void);
void 		SYS_saveParams(void);
void		SYS_setBusSpeed(int);
void 		SYS_defaultParams(void);
void		SYS_autoffEnable(void);
void 		SYS_autoffDisable(void);
void		SYS_autoffReset(void);
BOOL		SYS_deleteDiskDbTask(USHORT);
void 		SYS_createDiskDbTask(DDT_HDL);
void 		SYS_diskDbInit(void);

void		SYS_reboot(int);

KSTATE		SYS_SF_idle(st_MSG *);
KSTATE		SYS_SF_waitIdle(st_MSG *);

void 		SYS_checkRegistration(void);
BOOL		SYS_regist(void);

void 		SYS__createDiskDbTask(DDT_HDL);

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* SYS_MAIN__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

