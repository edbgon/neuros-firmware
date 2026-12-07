/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides parent record state handle.
///
/// <B>REVISION</B>
/// @li 12/11/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/26/2004 M.GAO	<br>
///		Shut down HDD if recording is canceled, unpause recording before stopping.
/// @li 01/30/2004 M.GAO	<br>
///		Single click of HISI will stop recording.
/// @li 03/08/2004 M.GAO	<br>
///		Return to Radio state if FM recording is terminated.
/// @li 03/22/2004 M.GAO	<br>
///		Added audio file full path support.
/// @li 06/03/2004 M.GAO	<br>
///		Increase low battery threshold upon recording start.
/// @li 07/06/2004 M.GAO	
///		Added recordings auto-recovery support.
///
/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_main.h"
#include "../system/sys_hardware.h"
#include "../system/sys_param.h"
#include "../system/sys_clock.h"
#include "../audio/audio.h"
#include "../encoder/encoder.h"
#include "../coder/coder.h"
#include "../battery/battery.h"
#include "ui.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

// Record file creation error code definition.
typedef enum 
{
	RFC_NULL,
	RFC_DISKFULL,
	RFC_SUCCESS
} RFC_ERR;

static RFC_ERR _createRecFile(char *, ES_SOURCE);
static void _loadRecorderTmplt(const char *, int);
static void _stopRecord(void);
static void _updateLevelBarGraphs(void);
static void _gainDisplay(void);
static void _gainUp(void);
static void _gainDown(void);
static void _updateRecordTime(ULONG);

/*-- STATIC DATA ------------------------------------------------------------*/
static HMENU			menu = INVALID_MENU_HDL;
static USHORT			iconCount;

/*-- GLOBAL DATA ------------------------------------------------------------*/
extern st_AUDIOENERGY LeftInputEnergy;
extern st_AUDIOENERGY RightInputEnergy;

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_PSF_record, ".record_code")
///
/// Function serves as the parent record state handle.
/// 
/// @param msgIN
///			Input message.
/// @return
///			Next state.
///
PARENT_STATE UI_PSF_record( st_MSG * msgIN )
{	
	MSG_ID      	id = msgIN->id;     
    MSG_DATA		d1 = msgIN->d1; 
    MSG_DATA		d2 = msgIN->d2;
	ULONG			recordIconList[4] = {	(ULONG)graf_icon_record1,
											(ULONG)graf_icon_record2,
											(ULONG)graf_icon_record3,
											(ULONG)graf_icon_record4};
	switch(id)
	{
	case SYS_MSG_ID:
		
		switch(d1)
		{
			case SSTATE_START:
	    	{
	    		SYS_clockSetup(CLOCK_MP3RECORD);
	    		BAT_setLowThreshold(0x3a66); //3.65V*4096.
	    		
	    		ENCODER_setSource((ES_SOURCE)d2);
	    		
	    		Audio.freeSpace = FAT_freeSpace(SYS_isHDDpresent()?DISK_C:DISK_D);
	    		if(Audio.freeSpace < DISK_RESERVED_SPACE)
	    		{
	    			UI_msgbxCreate(MSGBX_DISKFULL);
	    			return P_RECORD;
	    		}
	    		
	    		if(RFC_SUCCESS != _createRecFile(Ui.path, (ES_SOURCE)d2))
	    		{
	    			return P_NULL;
	    		}
	    		
	    		AUDIO_initInterface(ENCODER_getAudioMode((USHORT)d2), 
	    							ENCODER_getAudioFormat(), 0, 0);
				AUDIO_setInterface(AI_START);

	    		_loadRecorderTmplt(Ui.fname, (int)d2);
	    		menu = mMENU_create((void *)&MENU_buf[0]);
	    		_gainDisplay();
	    		_updateRecordTime(0);
	    		TMR_create(TMR_RECORDER_VU,	10,	TRECVUMETER, 0, AUTO_RELOAD);
	    		TMR_create(TMR_RECORDER, 20, TRECANIMATION, 0, AUTO_RELOAD);
	    		iconCount = 0;
	    		
	    		return P_RECORD;
	    	}
	    	case SSTATE_END:
	    	{
	    		_stopRecord();
	    		return P_RECORDDONE;
	    	}
	    	case SAUDIOTIME_UPDT:
	    	{
	    		_updateRecordTime(SYS_getCurRecordDuration());
	    		return P_RECORD;
	    	}
	    	case SMSGBOX_EXIT:
	    	{
	    		if(MENU_curMsgbx() == MSGBX_DISKFULL) 
	    		{
	    			SYS_usbEnabled();
	    			SYS_recordNotActive();
	    			return (Audio.mode == AM_RECFM) ? P_RADIO: P_NULL;
	    		}
	    		break;
	    	}
	    	case SMEDIAFULL:
	    	{
	    	}
		}	
    	break;
    
    case TMR_MSG_ID:
    	switch(d1)
    	{
    		case TRECANIMATION:
    		{
    			// 'nested' is used to indicate pause of recording. This flag
				// is taken from TI's sample code.
				if(Encoder.encode.nested == 0)
				{				
					ULONG	dptr;
					// Update recorder icon display if not paused.
					if(++iconCount >= 4) iconCount = 0;
					dptr = recordIconList[iconCount];
	    			mMENU_update(menu, 3, dptr, FALSE);
	    			mMENU_refresh(menu);					
				}
    			break;
    		}	
    		case TRECVUMETER:
    		{
    			unsigned short  i;
    			char			strLevel[8];
    			LeftInputEnergy.SlowPeakdB = AUDIO_Convert2dB(&LeftInputEnergy.SlowPeak);
				RightInputEnergy.SlowPeakdB = AUDIO_Convert2dB(&RightInputEnergy.SlowPeak);
				LeftInputEnergy.FastPeakdB = AUDIO_Convert2dB(&LeftInputEnergy.FastPeak);
				RightInputEnergy.FastPeakdB = AUDIO_Convert2dB(&RightInputEnergy.FastPeak);
				
				LeftInputEnergy.FastPeakdB = (LeftInputEnergy.FastPeakdB > 60)? 60 : LeftInputEnergy.FastPeakdB;
				RightInputEnergy.FastPeakdB = (RightInputEnergy.FastPeakdB > 60)? 60 : RightInputEnergy.FastPeakdB;

				// Do Left Level
				i = 0;
				if (LeftInputEnergy.SlowPeakdB != 0) strLevel[i++] = '-';
				i += GEN_int2ASCII( LeftInputEnergy.SlowPeakdB, &strLevel[i], FALSE, 0);
				strLevel[i++] = 'd';
				strLevel[i++] = 'B';
				strLevel[i++] = '\0';
				mMENU_update(menu, 5, (ULONG)strLevel, FALSE);
		
				// Do Right Level		
				i = 0;
				if (RightInputEnergy.SlowPeakdB != 0) strLevel[i++] = '-';
				i += GEN_int2ASCII( RightInputEnergy.SlowPeakdB, &strLevel[i], FALSE, 0);
				strLevel[i++] = 'd';
				strLevel[i++] = 'B';
				strLevel[i++] = '\0';
				mMENU_update(menu, 6, (ULONG)strLevel, FALSE);
				_updateLevelBarGraphs();
				mMENU_refresh(menu);
				break;	
			}
    	}
    	break;
    	
    case KBD_MSG_ID:
    	switch(d1)
    	{
    		case KEY_BACK:
    		case KEY_HISI:
    			_stopRecord();
    			
    			if( 3 > SYS_getCurRecordDuration())
    			{
    				FAT_delete(Ui.path);
    				
    				if (SYS_isHDDpresent()) HDD_setPowerMode(HDD_POWEROFF, 0);
    				
    				return (SYS_isRadioActive())? P_RADIO: P_NULL;
    			}

    			return P_RECORDDONE;
    			
    		case KEY_PLAY:
    			// 'nested' is used to flag out media write. This flag
				// is taken from TI's sample code.
    			if(Encoder.encode.nested) 
    			{
    				Encoder.encode.nested = 0;				
					// Clear pause display.
					mMENU_update(menu, 9, 0, FALSE);
				}
				else
				{
    				Encoder.encode.nested = 1;				
					// Set pause display.
					mMENU_update(menu, 8, 0, FALSE);
				}
				mMENU_refresh(menu);
	    		return P_RECORD;
	    		
	    	case KEY_UP:
	    	case KEY_HUP:
	    	case KEY_RUP:
	    		_gainUp();
				return P_RECORD;
				
	    	case KEY_DOWN:
	    	case KEY_HDOWN:
	    	case KEY_RDOWN:
	    		_gainDown();
				return P_RECORD;
    	}
    	break;
    }
    
    return P_RECORD;
}


#pragma CODE_SECTION(_loadRecorderTmplt, ".sram1_resident")
// Function loads the recorder tmplate data.
static void _loadRecorderTmplt( const char * pFname, int src )
{

	MENU_buf[0] = DP_RECORDER;
	
	// data structure.
	// 0: 	file name data pointer.
	// 1:	audio source
	MENU_buf[1] = (int)pFname;	
	MENU_buf[2] = src; 
}

//#pragma CODE_SECTION(_createRecFile, ".record_code")
#pragma CODE_SECTION(_createRecFile, ".sram1_resident")
// Function creates the record file.
static RFC_ERR _createRecFile(char * fname, ES_SOURCE source)
{
	char *		pC;
	char 		strRECORDDIR[16];
	
	GEN_readXstr((ULONG)text_recordDir, (USHORT*)strRECORDDIR, 16);

	if(SYS_isHDDpresent())	strcpy(fname, strDISKC);
	else                    strcpy(fname, strDISKD);
	
	strcat(fname, strRECORDDIR);
	Ui.fname = Ui.path + strlen(strRECORDDIR) + 4;
	pC = Ui.fname - 1;
	*pC++ = '/';
	
	// Prefix source identifier.
	switch( source )
	{	
	case ES_RADIO:
		*pC++ = 'F';
		*pC++ = 'M';
				
		// Station to string.
		pC += GEN_int2ASCII(sysParam.station, pC, FALSE, 0);
		*pC++ = ' ';
		break;
		
	case ES_LINEIN:
		*pC++ = 'L';
		*pC++ = 'i';
		*pC++ = 'n';
		*pC++ = 'e';		
		*pC++ = ' ';		
		break;
		
	case ES_MIC:
	default:		
		*pC++ = 'M';
		*pC++ = 'i';
		*pC++ = 'c';
		*pC++ = ' ';
		break;
	}
	
	// Get current time.
	pC   += UI_currentTimeString(pC);
	*pC++ = '.';
	#ifdef WAV_SUPPORT
	if(sysParam.recQuality >= WAV_RECQUALITY_INDEX)
	{
		/* Suffix .wav extension. */
		#ifdef REC_FLAC
		if(UI_isRecFlac())
		{
			*pC++ = 'f';
			*pC++ = 'l';
			*pC++ = 'a';
			*pC++ = 'c';
		}
		else
		#endif
		{
			*pC++ = 'w';
			*pC++ = 'a';
			*pC++ = 'v';
		}
	}
	else
	#endif
	{
		/* Suffix .mp3 extension. */
		*pC++ = 'm';
		*pC++ = 'p';
		*pC++ = '3';
	}
	*pC = 0;

	if (SYS_isHDDpresent()) FAT_cd(strDISKC);
	else 					FAT_cd(strDISKD);
				
	if(FAT_cd(strRECORDDIR) == FALSE)
	{
		if( FALSE == FAT_mkdir(strRECORDDIR)) 	return RFC_NULL;
		if( FALSE == FAT_cd(strRECORDDIR))		return RFC_NULL;	
	}

	// In order to write back file size into WAV header.
	if(NULL == FAT_bfopen(fname, r_b, &Audio.file)) return RFC_NULL;
	FAT_fseek(&Audio.file, 0, SEEK_HEAD);
	
	#ifdef WAV_SUPPORT
	if(sysParam.recQuality >= WAV_RECQUALITY_INDEX)	
	{
		unsigned short hdr[sizeof(st_WAVHEADER)-2];
		#ifdef REC_FLAC
		if(UI_isRecFlac())
		{
			ENCODER__flacheader(hdr);
			FAT_fwrite(&Audio.file, hdr, FLAC_HDRWORDS);
		}
		else
		#endif
		{
			ENCODER__createWaveHeader(hdr);
			FAT_fwrite(&Audio.file, hdr, sizeof(st_WAVHEADER)-2);
		}
	}
	#endif
	
	// Create history.
	{
		unsigned short history[128];
		
		history[0] = UNFINISHED_RECORDING;
		history[1] = source;
		history[2] = sysParam.recQuality;
		history[3] = 0;
		memcpy(&history[4], Ui.path, strlen(Ui.path)+1);
		SYS_setParams(UNFINISHED_ACTION, (void *)history);
		FAT_flushDisk(DISK_D);
	}
	
	return RFC_SUCCESS;
}


//#pragma CODE_SECTION(_stopRecord, ".record_code")
#pragma CODE_SECTION(_stopRecord, ".sram1_resident")
// Function stops current recording.
static void _stopRecord(void)
{
	Encoder.encode.nested = 0;	
	BAT_setLowThreshold(0x3999); //3.60V*4096.

	mMENU_action(menu, MENU_CLOSE);	
	TMR_delete(TMR_RECORDER);
	TMR_delete(TMR_RECORDER_VU);
				
	AUDIO_setInterface(AI_SHUTDOWN);

	#ifdef REC_FLAC
	if((AF_WAV == Audio.format) && UI_isRecFlac())
	{
		// bobris: number of samples into STREAMINFO.
		unsigned long	n = ENCODER__flacsamples();
		unsigned short	w[2];

		w[0] = (unsigned short)(n >> 16);
		w[1] = (unsigned short)n;
		FAT_fseek(&Audio.file, 11, SEEK_HEAD);
		FAT_fwrite(&Audio.file, w, 2);
		// and the smallest and largest frame sizes (bytes 12-17)
		{
			unsigned short s[3];
			ENCODER__flacsizes(s);
			FAT_fseek(&Audio.file, 6, SEEK_HEAD);
			FAT_fwrite(&Audio.file, s, 3);
		}
	}
	else
	#endif
	#ifdef WAV_SUPPORT
	if(AF_WAV == Audio.format)
	{			
		unsigned short	tmpFileSize[2];
		File *          file = &Audio.file;

		// Write file size into wav header (ChunkSize) counted by bytes. 
		tmpFileSize[0] = ((file->size * 2) - 8) & 0x0FFFF;
		tmpFileSize[0] = (tmpFileSize[0] << 8) | ((tmpFileSize[0] >> 8) & 0x0FF);
				
		tmpFileSize[1] = (((file->size * 2) - 8) >> 16) & 0x0FFFF;
		tmpFileSize[1] = (tmpFileSize[1] << 8) | ((tmpFileSize[1] >> 8) & 0x0FF);
				
		FAT_fseek(file, 2, SEEK_HEAD);
		FAT_fwrite(file, &tmpFileSize[0], 2);
				
		// Write data chunk size into wav header (data SubchunkSize). 
		tmpFileSize[0] = ((file->size * 2) - 44)  & 0x0FFFF;
		tmpFileSize[0] = (tmpFileSize[0] << 8) | ((tmpFileSize[0] >> 8) & 0x0FF);
				
		tmpFileSize[1] = (((file->size * 2) - 44) >> 16) & 0x0FFFF;
		tmpFileSize[1] = (tmpFileSize[1] << 8) | ((tmpFileSize[1] >> 8) & 0x0FF);
				
		FAT_fseek(file, 20, SEEK_HEAD);
		FAT_fwrite(file, &tmpFileSize[0], 2);
	}
	#endif
	
	FAT_fclose(&Audio.file);
}


#pragma CODE_SECTION(_updateLevelBarGraphs, ".record_code")
// Function to update the level bar graph meters.
static void _updateLevelBarGraphs( void )
{
	#define BG_ULY	96
	#define BG_BRY	100
	st_BRUSH		brush;
	st_RECT			rect;

	// first, let's fill bars will all black
	brush.clr = CLR_03;
	LCD_setBrush(&brush);

	rect.ul.x = 0;
	rect.ul.y = BG_ULY;
	rect.br.x = 127;
	rect.br.y = BG_BRY;
	LCD_drawRect(&rect);
	
	// Clear the center.
	rect.ul.x = 63;
	rect.ul.y++;
	rect.br.x = 64;
	rect.br.y--;
	LCD_setBrush(NULL);
	LCD_drawRect(&rect);

	// Left bar.
	rect.ul.x = 1;
	rect.br.x = 61 - LeftInputEnergy.FastPeakdB;
	LCD_setBrush(NULL);
	LCD_drawRect(&rect);
	
	// Right bar.
	rect.ul.x = 66 + RightInputEnergy.FastPeakdB;
	rect.br.x = 126;
	LCD_setBrush(NULL);
	LCD_drawRect(&rect);
}

#pragma CODE_SECTION(_gainDisplay, ".record_code")
// Function updates gain display.
static void _gainDisplay(void)
{
	unsigned short i;
	int            k;
	char           strLevel[8];	    		
		
	// Update gain display
	i = 0;
	k = (AM_RECMIC == Audio.mode)? sysParam.micGain:sysParam.gain;
	strLevel[i++] = 'G';
	strLevel[i++] = ':';
	if (k < 0)
	{
		strLevel[i++] = '-';
		k = -1*k;
	}
	i += GEN_int2ASCII( k, &strLevel[i], FALSE, 0);
	strLevel[i++] = 'd';
	strLevel[i++] = 'B';
	strLevel[i]   = 0;
	mMENU_update(menu, 7, (ULONG)strLevel, FALSE);
	mMENU_refresh(menu);
}


#pragma CODE_SECTION(_gainUp, ".record_code")
// Function increase recording gain.
static void _gainUp(void)
{
	if(AM_RECMIC == Audio.mode)		
	{
		sysParam.micGain += 20;
		if (sysParam.micGain > MAX_MIC_GAIN) sysParam.micGain = MAX_MIC_GAIN;
	}
	else
	{		
		sysParam.gain++;
		if (sysParam.gain > MAX_LINE_GAIN) sysParam.gain = MAX_LINE_GAIN;
	}
	
	CODEC_gain();
	_gainDisplay();
}


#pragma CODE_SECTION(_gainDown, ".record_code")
// Function decrease recording gain.
static void _gainDown(void)
{
	if(AM_RECMIC == Audio.mode)		
	{
		sysParam.micGain -= 20;
		if (sysParam.micGain < MIN_MIC_GAIN) sysParam.micGain = MIN_MIC_GAIN;
		CODEC__spiWrite(AIC23REG_APATH | 0x0040); // +0dB
	}
	else
	{		
		sysParam.gain--;
		if (sysParam.gain < MIN_LINE_GAIN) sysParam.gain = MIN_LINE_GAIN;
	}
	CODEC_gain();
	_gainDisplay();
}


#pragma CODE_SECTION(_updateRecordTime, ".record_code")
// Function updates the record time display.
static void _updateRecordTime(ULONG t)
{
	char 	strDuration[16];
	GEN_createTimeString(t, strDuration);			
	mMENU_update(menu, 4, (ULONG)strDuration, FALSE);
	mMENU_refresh(menu);
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
