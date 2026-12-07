/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides preset support.
///
/// <B>REVISION</B>
/// @li 12/22/2003 M.GAO	<br>
///     Initial creation.
/// @li 03/24/2004 M.GAO	<br>
///		Added audio preset record checksum support.
/// @li 03/26/2004 M.GAO	<br>
///		Checksum the audio record to validate preset, instead of checksuming
///		access keys (artist name, playlist name etc.).
/// @li 05/04/2004 M.GAO	<br>
///		Added play queue support.

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "ui.h"
#include "ui_assert.h"
#include "../system/sys_main.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
#define MAX_PRESET 	5

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/

/*-- STATIC DATA -------------------------------------------------------------*/

/*-- GLOBAL DATA -------------------------------------------------------------*/

/*-- FUNCTIONS ---------------------------------------------------------------*/
#pragma CODE_SECTION(UI_isPresetValid, ".sram1_resident")
///
/// Function checks to see if there is a valid preset corresponding to
/// specific preset index. Function also marks corresponding preset to 
/// be invalid if it detects a corrupted one.
///
/// @param presetIdx
///				preset index starting from 1.
/// @return
///				TRUE if a valid preset is detected.
///
BOOL UI_isPresetValid( int presetIdx )
{
	st_PRESET * pPreset = &nandSysParam.preset[presetIdx];
	
	if(pPreset->type < PRESET_Invalid) 
	{
		if(pPreset->chksum == GEN_checksum((USHORT*)pPreset, 7))
		{
	        return TRUE;
	    }
	}
	pPreset->type = PRESET_Invalid;
	return FALSE;
}


#pragma CODE_SECTION(UI_isPresetStation, ".sram1_resident")
///
/// Function checks if specified FM radio station is a preset station or not. If
/// true, funciton returns the preset index.
///
/// @param station
/// 		FM channel in 100KHz.
/// @return
/// 		preset index starting from 1. -1 indicates station is not a valid 
///			preset one.
///
int UI_isPresetStation(USHORT station)
{
	int 			ii;
	st_PRESET * 	pPreset;
	
	pPreset = &nandSysParam.preset[1];
	
	for( ii = 1; ii <= MAX_PRESET; ii++)
	{		
		if(pPreset->type == PRESET_RADIO)
		{		
			if(pPreset->share.radio.station == station) return ii;				
		}
		pPreset++;		
	}
	return -1;
}


#pragma CODE_SECTION(UI_presetRadio, ".sram1_resident")
///
/// Function presets the specified radio station.
///
/// @param presetIdx
/// 			preset index starting from 1.
/// @param station
/// 		FM channel in 100KHz. 
///
void UI_presetRadio(int presetIdx, USHORT station)
{
	st_PRESET * 	pPreset = &nandSysParam.preset[presetIdx];
	
	pPreset->type                = PRESET_RADIO;
	pPreset->share.radio.station = station;
	pPreset->chksum              = GEN_checksum((USHORT*)pPreset, 7);
}


#pragma CODE_SECTION(UI_presetAudio, ".sram1_resident")
///
/// Function presets the specified audio playback controls.
///
/// @param presetIdx
///				preset index starting from 1.
/// @param dbID
///				Audio DB ID.
/// @param dbEntry
///				NEUROS audio database record entry.
/// @param fldEntry
///				NEUROS audio database field entry.
/// @param fldIdx
///				NEUROS audio database field index.
/// @param fptr
///				Bookmark file pointer.
///
void UI_presetAudio(int 		presetIdx, 
					DB_ID 		dbID,
					DB_ENTRY 	dbEntry, 
					DB_ENTRY 	fldEntry, 
					DB_FIELDIDX fldIdx,
					ULONG 		fptr )
{
	st_PRESET * 		pPreset = &nandSysParam.preset[presetIdx];
	st_AUDIOPRESET * 	pAP;
	USHORT				buf[DB_MAXRECLEN];
	DB_HDL				hdl;
	
	pAP = &pPreset->share.audio;
	if(0x1234 == dbID)
	{
		// Play queue support.
		pPreset->type = PRESET_PLAYQ;
		pAP->dbId     = 0x1234;
		pAP->dbEntry  = dbEntry;
		pAP->fptr     = fptr;
		pPreset->chksum = GEN_checksum((USHORT*)pPreset, 7);
		return;
	}
	
	// Hard-coded to check preset category.
	switch(fldIdx)
	{
		case 1: pPreset->type = PRESET_PLAYLIST; 	break;
		case 2: pPreset->type = PRESET_ARTIST; 		break;
		case 3: pPreset->type = PRESET_ALBUM; 		break;
		case 4: pPreset->type = PRESET_GENRE; 		break;
		case 5: pPreset->type = PRESET_RECORDINGS; 	break;
		default: pPreset->type = PRESET_SONGS; 		break;
	}
	//pPreset->type = PRESET_AUDIO;
	pAP->dbId     = dbID;
	pAP->dbEntry  = dbEntry;
	pAP->fldEntry = fldEntry;
	pAP->fldIdx   = fldIdx;
	pAP->fptr     = fptr;
	pPreset->chksum = GEN_checksum((USHORT*)pPreset, 7);
	
	// Apply checksum logic only to formal presets.
	if(0 != presetIdx)
	{
		// Calculate record checksum.
		//if(pPreset->type == PRESET_SONGS)
			hdl = DB_queryFirst(pAP->dbId, pAP->fldIdx, pAP->fldEntry, pAP->dbEntry, buf);
		//else 
		//	hdl = DB_queryFirst(DB_childID(pAP->dbId, pAP->fldIdx), 0, 0, pAP->fldEntry, buf);
	
		if(hdl != DB_INVALID_HDL)
		{
			nandSysParam.audioPresetChksum[presetIdx] = GEN_checksum(buf+3, strlen((const char*)buf+3));
			DB_queryClose(hdl);
		}
	}
}

#pragma CODE_SECTION(UI_audioPresetUpdate, ".sram1_resident")
///
/// Function checks to update the audio preset per to DB changes made.
///
/// @param dbChange
///			DB change mode, 1, record insertion, -1, record deletion.
///
void UI_audioPresetUpdate(int dbChange)
{
	int ii;
	st_PRESET * 		pPreset = &nandSysParam.preset[1];
	st_AUDIOPRESET * 	pAP;
	USHORT				buf[DB_MAXRECLEN];
	DB_HDL				hdl;
	unsigned int		check;
	unsigned int 		fldEntry;
	unsigned int		dbEntry;
	for(ii = 1; ii < 6; ii++ )
	{
		if( (pPreset->type >= PRESET_AUDIO)&&(pPreset->type <= PRESET_RECORDINGS) )
		{
			pAP = &pPreset->share.audio;
			fldEntry = pAP->fldEntry;
			dbEntry  = pAP->dbEntry;
			
			check = 0;
			while(check < 3)
			{
				//if(pPreset->type == PRESET_SONGS)
					hdl = DB_queryFirst(pAP->dbId, pAP->fldIdx, fldEntry, dbEntry, buf);
				//else 
				//	hdl = DB_queryFirst(DB_childID(pAP->dbId, pAP->fldIdx), 0, 0, fldEntry, buf);
			
				if(hdl != DB_INVALID_HDL)
				{
					DB_queryClose(hdl);
					if(nandSysParam.audioPresetChksum[ii] == GEN_checksum(buf+3, strlen((const char*)buf+3)))
					{
						//pPreset->type = PRESET_AUDIO;
						pAP->dbEntry  = dbEntry;
						pAP->fldEntry = fldEntry;
						pPreset->chksum = GEN_checksum((USHORT*)pPreset, 7);
						break;
					}
				}
				
				switch(check)
				{
					case 0: 
						dbEntry += dbChange;
						check++;
						break;
						
					case 1:
						dbEntry = pAP->dbEntry;
						fldEntry++;
						check++;
						break;
						
					case 2:
						pPreset->type = PRESET_Invalid;
						check++;
						break; 
				}
			}
		}
		
		pPreset++;	
	}	
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
