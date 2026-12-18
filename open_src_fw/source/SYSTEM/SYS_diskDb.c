/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides system disk/DB startup/shutdown support.
///
/// <B>REVISION</B>
/// @li 10/30/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/12/2004 M.GAO	<br>
///		turn off time/alarm interrupt when power off, and this
///		mystically fixed the 2.0 backpack problems.
/// @li 01/13/2004 M.GAO	<br>
///		Added code to recycle HDD power before trying to power up.
/// @li 01/15/2004 M.GAO	<br>
///		Backdoor to copy firmware from HDD to NAND to support manual
///		firmware upgrade with 2.0 USB interface.
/// @li 01/27/2004 M.GAO	<br>
///		Reserve first 2 sectors in cache to store away controls.
/// @li 02/09/2004 M.GAO	<br>
///		Added Neuros registration support.
/// @li 03/12/2004 M.GAO	<br>
///		Clear pending log after sync.
/// @li 03/19/2004 M.GAO	<br>
///		Blink HiSi LED for HDD fatal error.
/// @li 03/24/2004 M.GAO	<br>
///		Added audio preset record checksum support.
/// @li 03/25/2004 M.GAO	<br>
///		Task handle shall NOT be re-initialized when diskDb module is reloaded.
/// @li 04/27/2004 M.GAO    <br>
///     Create EAR by default to support NSM.
/// @li 05/05/2004 M.GAO	<br>
///		Added HDD media format support.
/// @li 05/17/2004 M.GAO	<br>
///		Added NAND test code.
/// @li 05/24/2004 M.GAO	<br>
///		Merge in self-profiler support.
/// @li 06/08/2004 M.GAO	<br>
///		Added DB backup support.
/// @li 07/06/2004 M.GAO	<br>
///		Auto-recovery of recordings.
///
/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "sys_hardware.h"
#include "sys_main.h"
#include "sys_led.h"
#include "sys_clock.h"
#include "rtc_inc.h" 
#include "../db/db.h"
#include "../message/message.h"
#include "../generic/eeprom.h"
#include "sys_assert.h"
#include "sys_param.h"
#include "../ui/ui.h"
#include "../usb/usb.h"
#include "../audio/audio.h"
#include "../ui/m3u.h"
#include "../profiler/profiler.h"
#include "../encoder/encoder.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
#define _BUP_AUDIO 		1
#define _BUP_PCAUDIO	2
#define _BUP_IDEDHISI	4
#define _BUP_UNIDEDHISI	8
#define _BUP_FAILEDHISI	16
// bobris (as in 2.28): the HiSi databases are no longer used.
#define _BUP_ALL 		(_BUP_AUDIO|_BUP_PCAUDIO)


//#define STK_DISKDB		4096
#define STK_DISKDB			0x7000
#define HUGE_BUF			(STK_DISKDB-4096+256) // has to be 256 aligned.

static int _defaultDB(unsigned short *, unsigned short);
static BOOL _hddSetup(void);

static BOOL _restoreDb(int, unsigned short *, unsigned short);
static BOOL _restoreSubDb(const char *, unsigned short *, unsigned short);
static BOOL _backupDb(unsigned short *, unsigned short);
static BOOL _backupSubDb(const char *, unsigned short *, unsigned short);

static void SYS_startupTask(void);
static void SYS_shutdownTask(void);
static void SYS_saveNandTask(void);
static void SYS_restoreNandTask(void);
static void SYS_syncDbTask(void);
static void SYS_2syncTask(void);
static void SYS_afterSyncTask(void);
static void SYS_diagFormatHddTask(void);
static void SYS_diagFormatNandTask(void);
static void SYS_diagReviveNandTask(void);
static void SYS_finishUpFile(void);

static void _readHDDSN(USHORT *);
static void _createVersionFile(void);
static BOOL _createCacheFile(void);
static BOOL _cmpSerialNumber(unsigned short *, unsigned short *, unsigned short);
static void _endOfDiskDbTask(void);
static BOOL _compare2createFile(const char*,const char*,const char*,unsigned short);

/*-- STATIC DATA ------------------------------------------------------------*/
#pragma DATA_SECTION(STK_diskdb,  ".stk_diskdb")
int 		STK_diskdb[STK_DISKDB];
TSK_Handle 	TSK_diskdb;	 

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(SYS_createDiskDbTask, ".sram0_resident")
///
/// Function sends out system message to create a disk DB task.
/// 
/// @param ddtHdl
///			Disk DB task handle ID.
///
void SYS_createDiskDbTask( DDT_HDL ddtHdl )
{	
	// Shut down playback.
	if(SYS_isPlayActive())
	{
		AUDIO_queryIdle();
		mMSG_send(uiParentMsgQ, SYS_MSG_ID, SSTATE_END, DONTCARE, SYS_FOREVER);
		AUDIO_waitIdle(SYS_FOREVER);
	}
	mMSG_send(sysMsgQ, SYS_MSG_ID, SCREATETASK, ddtHdl, SYS_FOREVER);
}

#pragma CODE_SECTION(SYS_diskDbInit, ".sram0_resident")
///
/// Function initializes diskDB module at power up.
///
void SYS_diskDbInit(void)
{
	TSK_diskdb 	= NULL;	 
}


#pragma CODE_SECTION(SYS__createDiskDbTask, ".diskdb_code")
///
/// Function creates various disk DB tasks.
///
/// @param hdl
///			Disk DB task handle ID.
///
void SYS__createDiskDbTask( DDT_HDL hdl )
{
	TSK_Attrs 	tskAttr = TSK_ATTRS;
	Fxn			fxn;
	
	DISKDB_lock(SYS_FOREVER);
	SYS_setBusy();
	
	tskAttr.priority 	= 2;
	tskAttr.stack    	= &STK_diskdb[0];
	DROM_SWITCH(ENV_idata);
	SYS_initStack(STK_diskdb, STK_DISKDB);
	tskAttr.stacksize	= STK_DISKDB;
	tskAttr.environ  	= &ENV_idata;
	switch(hdl)
	{
		case DDT_STARTUP:   		fxn = (Fxn)SYS_startupTask;			break;
		case DDT_SHUTDOWN:  		fxn = (Fxn)SYS_shutdownTask;		break;
		case DDT_SAVENAND:			fxn = (Fxn)SYS_saveNandTask;		break;
		case DDT_RESTORENAND:		fxn = (Fxn)SYS_restoreNandTask;		break;
		case DDT_SYNCDB:			fxn = (Fxn)SYS_syncDbTask;			break;
		case DDT_2SYNC:	    		fxn = (Fxn)SYS_2syncTask;			break;
		case DDT_AFTERSYNC: 		fxn = (Fxn)SYS_afterSyncTask;		break;
		case DDT_DIAG_FORMATNAND:	fxn = (Fxn)SYS_diagFormatNandTask;	break;
		case DDT_DIAG_REVIVENAND:	fxn = (Fxn)SYS_diagReviveNandTask;	break;
		case DDT_DIAG_FORMATHDD:	fxn = (Fxn)SYS_diagFormatHddTask;	break;
		#ifdef SP_SUPPORT
		case DDT_PROFILER:			fxn = (Fxn)PROFILER_main;			break;
		#endif
	}
	
	TSK_diskdb 		= TSK_create(fxn, &tskAttr);
	SYS_assert((UINT)TSK_diskdb, SYS_CREATEDISKDBTASK);
	
	DROM_SWITCH(ENV_idata);
}


#pragma CODE_SECTION(SYS_deleteDiskDbTask, ".sram0_resident")
///
/// Function deletes the initialization task.
///
/// @param tick
///			Tick to wait.
/// @return
///			TRUE if disk/DB is ready and task is deleted, otherwise FALSE.
///
BOOL SYS_deleteDiskDbTask( USHORT tick )
{
	if(FALSE == DISKDB_lock(tick)) return FALSE;
	DISKDB_unlock();
	if(TSK_diskdb)
	{
		TSK_delete(TSK_diskdb);
		TSK_diskdb = NULL;
	}	
	return TRUE;
}


#pragma CODE_SECTION(SYS_startupTask, ".diskdb_code")
// Function serves as the system disk/hardware initialization task handle. This
// task is responsible to mount disks and check backpack pair status.
static void SYS_startupTask( void )
{
	FAT_MOUNT_MSG 	ret;
	unsigned short  tmp;
	
	SYS_autoffDisable();
	CODEC_COOLDOWN();

	NAND_test();
	ret = FAT_mountDisk(DISK_D);
	if(ret!= FAT_MOUNT_SUCCESS)
	{
    	FAT_format(DISK_D, FAT_HIGH_LEVEL_FORMAT, 0);
    	ret = FAT_mountDisk(DISK_D);
    }
    if(ret!= FAT_MOUNT_SUCCESS) SYS_die(SYS_STARTUPTASK);
	
	// Restore NAND saved parameters.
	SYS_getParams(PRESET_CTL, &nandSysParam.preset);
	SYS_getParams(PRESET_CHKSUM, &nandSysParam.audioPresetChksum[0]);
	SYS_getParams(EQUALIZER_STORE, &nandSysParam.eq);
	SYS_validateEqParams();
	
	
	SYS_bkpkSwapNotPending();
	
	SYS_getParams(BACKPACK_TYPE, &tmp);
	if(tmp != SYS_bkpkType()) 
	{
		SYS_bkpkNewPair();
		tmp = SYS_bkpkType();
		SYS_setParams(BACKPACK_TYPE, &tmp);
	}
	else {SYS_bkpkNotNewPair();}
	

	// Check shutdown status.
	SYS_getParams(NEUROS_SHUTDOWN_STATUS, &tmp);
	if(tmp == NEUROS_UNNORMAL_SHUTDOWN) 
	{
		SYS_breakPreset(0);
		
		// Open up history to check if there is any pending actions.
		if(!SYS_isHDDpresent())	SYS_finishUpFile();
	}
					
	if(SYS_isHDDpresent())
	{
		// Recycle HDD power before proceeding.
		HDD_POWER_OFF();
		ret = FAT_mountDisk(DISK_C);
		if(ret!= FAT_MOUNT_SUCCESS)
		{
	    	if(FAT_MOUNT_MEDIA_FAILURE == ret)
	    	{
	    		// HDD Media mount failure.
	    		SYS_blinkLEDs(HISI_LED, 500, 10);
	    	}
	    	SYS_unable2mountHDD();
	    	_endOfDiskDbTask();
	    	return;
	    }

		if(tmp == NEUROS_UNNORMAL_SHUTDOWN) 
		{
			// Open up history to check if there is any pending actions.
			SYS_finishUpFile();
		}
	    
	    _hddSetup();
	}
    
    if(tmp != NEUROS_UNNORMAL_SHUTDOWN) 
	{
		tmp = NEUROS_UNNORMAL_SHUTDOWN;
		SYS_setParams(NEUROS_SHUTDOWN_STATUS, &tmp);
	}
	
    UI_rdSynclog();
    
	_endOfDiskDbTask();
}

#pragma CODE_SECTION(SYS_saveNandTask, ".diskdb_code")
// Function serves as the NAND backup task handle.
static void SYS_saveNandTask( void )
{
	File *			bakfp;
	unsigned long 	startSec;
	unsigned long 	secNum;
	char 			tmpdir[16];
	int				buf[256];
	
	SYS_nandBakNotDone();
	FAT_cd(strDISKC);
	GEN_readXstr((ULONG)text_NANDBAKFNAME, (USHORT *)tmpdir, 16);
	bakfp = FAT_fopen(tmpdir, wb);
	if(bakfp)
	{
		secNum   = Nand.nativeMaxAddr+1-(MEDIA_RSV_SEC_LEN+BOOTLOADER_SEC_LEN); 
		startSec = 0;
		while(secNum)
		{
			secNum--;
			if(FALSE == NAND_readSec(startSec++, (USHORT*)buf, FALSE)) break;
			if(256 != FAT_fwrite(bakfp, (USHORT*)buf, 256)) break;
		}
		FAT_fclose(bakfp);
		if(!secNum)
		{
			SYS_nandBakDone();
		}
	}	
		
	_endOfDiskDbTask();
}

#pragma CODE_SECTION(SYS_restoreNandTask, ".diskdb_code")
// Function serves as the NAND restore task handle.
static void SYS_restoreNandTask( void )
{
	File *			bakfp;
	unsigned long 	startSec;
	unsigned long 	secNum;
	char 			tmpdir[16];
	int				buf[256];
	
	SYS_nandRestoreFailed();
	SYS_syncDbNotNeeded();	
	FAT_cd(strDISKC);
	GEN_readXstr((ULONG)text_NANDBAKFNAME, (USHORT *)tmpdir, 16);
	bakfp = FAT_fopen(tmpdir, rb);
	if(bakfp)
	{
		secNum   = Nand.nativeMaxAddr+1-(MEDIA_RSV_SEC_LEN+BOOTLOADER_SEC_LEN); 
		startSec = 0;
		if((secNum<<8) >= bakfp->size)
		{
			// It _IS_ possible that after this unmount/mount cycle, the NAND
			// disk sector num decreases, but still we put them here to minimize
			// the possiblity that NAND gets formated but this restore 
			// procedure does not go through.
			FAT_unmountDisk(DISK_D);
			FAT_format(DISK_D, FAT_HIGH_LEVEL_FORMAT, 0);
			FAT_mountDisk(DISK_D);
			SYS_syncDbNeeded();
			
			while(secNum)
			{
				if(256 != FAT_fread(bakfp, (USHORT*)buf, 256)) break;
				else
				{
					if(FALSE == NAND_writeSec(startSec++, (USHORT*)buf, FALSE)) break;
					else secNum--;
				}
			}			
			if(!secNum)
			{
				unsigned short tmp;
				SYS_nandRestoreNotFailed();
				tmp = SP_NDC_BAKEDFROMHDD;
				SYS_setParams(NAND_DB_CONTENTS, &tmp);
				
				SYS_getParams(HDD_DB_STATUS, &tmp);
				tmp &= ~SP_HDS_NANDSYNCED;
				SYS_setParams(HDD_DB_STATUS, &tmp);
			}
			else
			{
				// Restore failed, reformat NAND and retore HDD support.
				FAT_unmountDisk(DISK_D);
				FAT_format(DISK_D, FAT_HIGH_LEVEL_FORMAT, 0);
				FAT_mountDisk(DISK_D);
				// GUI will be responsible to reinit NAND for HDD purpose.
			}
		}
		FAT_fclose(bakfp);
	}	
		
	_endOfDiskDbTask();
}

#pragma CODE_SECTION(SYS_syncDbTask, ".diskdb_code")
// Function serves as the NAND/HDD DB sync task handle.
static void SYS_syncDbTask( void )
{
	BOOL			cacheDB = FALSE;
	unsigned short	tmp;	
	char			tmpdir[16];
	unsigned short  buf[HUGE_BUF];

	if(SYS_isHDDpresent())
	{
		// Check to create NAND cache file, it may reformat the NAND disk.
		if(FALSE == _createCacheFile()) ;//return FALSE;
		cacheDB = TRUE;
	}
	
	if(!SYS_isBkpkNewPair())
	{
		if( (SYS_isHDDpresent())&&(!SYS_isBkpkSwapPending()) )
		{
			unsigned short tmp;
			SYS_getParams(HDD_DB_STATUS, &tmp);
			if( tmp&SP_HDS_NANDSYNCED) cacheDB = FALSE;		
		}
	}
	else
	{
		if(!SYS_isHDDpresent())
		{
			unsigned short tmp;
			// New NAND disk, was it just restored from HDD?
			SYS_getParams(NAND_DB_CONTENTS, &tmp);
			if(SP_NDC_BAKEDFROMHDD != tmp)
			{
				FAT_unmountDisk(DISK_D);
				FAT_format(DISK_D, FAT_HIGH_LEVEL_FORMAT, 0);
				FAT_mountDisk(DISK_D);
			}
			SYS_getParams(HDD_DB_STATUS, &tmp);
			tmp &= ~SP_HDS_NANDSYNCED;
			SYS_setParams(HDD_DB_STATUS, &tmp);
		}
	}
		
	tmp = 0;
	while(1)
	{
		if(SYS_isHDDpresent())
		{
			// Check DB syncmark to make sure DB is synced.
			if( FALSE == cacheDB )
			{
				if(DB_checkSyncMark(strDISKC) == FALSE)
				{
					cacheDB = TRUE;
				}
			}
			
			if( TRUE == cacheDB )
			{
				strcpy(tmpdir, strDISKC);
				strcat(tmpdir, strDBDIR);
				if( FAT_copyDir(tmpdir, strDISKD, buf, HUGE_BUF) == TRUE)
				{
					// Set HDD sync mark.
					DB_setSyncMark(strDISKC);
				}
				else
				{
					//if(_restoreDb(_BUP_ALL, buf, HUGE_BUF) == FALSE)
					{
						;//SYS_die(SYS_SYNCDBTASK2);
						// Remove NAND DB.
						FAT_cd(strDISKD);
						FAT_rmdir(strDBDIR);
					}
				}
			}
		}
	
		if( 0 == _defaultDB(buf, HUGE_BUF) )
		{
			tmp++;
			FAT_unmountDisk(DISK_D);
			FAT_format(DISK_D, FAT_HIGH_LEVEL_FORMAT, 0);
			FAT_mountDisk(DISK_D);
			if( 2 == tmp ) 
			{
				if( 0 == _defaultDB(buf, HUGE_BUF) ) SYS_die(SYS_STARTUPTASK4);
				else break;
			}
		}
		else break;
	}
	
	// Always set NAND DB mark.
	DB_setSyncMark(strDISKD);
	
	if(SYS_isHDDpresent())
	{
		SYS_getParams(HDD_DB_STATUS, &tmp);
		tmp |= SP_HDS_NANDSYNCED;
		SYS_setParams(HDD_DB_STATUS, &tmp);
		
		tmp = SP_NDC_EMPTY;
		SYS_setParams(NAND_DB_CONTENTS, &tmp);
	}

	// Disk/DB has been successfully started up. 
	// Check to recreate NSM critical files.
	_createVersionFile();
	
	if(SYS_isHDDpresent())	EAR_init(strDISKC);
	else					EAR_init(strDISKD);
	
	// Check history to add lost recording back to DB.
	{
		unsigned short history[128];
	
		SYS_getParams(UNFINISHED_ACTION, (void *)history);
		if(history[0] == UNFINISHED_RECORDING)
		{
			File * 			fp;
			const char * 	fname,
					   *	path;			
			unsigned short  channelNum;
			unsigned long 	size,
							duration,
							byteRate;
			
			path = (const char *)&history[4];
			fname = path + strlen(path);
			while(*fname != '/') fname--;
			fname++;
			
			fp = FAT_fopen(path, rb);
			size = fp->size;
			FAT_fclose(fp);
			
			channelNum = ( 	(ES_MIC == history[1])||((!SYS_isHDDpresent())&&
							(WAV_RECQUALITY_INDEX+2 == UI_recRate(history[2]))) )?	1:2;
				
			
			switch(UI_recRate(history[2]))
			{
				case 1: // 64KBPS MP3
					byteRate = 8000;	break;	
				case 2: // 96KBPS MP3
					byteRate = 12000;	break;
				case 3: // 128KBPS MP3
					byteRate = 16000;	break;					
				case 4: // 160 KBPS MP3
					byteRate = 20000;	break;
				case 5: // 8K WAV
					byteRate = 16000*channelNum;	break;
				case 6: // 44.1K WAV
					byteRate = 88200*channelNum;	break;
				case 7: // 48K WAV			
					byteRate = 96000*channelNum;	break;
			}
			
			duration = size*2/byteRate;
			
			// Add it back to database.
			{
				
				char 	strSrc[20]; // Record source string specifier. 
									// 0:   source ID. 
									// 1-x: source description string.
				char * 	pC = &strSrc[0];
				
				switch(history[1])
				{
					case ES_MIC:
							*pC++ = 'M';
							*pC++ = 'i';
							*pC++ = 'c';
							*pC++ = 'r';
							*pC++ = 'o';
							*pC++ = 'p';
							*pC++ = 'h';
							*pC++ = 'o';
							*pC++ = 'n';
							*pC++ = 'e';
							*pC = 0;
							break;
							
					case ES_LINEIN:
							*pC++ = 'L';
							*pC++ = 'i';
							*pC++ = 'n';
							*pC++ = 'e';
							*pC++ = ' ';
							*pC++ = 'I';				
							*pC++ = 'n';
							*pC = 0;
							break;
							
					case ES_RADIO:
					default:
							*pC++ = 'F';
							*pC++ = 'M';
							*pC++ = ' ';
							*pC++ = 'R';
							*pC++ = 'a';
							*pC++ = 'd';
							*pC++ = 'i';
							*pC++ = 'o';
							*pC = 0;				
							break;
				}
				
				UI_insertAudioRecord(	fname,
										NULL,
										NULL,
										NULL,
										NULL,
										(char*)strSrc,
										duration,
										size/512,
										path );
								
				if(SYS_isHDDpresent())
				{
					UI_earPut(strDISKC, ADD_RECORDINGS,(PEAR_DATA)path,strlen(path) + 1,0 );
					SYS_NAND_DBMOD_2HDD_PENDING();
				}
				else
				{
					UI_earPut(strDISKD, ADD_RECORDINGS,(PEAR_DATA)path,strlen(path) + 1,0 );
					SYS_NAND_CONTENTS_CHANGED();
				}	
			}	
		}
		
		// Clear history.
		history[0] = 0;
		SYS_setParams(UNFINISHED_ACTION, (void *)history);	
	}
	
	FAT_flushDisk(DISK_D);
	
	// Fetch disk free space, check EARs to PC.
	UI_updateMembar();
	
 	if(!SYS_isPowerPlugged() && !SYS_lockLight) SYS_onOffLEDs(KBD_LED, LED_OFF);
    
    mMSG_send(sysMsgQ,SYS_MSG_ID, SPOWERUP_SEQUENCEDONE, DONTCARE, SYS_FOREVER);
    
	_endOfDiskDbTask();
}


#pragma CODE_SECTION(SYS_shutdownTask, ".diskdb_code")
// Function serves as the system disk/hardware initialization task handle. This
// task is responsible to shut down disk/DB etc.
static void SYS_shutdownTask( void )
{
	unsigned short 	tmp;
	char 		   	tmpdir[16];
	unsigned short  buf[HUGE_BUF];

	SYS_usbDisabled();
	if(SYS_isHDDpresent())
	{
		// Backdoor to copy firmware to NAND disk.
		if(TRUE == KBD_isKeyDown(KDOWN))
		{
			char 			firmwareDir[10];
			GEN_readXstr((ULONG)text_firmwareDir, (USHORT*)firmwareDir, 10);
			// Copy it to NAND drive.
			strcpy(tmpdir, strDISKC);
			strcat(tmpdir, firmwareDir);
			FAT_copyDir(tmpdir, strDISKD, buf, HUGE_BUF);
		}
		
		SYS_getParams(HDD_DB_STATUS, &tmp);		
		if( !(tmp&SP_HDS_HDDSYNCED) )
		{
			strcpy(tmpdir, strDISKD);
			strcat(tmpdir, strDBDIR);
			if(FAT_copyDir(tmpdir, strDISKC, buf, HUGE_BUF) == FALSE)	
				SYS_die(SYS_SHUTDOWNTASK);

			_backupDb(buf, HUGE_BUF);
			
			tmp |= SP_HDS_HDDSYNCED;
			SYS_setParams(HDD_DB_STATUS, &tmp);	
		}
		FAT_unmountDisk(DISK_C);
	}
	else
	{
		unsigned short tmp;
		SYS_getParams(NAND_DB_CONTENTS, &tmp);
		if(SP_NDC_BUPPENDING & tmp) 
		{
			tmp &= ~SP_NDC_BUPPENDING;
			SYS_setParams(NAND_DB_CONTENTS, &tmp);
			_backupDb(buf, HUGE_BUF);
		}
	}
	
	SYS_saveParams();
	
	
	tmp = NEUROS_NORMAL_SHUTDOWN;
	SYS_setParams(NEUROS_SHUTDOWN_STATUS, &tmp);
	FAT_unmountDisk(DISK_D);
	
	// Following needs to be modified to support Alarm.
	RTC_control(RTC_OFF, RTC_AIE+RTC_TIE, 0);
	
	SYS_usbEnabled();
	_endOfDiskDbTask();
}

#pragma CODE_SECTION(SYS_2syncTask, ".diskdb_code")
// Function serves as the task handle to ready disk/DB for sync.
static void SYS_2syncTask( void )
{
	unsigned short 	tmp;
	char			tmpdir[16];
	
	if(SYS_isHDDpresent())
	{
		SYS_getParams(HDD_DB_STATUS, &tmp);		
		if( !(tmp&SP_HDS_HDDSYNCED) )
		{
			unsigned short  buf[HUGE_BUF];
			
			strcpy(tmpdir, strDISKD);
			strcat(tmpdir, strDBDIR);
			if(FAT_copyDir(tmpdir, strDISKC, buf, HUGE_BUF) == FALSE)
			{
				SYS_die(SYS_2SYNCTASK);
			}
		
			tmp |= SP_HDS_HDDSYNCED;
			SYS_setParams(HDD_DB_STATUS, &tmp);	
		}
		
		FAT_unmountDisk(DISK_C);		
		HDD_mount();
		if(TRUE == USB_is20active())
		{
			USB20_ATABUS_CONTROLLER();
		}
	}
	else
	{
		FAT_unmountDisk(DISK_D);		
		NAND_mount();
	}
	
	_endOfDiskDbTask();
}

#pragma CODE_SECTION(SYS_afterSyncTask, ".diskdb_code")
// Function serves as the task handle to do house keeping after sync.
static void SYS_afterSyncTask( void )
{
	char			tmpdir[16];
	int             check2bak = 0;
	unsigned short  buf[HUGE_BUF];
	
	SYS_usbDisabled();
	if(SYS_isHDDpresent())
	{
		HDD_unmount();
		FAT_mountDisk(DISK_C);
		if( FALSE == DB_checkSyncMark(strDISKC) )
		{
			sysParam.synclog.pending = 0;
			strcpy(tmpdir, strDISKC);
			strcat(tmpdir, strDBDIR);
			if(FAT_copyDir(tmpdir, strDISKD, buf, HUGE_BUF) == FALSE) 
			{
				;//SYS_die(SYS_AFTERSYNCTASK);
			}
			else check2bak = 1;
			
			DB_setSyncMark(strDISKC);
		}
		
		FAT_flushDisk(DISK_C);
	}
	else
	{
		NAND_unmount();
		FAT_mountDisk(DISK_D);
		
		if( FALSE == DB_checkSyncMark(strDISKD) )
		{
			unsigned short tmp;
			
			sysParam.synclog.pending = 0;
			tmp = SP_NDC_CHANGED;
			SYS_setParams(NAND_DB_CONTENTS, &tmp);
			DB_setSyncMark(strDISKD);
			
			check2bak = 1;
		}
	}
	
	{
		int ret = _defaultDB(buf, HUGE_BUF);
		if( 0 == ret )		
		{
			SYS_die(SYS_AFTERSYNCTASK3);
		}
		else if( (1 == ret)&&(1 == check2bak) ) _backupDb(buf, HUGE_BUF);
	}

	FAT_flushDisk(DISK_D);
	
	// Register for various features.
	SYS_regist();
	
	// Fetch disk free space, process EARs from PC.
	UI_updateMembar();
	UI_rdSynclog();
	UI_processEAR();
	
	SYS_usbEnabled();
	_endOfDiskDbTask();
}


#pragma CODE_SECTION(SYS_diagFormatHddTask, ".diskdb_code")
// Function serves as the task handle to format HDD.
static void SYS_diagFormatHddTask( void )
{
	if(SYS_isForceMediaFormat())
	{
		FAT_format(DISK_C, FAT_MEDIA_FORMAT, 0);
	}
	else
	{
		FAT_format(DISK_C, FAT_LOW_LEVEL_FORMAT, 0);
	}
	FAT_format(DISK_D, FAT_HIGH_LEVEL_FORMAT, 0);
	_endOfDiskDbTask();
}


#pragma CODE_SECTION(SYS_diagFormatNandTask, ".diskdb_code")
// Function serves as the task handle to format NAND.
static void SYS_diagFormatNandTask( void )
{
	unsigned short param[256];
	
	// Before proceeding, try to save a copy of paramters.
	param[255] = 0;
	if(NAND_mount())
	{
		SYS_getParams(READ_PARAMS, &param[0]);
		NAND_unmount();
	}

	FAT_format(DISK_D, FAT_MEDIA_FORMAT, 0);

	// Save back parameters.
	if(param[255] == MEDIA_RSV_SEC_MAGIC_WORD)
	{
		if(NAND_mount())
		{
			USHORT tmp;
			SYS_getParams(BTLDR_BACKUP_START_SECTOR, &param[1]);
			SYS_setParams(WRITE_PARAMS, &param[0]);
			
			if(SYS_isHDDpresent())
			{
				SYS_getParams(HDD_DB_STATUS, &tmp);
				tmp &= ~SP_HDS_NANDSYNCED;
				SYS_setParams(HDD_DB_STATUS, &tmp);
			}
			
			tmp = NEUROS_UNNORMAL_SHUTDOWN;
			SYS_setParams(NEUROS_SHUTDOWN_STATUS, &tmp);
			
			NAND_unmount();
		}
	}

	_endOfDiskDbTask();
}


#pragma CODE_SECTION(SYS_diagReviveNandTask, ".diskdb_code")
// Function serves as the task handle to revive NAND.
static void SYS_diagReviveNandTask( void )
{
	NAND__checkID();
	NAND_revive(Nand.totalBlkNum);
	FAT_format(DISK_D, FAT_MEDIA_FORMAT, 0);
	_endOfDiskDbTask();
}


#pragma CODE_SECTION(_defaultDB, ".diskdb_code")
// Function checks to load the default DB from NAND disk.
// 0: fatal error.
// 1: DB successfully loaded.
// 2: DB successfully restored.
static int _defaultDB(unsigned short * buf, unsigned short buflen)
{
	unsigned short 	flag;
	int             ret   = 1,
					retry = 0;
	
	// Initialize DB module.
	DB_init();
	
	// bobris (as in 2.28): HiSi depended on a web service that no longer
	// exists, so its three databases are not mounted, backed up, restored
	// or created any more.
	DBnav.idedhisi   = DB_INVALID_ID;
	DBnav.unidedhisi = DB_INVALID_ID;
	DBnav.failedhisi = DB_INVALID_ID;
	
	while(retry < 3)
	{
		flag  = 0;
		
		DBnav.audio      = DB_mount((DB_FNAME)strAUDIO);		
		if( DBnav.audio == DB_INVALID_ID ) 
		{
			flag |= _BUP_AUDIO;
		}

		DBnav.pcaudio    = DB_mount((DB_FNAME)strPCAUDIO);
		if( DBnav.pcaudio == DB_INVALID_ID ) 
		{
			flag |= _BUP_PCAUDIO;
		}

		/*if(DB_tree(DTA_2ROOT) == FALSE ) 
		{
			// Traverse to root DB.
			return FALSE;
		}
		*/
		if( 0 == flag ) return ret;
		else retry++;
		
		if( 1 == retry )
		{
			if( TRUE == _restoreDb(flag, buf, buflen) ) ret = 2;
			else retry++;
		}
		
		if( 2 == retry )
		{
			if(DB_creator( TRUE ) == FALSE ) return 0;
			else ret = 1;
		}
	}
	
	return 0;
}

#pragma CODE_SECTION(_backupDb, ".diskdb_code")
static BOOL _backupDb(unsigned short * buf, unsigned short buflen)
{
	FAT_cd(SYS_isHDDpresent()?strDISKC:strDISKD);

	if( FAT_cd(strDBBUPDIR) == FALSE )
	{		
		if( FAT_mkdir(strDBBUPDIR) == FALSE) return FALSE;
		if( FAT_cd(strDBBUPDIR) == FALSE ) 	return FALSE;
	}

	if(FALSE == _backupSubDb(strAUDIO, buf, buflen)) return FALSE;
	if(FALSE == _backupSubDb(strPCAUDIO, buf, buflen)) return FALSE;
	return TRUE;
}

#pragma CODE_SECTION(_backupSubDb, ".diskdb_code")
static BOOL _backupSubDb(const char * mdbPath, unsigned short * buf, unsigned short buflen)
{
	char			srcdir[32];
	char			dstdir[16];
	unsigned short  len;
	
	strcpy(srcdir, SYS_isHDDpresent()? strDISKC:strDISKD);
	strcpy(dstdir, SYS_isHDDpresent()? strDISKC:strDISKD);
		
	strcat(dstdir, strDBBUPDIR);

	strcat(srcdir, strDBDIR);
	len = strlen(srcdir);
	srcdir[len] = '/';
	srcdir[len+1] = 0;
	strcat(srcdir, mdbPath);
	srcdir[strlen(srcdir)-4] = 0;
	
	if(FAT_copyDir(srcdir, dstdir, buf, buflen) == FALSE) return FALSE;
	
	return TRUE;
}

#pragma CODE_SECTION(_restoreDb, ".diskdb_code")
static BOOL _restoreDb(int flag, unsigned short * buf, unsigned short buflen)
{
	FAT_cd(strDISKD);
	if( FAT_cd(strDBDIR) == FALSE )
	{		
		if( FAT_mkdir(strDBDIR) == FALSE) return FALSE;
		if( FAT_cd(strDBDIR) == FALSE ) 	return FALSE;
	}
	
	if( _BUP_AUDIO & flag )
	{
		if(FALSE == _restoreSubDb(strAUDIO, buf, buflen)) return FALSE;
	}
	if( _BUP_PCAUDIO & flag )
	{
		if(FALSE == _restoreSubDb(strPCAUDIO, buf, buflen)) return FALSE;
	}
	
	if(SYS_isHDDpresent())
	{
		unsigned short tmp;
		SYS_getParams(HDD_DB_STATUS, &tmp);	
		tmp &= ~SP_HDS_HDDSYNCED;
		SYS_setParams(HDD_DB_STATUS, &tmp);	
	}
	
	return TRUE;
}

#pragma CODE_SECTION(_restoreSubDb, ".diskdb_code")
static BOOL _restoreSubDb(const char * mdbPath, unsigned short * buf, unsigned short buflen)
{
	char			srcdir[32];
	char			dstdir[16];
	unsigned short  len;
	
	strcpy(dstdir, strDISKD);
	strcat(dstdir, strDBDIR);
	
	strcpy(srcdir, SYS_isHDDpresent()? strDISKC:strDISKD);
	strcat(srcdir, strDBBUPDIR);
	len = strlen(srcdir);
	srcdir[len] = '/';
	srcdir[len+1] = 0;
	strcat(srcdir, mdbPath);
	srcdir[strlen(srcdir)-4] = 0;
	
	if(FAT_copyDir(srcdir, dstdir, buf, buflen) == FALSE) return FALSE;
	
	return TRUE;
}

#pragma CODE_SECTION(_cmpSerialNumber, ".diskdb_code")
// Function compares the HDD serial number with the one saved in NAND.
static BOOL _cmpSerialNumber(	unsigned short * src, 
								unsigned short * tar, 
								unsigned short len )
{
	int i;
	for ( i = 0; i < len; i++ )
	{
		if ( *src != *tar )	return FALSE;
		src++;
		tar++;
	}
	return TRUE;
}


#pragma CODE_SECTION(_createVersionFile, ".diskdb_code")
// Function creates the sn.txt, version.txt files and sends them 
// to HDD if HDD is present.
static void _createVersionFile(void)
{
	char 			ver[10];
	char 			fname[16];
	unsigned short 	verLen;

	// Create sn.txt on NAND if not already.
	if(!SYS_isHDDpresent())
	{
		SYS_serialNumber(SN_FILEWRITE, (unsigned short*)ver);
	}

	// Create OS version file. version.txt.
	GEN_readXstr((ULONG)text_OSversion,    (USHORT *)ver,   10);
	verLen = strlen(ver)+1;
	GEN_readXstr((ULONG)text_versionFname, (USHORT *)fname, 16);
	if(SYS_isHDDpresent())
	{
		if(FALSE == _compare2createFile(strDISKC, fname, ver, verLen))
		{
			SYS_die(SYS_DISKDB_CREATEVERSIONFILE);
		}
	}
	else
	{
		if(FALSE == _compare2createFile(strDISKD, fname, ver, verLen))
		{
			SYS_die(SYS_DISKDB_CREATEVERSIONFILE3);
		}	
	}
	
	// Check Neuros registration.
	SYS_checkRegistration();
}

#pragma CODE_SECTION(_compare2createFile, ".diskdb_code")
// Function compares to create file on disk if not already exists.
// 'dir' has to be a full path with drive letter.
static BOOL _compare2createFile(const char * dir, 
								const char * fname, 
								const char * str,
								unsigned short len)
{
	File * 	fp;
	BOOL 	bCreate = TRUE;
	char *  buf[16];
	
	if(FAT_cd(dir) == TRUE)
	{
		if(fp = FAT_fopen(fname, rb))
		{
			if(FAT_fread(fp, (USHORT*)buf, len) == len)
			{
				if(_cmpSerialNumber((USHORT*)str, (USHORT*)buf, len) == TRUE)
				{
					bCreate = FALSE;
				}
			}
			FAT_fclose(fp);
			
			if(FALSE == bCreate) return TRUE;
		}
	}
	
	if(fp = FAT_fopen(fname, wb))
	{
		if(len != FAT_fwrite(fp, (USHORT*)str, len)) 
		{
			bCreate = FALSE;
		}
		FAT_fclose(fp);
		return bCreate;			
	}
	else return FALSE;
}


#pragma CODE_SECTION(_createCacheFile, ".diskdb_code")
// Function creates the cache file.
unsigned long sysCacheSecNum;
unsigned long sysCacheStartSec;
unsigned long sysCacheEndSec;
static BOOL _createCacheFile(void)
{
	char 	fname[16];
	File *	fp;
	
	// Check to create virtual cache file.
	// If for any reason, this file does not exist, NAND disk will be
	// high-level formated the cache file gets recreated.
	FAT_cd(strDISKD);
	GEN_readXstr((ULONG)text_CACHEFNAME, (USHORT*)fname, 16);
	fp = FAT_fopen(fname, rb);
	if(NULL == fp)
	{
		FAT_unmountDisk(DISK_D);
		FAT_format(DISK_D, FAT_HIGH_LEVEL_FORMAT, 0);
		FAT_mountDisk(DISK_D);
		fp = FAT_fopen(fname, wb);
		
		// Garbage data to initialize.
		{
			USHORT garbage[256];
			garbage[255] = 0;
			FAT_fwrite(fp, &garbage[0], 256); 
			FAT_fwrite(fp, &garbage[0], 256); 
		}
		
		fp->flushedSize = 0;

		// Reserve 16MB for DB usage.
		fp->preBroknClus    =
		fp->startClus       = 
		fp->startUpdtClus   = FAT_FIRSTCLUS + 0x8000/fp->pDisk->secPerClus;
		
		fp->nxtBroknClus 	= 
		fp->curClus         = fp->pDisk->maxClus-1;

		fp->ptr  =
		fp->size = (fp->curClus-fp->startClus+1)*fp->pDisk->secPerClus<<8;
		fp->flag |= FILE_FAT_FLUSH_PENDING;
	}
	sysCacheStartSec = 2+ FAT__calcPhySecOfClus(fp->startClus, fp->pDisk);
	sysCacheSecNum   = (fp->size>>8) - 2;
	sysCacheEndSec   = sysCacheStartSec + sysCacheSecNum - 1 - 2;
	FAT_fclose(fp);
	// Reset cluster search controls.
	fp->pDisk->newStartSrchClus = fp->pDisk->oldStartSrchClus;

	return TRUE;	
}


#pragma CODE_SECTION(_hddSetup, ".diskdb_code")
// Function intializes to check if swap is needed, it also determines
// if it is a new backpack pair.
static BOOL _hddSetup( void )
{
	unsigned short  tmp;
	char 		   	fname[16];
	char			hddSN[10];
	char 			sn[8];
	File *		   	fp;
	unsigned short  bkpkswap = 1;
	
	// Create sn.txt on NAND if not already and read back SN in 'sn[]'.
	SYS_serialNumber(SN_FILEWRITE, (unsigned short*)sn);
	
	// check to recreate HDD bkpk.sn file and read HDD SN in 'hddSN[]'.
	_readHDDSN((USHORT*)hddSN);
	GEN_readXstr((ULONG)text_HDDSNFNAME, (USHORT*)fname, 8);
	if(FALSE == _compare2createFile(strDISKC, fname, hddSN, 10))
	{
		SYS_die(SYS_DISKDB_HDDSETUP);
	}

	// NAND thinks HDD is not new does not mean HDD thinks NAND 
	// is not new either, and vice versa. We need to reverify here.
	SYS_bkpkNewPair();	// Assuming new pair to start with.
		
	// 1-a) HDD SN match?
	SYS_getParams(PREV_HDD_SERIAL_NUMBER, fname);
	if(_cmpSerialNumber((USHORT*)hddSN, (USHORT*)fname, 10) == FALSE) 
	{
		SYS_setParams(PREV_HDD_SERIAL_NUMBER, hddSN);
	}
	else
	{
		// 1-b) NAND SN match?
		FAT_cd(strDISKC);
		GEN_readXstr((ULONG)text_snFname, (USHORT *)fname, 10);
		fp = FAT_fopen(fname, rb);
		if(fp)
		{ 
			FAT_fread(fp, (USHORT*)fname, 7);
			if(_cmpSerialNumber((USHORT*)sn, (USHORT*)fname, 7) == TRUE) 
			{
    			SYS_bkpkNotNewPair();	
    			
				// 1-c) NAND content changed? Backup from same HDD does not
				//      count as a change.
				SYS_getParams(NAND_DB_CONTENTS, &tmp);
				if(SP_NDC_CHANGED != tmp)
				{
				  	bkpkswap = 0;
				}
			}
			FAT_fclose(fp);
		}
	}
	
	if(SYS_isBkpkNewPair())
	{
		// Really, it is a new pair, check to recreate sn.txt.
		GEN_readXstr((ULONG)text_snFname, (USHORT *)fname, 10);
		if(FALSE == _compare2createFile(strDISKC, fname, sn, 7))
		{
			SYS_die(SYS_DISKDB_HDDSETUP2);
		}
	}
	
	if(bkpkswap)
	{
		// 1-c) NAND content changed?
		SYS_getParams(NAND_DB_CONTENTS, &tmp);
		if(SP_NDC_EMPTY != tmp)
		{
			SYS_bkpkSwapPending();
		}
	}
	
	return TRUE;
}


#pragma CODE_SECTION(_readHDDSN, ".diskdb_code")
// Function reads back the HDD serial number.
static void _readHDDSN(USHORT * buf)
{
	int ii;
	unsigned short dummy;
	int status;

	if(HDD__waitReady() == FALSE) return;
	
	HDD__writeReg( HDD_REG__DEVICE_HEAD, 0xE0 );

	/* send 'Id device' command */
	HDD__writeReg( HDD_REG__COMMAND, HDD_CMD__IDENTIFY_DEVICE );

	while(1)
	{
		status = HDD__readReg( HDD_REG__STATUS );
		
		if( (!(status & HDD_MASK__STATUS_BIT_BSY)) &&
			(status & HDD_MASK__STATUS_BIT_RDY) &&
			(status & HDD_MASK__STATUS_BIT_DRQ) ) break;
	}
	
	// start reading identify info
	dummy = HDD__readReg( HDD_REG__DATA );

	for ( ii = 1; ii <10; ii++ ) dummy = HDD_CS0;	
	for ( ii = 10; ii <20; ii++ ) *buf++ = HDD_CS0;
	for ( ii = 20; ii <256; ii++ ) dummy = HDD_CS0;
}


#pragma CODE_SECTION(_endOfDiskDbTask, ".diskdb_code")
// Function marks the end of the disk-DB task.
static void _endOfDiskDbTask(void)
{
	DISKDB_unlock();
	mMSG_send(sysMsgQ, SYS_MSG_ID, SDISKDBREADY, DONTCARE, SYS_FOREVER);
}


#pragma CODE_SECTION(SYS_finishUpFile, ".diskdb_code")
static void SYS_finishUpFile(void)
{
	unsigned short history[128];
	
	SYS_getParams(UNFINISHED_ACTION, (void *)history);
	if(history[0] == UNFINISHED_RECORDING)
	{
		// Revive record file.
		if(FALSE == FAT_frevive((const char *)&history[4]))
		{
			history[0] = 0;
			SYS_setParams(UNFINISHED_ACTION, (void *)history);
		}
	}
	
	if( (history[0] == UNFINISHED_RECORDING)||(history[0] == UNFINISHED_DISKWRITING) )
	{
		if(SYS_isHDDpresent())
		{
			// Format NAND if system wasn't shut down properly.		
			FAT_unmountDisk(DISK_D);
			FAT_format(DISK_D, FAT_HIGH_LEVEL_FORMAT, 0);
			FAT_mountDisk(DISK_D);
		
			// Save back parameters.
			{
				USHORT tmp;
					
				SYS_getParams(HDD_DB_STATUS, &tmp);
				tmp &= ~SP_HDS_NANDSYNCED;
				SYS_setParams(HDD_DB_STATUS, &tmp);
					
				tmp = NEUROS_UNNORMAL_SHUTDOWN;
				SYS_setParams(NEUROS_SHUTDOWN_STATUS, &tmp);
			}
		}
	}
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
