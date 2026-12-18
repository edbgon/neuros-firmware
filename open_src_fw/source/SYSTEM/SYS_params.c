/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to load or save the saved system paramters.
///
/// <B>REVISION</B>
/// @li 10/29/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/16/2004 M.GAO	<br>
///		Added function to validate EQ paramters on power up.
/// @li 01/20/2004 M.GAO	<br>
///		Fixed to increment EQ value pointer while validating parameters.
/// @li 02/09/2004 M.GAO	<br>
///		Preserve random pattern if playback history is available.
/// @li 02/12/2004 M.GAO	<br>
///		Added sleep timer hidden feature support.
/// @li 03/05/2004 M.GAO	<br>
///		Changed default FM recording gain to 12dB to match that of tuner.
/// @li 03/24/2004 M.GAO	<br>
///		Added audio preset record checksum support.
/// @li 03/29/2004 M.GAO	<br>
///		Added DJ speed parameter support.
/// @li 05/11/2004 M.GAO	<br>
///		Changed default MyFi gain to 6.
/// @li 07/06/2004 M.GAO	<br>
///		Added history sector data support.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "sys_clock.h"
#include "sys_led.h"
#include "rtc_inc.h"
#include "../feature.h"
#include "sys_main.h"
#include "sys_param.h"
#include "../menu/menu.h"
#include "../generic/generic.h"
#include "../generic/eeprom.h"
#include "../audio/audio.h"
#include "../fmxmit/xmit_inc.h"
#include "../audio/audio.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
st_SYSPARAM 	sysParam;
st_NDSYSPARAM 	nandSysParam;

/*-- FUNCTIONS --------------------------------------------------------------*/
// bobris: program-space SWWSR bits in use (on-chip, all tasks see it).
#pragma DATA_SECTION(SYS_swwsrProg, ".idata_resident")
int SYS_swwsrProg = 0x0038;

#pragma CODE_SECTION(SYS_setBusSpeed, ".saram0_3_resident")
/// bobris: set the external bus speed. 2.23 runs every external program
/// access at 14 wait states (SWWSR program upper field 7, SWCR x2), sized
/// for the boot flash (AT49BV8192A, up to 120 ns). The SRAM is 55 ns. With
/// XPA = 1 the lower program field covers 000000-3FFFFF (SRAM0/1/3; no
/// flash is linked there) and the upper field 400000-7FFFFF (the flash,
/// kept at 14). Runs from on-chip RAM.
/// bobris: always Fastest (8 wait states) now, no menu; fast = FALSE
/// gives the 2.23 setting (Down held at power-up, for that boot only).
void SYS_setBusSpeed(int fast)
{
	int prog = 0x0038;
	if(fast) prog = (int)(0x8000 | 0x0038 | (7 - (BUSSPEED_MAX - 1)));
	asm(" SSBX INTM");
	SYS_swwsrProg = prog;
	CPY_SWWSR = (CPY_SWWSR & 0x7FC0) | prog;
	SWWSR     = (SWWSR & 0x7FC0) | prog;
	asm(" nop");
	asm(" nop");
	asm(" nop");
	asm(" nop");
	asm(" RSBX INTM");
}

#pragma CODE_SECTION(SYS_loadParams, ".sram0_resident")
///
/// Function loads system paramters.
void SYS_loadParams( void )
{
	USHORT ii;
	
	// Format EEPROM if not already.
	GEN_eepromFormat(0);
	
	// Retore user parameters.
	GEN_eepromRead(USER_PARAMETERS, 1, (int*)&ii);
	if( (0xffff&ii)== 0xff00) //looking for special mark.
	{
		GEN_eepromRead(USER_PARAMETERS + 1, sizeof(st_SYSPARAM)<<1,(int *)&sysParam);
		SYS_validateParams();
	}	
	else SYS_defaultParams();
}

#pragma CODE_SECTION(SYS_saveParams, ".sram0_resident")
///
/// Function saves system parameters.
void SYS_saveParams( void )
{
	USHORT ii;
	
	ii = 0xFF00;
	GEN_eepromWrite(USER_PARAMETERS, 1, (int*)&ii);
	GEN_eepromWrite(USER_PARAMETERS + 1,sizeof(st_SYSPARAM)<<1,(int *)&sysParam);
	
	// Save NAND parameters.
	SYS_setParams(PRESET_CTL, &nandSysParam.preset);
	SYS_setParams(PRESET_CHKSUM, &nandSysParam.audioPresetChksum[0]);
	SYS_setParams(EQUALIZER_STORE, &nandSysParam.eq);
}

#pragma CODE_SECTION(SYS_defaultParams, ".sram0_resident")
///
/// Function creates all default system paramters.
void SYS_defaultParams( void )
{
	sysParam.autoOffTime = 2;	
	sysParam.backlight = 2;	
	sysParam.contrast = 22;	
	sysParam.myfiMode = 2; // autodetect	
	sysParam.myfiQuality = 1;	
	sysParam.myfiChannel = 981;	
	sysParam.shuffle = 1;	
	sysParam.repeat = 3;	
	sysParam.micGain = 20;
	sysParam.volume = 30;	
	sysParam.recQuality = 1;
	sysParam.station = 939;
	sysParam.bkpkSwap = 1;
	sysParam.gain = 12;	
	sysParam.myfiGain = 6;	
	sysParam.synclog.pending  = 0;
	sysParam.sleepTimer = 15;
	sysParam.speed = NORMAL_SPEED;	
	sysParam.lockSwitch = 1;
	sysParam.scrollWrap = 1;
	sysParam.fmStep = 1;
	sysParam.autoscanMute = 2;
	sysParam.highlight = 2;
	sysParam.playCache = 1;
	sysParam.hisiKey = 2;
	sysParam.busSpeed = 1;
	sysParam.batDisplay = 1;
	sysParam.charger = 1;
	sysParam.calRaw1 = sysParam.calTrue1 = 0;
	sysParam.calRaw2 = sysParam.calTrue2 = 0;
	sysParam.crossfeed = 1;
	
	SYS_loadDefaultEq();
}


#pragma CODE_SECTION(SYS_loadDefaultEq, ".sram0_resident")
///
/// Function fetches the default EQ parameters.
///
void SYS_loadDefaultEq(void)
{
	nandSysParam.eq.curEqIdx = 4; // pop
 	GEN_readXdata((ULONG)default_eq_params, (USHORT *)nandSysParam.eq.eqBands, 30);
}
 
#pragma CODE_SECTION(SYS_validateParams, ".sram0_resident")
///
/// Function verifies all system parameters.
void SYS_validateParams(void)
{
	if( (sysParam.autoOffTime < 1) || (sysParam.autoOffTime > 6) )
		sysParam.autoOffTime = 2;

	if( (sysParam.backlight < 1) || (sysParam.backlight > 3) )
		sysParam.backlight = 1;

	if( (sysParam.contrast < 5) || (sysParam.contrast > MAX_CONTRAST) )
		sysParam.contrast = 22;

	if( (sysParam.myfiMode < 1) || (sysParam.myfiMode > 2) )
		sysParam.myfiMode = 1;
	
	if( (sysParam.myfiQuality < 1) || (sysParam.myfiQuality > 2) )
		sysParam.myfiQuality = 1;

	if( (sysParam.myfiChannel < MIN_STATION) || (sysParam.myfiChannel > MAX_STATION) )	
		sysParam.myfiChannel = 981;

	if( (sysParam.shuffle < 1) || (sysParam.shuffle > 2) )
		sysParam.shuffle = 1;
	
	if( (sysParam.repeat < 1) || (sysParam.repeat > 3) )
		sysParam.repeat = 3;

	if( (sysParam.micGain < 0) || (sysParam.micGain > 20) )
		sysParam.gain = 20;

	if( (sysParam.volume < 0) || (sysParam.volume > MAX_VOLUME) )
		sysParam.volume =  20;

#ifdef REC_FLAC	// bobris
	if( (sysParam.recQuality < 1) || (sysParam.recQuality > 10) )
#elif defined(WAV_SUPPORT)
	if( (sysParam.recQuality < 1) || (sysParam.recQuality > 7) )
#else	
	if( (sysParam.recQuality < 1) || (sysParam.recQuality > 5) )	
#endif
		sysParam.recQuality = 1;
	
	if( (sysParam.bkpkSwap < 1) || (sysParam.bkpkSwap > 2) )	
		sysParam.bkpkSwap = 1;
	
	if( (sysParam.station < MIN_STATION) || (sysParam.station > MAX_STATION) )	
		sysParam.station = 1055;

	if( (sysParam.gain < -12) || (sysParam.gain > 20) )
		sysParam.gain = 0;
		
	if ( (sysParam.myfiGain < MINAUDIOGAIN) || (sysParam.myfiGain > MAXAUDIOGAIN))
		sysParam.myfiGain = 6;
	
	if( ( (unsigned int)sysParam.year < (unsigned int)2000 ) ||
			( (unsigned int)sysParam.year > (unsigned int)2050 ) )
		sysParam.year = 2004;
	
	if(sysParam.randomPattern < 0) sysParam.randomPattern = 1;
	
	if( (sysParam.sleepTimer <0)||(sysParam.sleepTimer > 480) )
		sysParam.sleepTimer = 15;
		
	if( (sysParam.speed < MIN_SPEED)||(sysParam.speed > MAX_SPEED) )
		sysParam.speed = NORMAL_SPEED;
	
	// bobris: new at the end of the block, so older EEPROM contents hold
	// garbage here; anything but "ignored" (or bobris's "backlight") means
	// the switch works.
	if( (sysParam.lockSwitch != 2) && (sysParam.lockSwitch != 3) )
		sysParam.lockSwitch = 1;
	if( sysParam.scrollWrap != 2 )
		sysParam.scrollWrap = 1;
	if( sysParam.fmStep != 2 )
		sysParam.fmStep = 1;
	if( sysParam.autoscanMute != 1 )
		sysParam.autoscanMute = 2;
	if( sysParam.highlight != 1 )
		sysParam.highlight = 2;
	if( sysParam.playCache != 2 )
		sysParam.playCache = 1;
	if( sysParam.hisiKey != 1 )
		sysParam.hisiKey = 2;
	if( (sysParam.busSpeed < 1) || (sysParam.busSpeed > BUSSPEED_MAX) )
		sysParam.busSpeed = 1;
	if( (sysParam.batDisplay < 1) || (sysParam.batDisplay > 3) )
		sysParam.batDisplay = 1;
	if( sysParam.charger != 2 )
		sysParam.charger = 1;
	// Battery Cal points: raw > 0, real 2.00-5.00 V, else unset.
	if( (sysParam.calRaw1 <= 0) || (sysParam.calTrue1 < 8192) || (sysParam.calTrue1 > 20480) )
		sysParam.calRaw1 = sysParam.calTrue1 = 0;
	if( (sysParam.calRaw2 <= 0) || (sysParam.calTrue2 < 8192) || (sysParam.calTrue2 > 20480) )
		sysParam.calRaw2 = sysParam.calTrue2 = 0;
	if( (sysParam.crossfeed < 1) || (sysParam.crossfeed > 3) )
		sysParam.crossfeed = 1;
}


#pragma CODE_SECTION(SYS_validateEqParams, ".sram0_resident")
///
/// Function verifies all EQ parameters.
void SYS_validateEqParams(void)
{
	st_EQ * pEq = &nandSysParam.eq;
	int *	pEqVal = nandSysParam.eq.eqBands[0];
	USHORT	ii;
	
	if( (pEq->curEqIdx >= 0)&&(pEq->curEqIdx <= 7) ) 
	{
		for(ii = 0; ii< 30; ii++)
		{
			if( (*pEqVal < 0)||(*pEqVal > 30) ) break;
			pEqVal++;
		}
		if( 30 == ii ) return;
	}
	SYS_loadDefaultEq();
}

 
#pragma CODE_SECTION(SYS_getParams, ".sram0_resident")
///
/// Function fetches corresponding system parameters.
///
/// @param paramID
///			Parameter ID.
/// @param pParamData
///			Parameter data pointer.
///	@return
///			TRUE if parameter successfully read, otherwise FALSE.
///		
BOOL SYS_getParams( NEUROS_PARAM paramID,  void * pParamData )
{
	unsigned short 		buf[256];
	int 				ii;
	unsigned short * 	data = (unsigned short *)pParamData;

	buf[MEDIA_RSV_SEC_MAGIC_WORD_ADDR] = 0;
	NAND_readSec( Nand.nativeMaxAddr-MEDIA_RSV_SEC_LEN+1+(paramID/256), buf, FALSE );
	if(buf[MEDIA_RSV_SEC_MAGIC_WORD_ADDR] != MEDIA_RSV_SEC_MAGIC_WORD) return FALSE;
	
	switch ( paramID ) 
	{
	case READ_PARAMS:
		memcpy(pParamData, buf, 256);
		break;

	case BTLDR_BACKUP_START_SECTOR:
		*data = buf[1];
		data++;
		*data = buf[2];
		break;

	case PREV_HDD_SERIAL_NUMBER:
		for ( ii = 0; ii < BKPK_HDD_SERIAL_LEN; ii++ )
		{
			*data = buf[4+ii];
			data++;
		}
		break;

	case PRESET_CTL:
		for ( ii = 0; ii < sizeof(st_PRESET)*6; ii++ )
		{
			*data = buf[14+ii];
			data++;
		}
		break;
	case PRESET_CHKSUM:
	{
		for ( ii = 0; ii < 6; ii++ )
		{
			*data = buf[213+ii];
			data++;
		}
		break;
	}
	
	case EQUALIZER_STORE:
		for ( ii = 0; ii < sizeof(st_EQ); ii++ )
		{
			*data = buf[180+ii];
			data++;
		}
		if(GEN_checksum(&buf[180], sizeof(st_EQ)) != buf[180+sizeof(st_EQ)])
		{
			SYS_loadDefaultEq();
		}
		break;

	#ifdef ALARM_SUPPORT
	case ALARM_CTL:
		for(ii = 0; ii < sizeof(st_ALARM)*5; ii++)
		{
			*data = buf[64+ii];
			data++;
		}	
		break;

	case ALARM_CKSUM:
		*data = buf[164];
		break;
	#endif
	
	case UNFINISHED_ACTION:
		memcpy(data, &buf[paramID%256], 128);
		break;

	default: // Get one-word parameter.
		*data = buf[paramID];
		break;
	}
	
	return TRUE;
}


#pragma CODE_SECTION(SYS_setParams, ".sram0_resident")
///
/// Function sets corresponding system parameters.
///
/// @param paramID
///			Parameter ID.
/// @param pParamData
///			Parameter data pointer.
///	@return
///			TRUE if parameter successfully written, otherwise FALSE.
///		
BOOL SYS_setParams(NEUROS_PARAM paramID,  void * pParamData )
{
	unsigned long       sec;
	int 				ii;
	unsigned short * 	data = (unsigned short *)pParamData;
	unsigned short 		buf[256];

	sec = Nand.nativeMaxAddr-MEDIA_RSV_SEC_LEN+1+(paramID/256);
	NAND_readSec( sec, buf, FALSE);
	buf[MEDIA_RSV_SEC_MAGIC_WORD_ADDR] = MEDIA_RSV_SEC_MAGIC_WORD;
	
	switch ( paramID ) 
	{
	case WRITE_PARAMS:
		memcpy(buf, pParamData, 256);
		break;
		
	case BTLDR_BACKUP_START_SECTOR:
		buf[1] = *data;
		data++;
		buf[2] = *data;
		break;

	case PREV_HDD_SERIAL_NUMBER:
		for ( ii = 0; ii < BKPK_HDD_SERIAL_LEN; ii++ )
		{
			buf[4+ii] = *data;
			data++;
		}
		break;

	case PRESET_CTL:	
	    for ( ii = 0; ii < sizeof(st_PRESET)*6; ii++)
	    {
	        buf[14+ii] = *data;
	        data++;	    
	    }
	    break;
	    
	case PRESET_CHKSUM:	
	    for ( ii = 0; ii < 6; ii++)
	    {
	        buf[213+ii] = *data;
	        data++;	    
	    }
	    break;

	case EQUALIZER_STORE:
		for ( ii = 0; ii < sizeof(st_EQ); ii++ )
		{
	        buf[180+ii] = *data;
	        data++;	    
		}
		buf[180+sizeof(st_EQ)] = GEN_checksum(&buf[180], sizeof(st_EQ));
		break;
	
	#ifdef ALARM_SUPPORT
	case ALARM_CTL:
	    for ( ii = 0; ii < sizeof(st_ALARM)*5; ii++)
	    {
	        buf[64+ii] = *data;
	        data++;	    
	    }
	    break;

	case ALARM_CKSUM:
		buf[164] = *data;
		break;
	#endif
	
	case UNFINISHED_ACTION:
		memcpy(&buf[paramID%256], data, 128);
		break;

	default: // set one-word parameter.
		buf[paramID] = *data;
		break;
	}

	NAND_writeSec(sec, buf, FALSE );

	return TRUE;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
