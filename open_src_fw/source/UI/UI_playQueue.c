/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides play queue management rountines.
///
/// <B>REVISION</B>
/// @li 11/11/2003 M.GAO	<br>
///     Initial creation.
///	@li 01/14/2004 M.GAO	<br>
///		Set up various DB play source based on root DB ID.
/// @li 01/16/2004 M.GAO	<br>
///		Fix of typo from 'qActv' to 'q' which might have caused various
///		play queue issues.
/// @li 01/20/2004 M.GAO	<br>
///		Check to support Random playback if actvItem is DONTCARE.
/// @li 01/27/2004 M.GAO	<br>
///		Alway query the first entry to reinitialize the DB query 
///		interface when reset MyMix. 
///		KNOWN ISSUE: Removing the current play track from MyMix will
///						NOT stop its playback.
/// @li 01/30/2004 M.GAO	<br>
///		Reference various media format string defined globally to save 
///		data space.
/// @li 02/06/2004 M.GAO	<br>
///		Added code to advance play queue without modifying the cache structure.
/// @li 02/09/2004 M.GAO	<br>
///		Preserve random pattern if playback history is available.
/// @li 03/24/2004 M.GAO	<br>
///		Properly handle cache if file pointed to by queue does not exist.
/// @li 04/05/2004 M.GAO	<br>
/// 	DB ID passed in is always root.
/// @li 06/08/2004 M.GAO
///		Power off HDD after play queue access, thus to prevent contiguous HDD
///		spinning after auto-resume.
///
/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../decoder/gapless.h"	// bobris: gapless Ogg
#include "../system/sys_main.h"
#include "../system/sys_clock.h"
#include "playQ.h"
#include "ui_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
static st_PLAYQ * _playQnext(st_PLAYQ *);
static AUDIO_FORMAT _getMediaType( const char *);
static BOOL _interpretRecord(st_DBINFO *, DB_DATA *, st_PLAYQ *);
static void _qInit(st_PLAYQ *);
static USHORT _prime(USHORT, USHORT);
static USHORT _initRandomMode(USHORT);

#define QRET(x)	{DB_UNLOCK(); return(x);}

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
st_PLAYQGBL qGbl;

static DB_HDL 			dbHdl = DB_INVALID_HDL;
static st_DBINFO * 		pInfo;

static st_PLAYQ *		qHead;
static st_PLAYQ *		qTail;
static st_PLAYQ *		qActv;
static st_PLAYQ *		qCache;
static st_PLAYQ 		playQUEUE[MAX_QED_TRACKS];


/*-- FUNCTIONS --------------------------------------------------------------*/

#pragma CODE_SECTION(UI_setupPlayQ, ".decoder_code")
//
/// Function sets up the play queue.
///
/// @param id
/// 		DB ID.
/// @param fldIdx
///			DB field index.
/// @param entry
///			DB field entry.
/// @param actvItem
///			Root entry.
/// @return
///			Queue pointer if queue is not empty, otherwise NULL.
///
st_PLAYQ * UI_setupPlayQ(DB_ID id, DB_FIELDIDX fldIdx, DB_ENTRY entry, USHORT actvItem)
{
	USHORT			itemNum;
	USHORT			record[DB_MAXRECLEN];
	USHORT *		pD = &record[0];
	File *			fp;
	BOOL			bTrackFound = TRUE;
	
	_qInit(NULL);
	qGbl.totalTracks  = 0;
	qGbl.flag         = 0;
	qGbl.playlist[0]  = 0;
	qGbl.playCounter  = 1;
	
	if(DB_INVALID_ID == id)
	{ // Start of none-DB support.
		qGbl.totalTracks     = 1;
		qActv->actvTrack = 1;
		strcpy(qActv->fname, Ui.path);
		qActv->artist[0] = 0;
		strcpy(qActv->title, Ui.fname);
		qActv->album[0]      = 0;
		qActv->genre[0]      = 0;
		//qActv->playlist[0]   = 0;
		qActv->recordings[0] = 0;
		qActv->duration      = Audio.duration;
		qActv->size	         = 0; // don't care.
	} // End of none-DB support.
	else	
	{
		DB_LOCK(SYS_FOREVER);
		// Check DB to fill up the queue.

 		if(id == DBnav.audio)
		{ // Start of Audio DB support.	
			UI_setPlaySource(PLAY_FROM_AUDIODB);
			
			#ifdef M3U_SUPPORT
			// Clear queue.
			if(UI_m3uEntryNum(0)) UI_m3uClear(0);
			#endif
			
			if( -1 == fldIdx ) fldIdx = 0;

			DB_queryClose(dbHdl);
			dbHdl = DB_queryFirst(id, fldIdx, entry, 1, NULL);
			if(dbHdl == DB_INVALID_HDL) QRET(NULL);
			
			pInfo = DB_info(dbHdl);
			
			if(fldIdx)
			{
				itemNum = pInfo->numOfPAIent;
			}
			else
			{
				itemNum = pInfo->numOfSAIent;
			}
			
			if(itemNum <= 1) 
			{
				DB_queryClose(dbHdl);
				QRET(NULL);
			}
			
			qGbl.totalTracks = itemNum-1;	
			
			if(DONTCARE == actvItem)
			{
				if( (2 == sysParam.shuffle)&&(qGbl.totalTracks > 1) )
				{
					do
					{
						actvItem = rand()%qGbl.totalTracks;
					} while(actvItem == 0);
				}
				else actvItem = 1;
			}			
			qActv->actvTrack = actvItem;
		
			bTrackFound = FALSE;
			if(TRUE == DB_queryNext(dbHdl, actvItem, (DB_DATA *)record))
			{	
				qActv->mdb = ((ULONG)(*pD)<<16)|*(pD+1);
				if(TRUE == _interpretRecord(pInfo, (DB_DATA*)(pD+2), qActv))
				{ 
					// Hard coded to detect playlist access.
					if(fldIdx == 1) 
					{
						DB_HDL hdl;
						USHORT record[DB_MAXRECLEN];
						
						qGbl.flag |= F_PLAYQGBL_FROMPLAYLIST;
						hdl = DB_queryFirst(DB_childID(DBnav.audio, 1), 0, 0, entry, record);
						if(DB_INVALID_HDL != hdl)
						{
							DB_getField(record+2,0,(DB_DATA*)qGbl.playlist,&DB_qinfo[hdl]);
							DB_queryClose(hdl);
						}
					}	
					bTrackFound = TRUE;		
				}
			}
		} // End of Audio DB support.
		else if(0x1234 == id)
		{ // Start of play queue support.
			#ifdef M3U_SUPPORT
			UI_setPlaySource(PLAY_FROM_PLAYQ);
			itemNum = UI_m3uEntryNum(0);
			if(itemNum < 1) 
			{
				QRET(NULL);
			}
			
			qGbl.totalTracks = itemNum;	
			qActv->actvTrack   = actvItem;
			bTrackFound = FALSE;
			if(SYS_isHDDpresent())
			{
				qActv->fname[0] = 'C';
				qActv->fname[1] = ':';
			}
			else
			{
				qActv->fname[0] = 'D';
				qActv->fname[1] = ':';
			}
			if(TRUE == UI_m3uGet(0, actvItem,
									qActv->fname+2,
									qActv->artist,
									qActv->title,
									qActv->album,
									qActv->genre,
									&qActv->duration,
									&qActv->size ) )
			
					bTrackFound = TRUE;
			else	bTrackFound = FALSE;
			qGbl.flag |= F_PLAYQGBL_FROMPLAYQ;
			#endif
		} // End of play queue support.
		else
		{ // Start of HiSi DB support.
			if(id == DBnav.failedhisi)
			{
				UI_setPlaySource(PLAY_FROM_FAILEDHISI);
			}
			else if(id == DBnav.idedhisi)
			{
				UI_setPlaySource(PLAY_FROM_IDEDHISI);
			}
			else
			{
				UI_setPlaySource(PLAY_FROM_UNIDEDHISI);
			}
			
			fldIdx = 0;
			DB_queryClose(dbHdl);
			dbHdl = DB_queryFirst(id, fldIdx, entry, actvItem, NULL);
			if(dbHdl == DB_INVALID_HDL) QRET(NULL);
			pInfo = DB_info(dbHdl);

			itemNum = pInfo->numOfSAIent;
			
			if(itemNum <= 1) 
			{
				DB_queryClose(dbHdl);
				QRET(NULL);
			}
			
			qGbl.totalTracks = itemNum-1;	
			qActv->actvTrack   = actvItem;
		
			bTrackFound = FALSE;
			if(TRUE == DB_queryNext(dbHdl, actvItem, (DB_DATA *)record))
			{
				qActv->mdb = ((ULONG)(*pD)<<16)|*(pD+1);
				if(TRUE == _interpretRecord(pInfo, (DB_DATA*)(pD+2), qActv))
				{
					bTrackFound = TRUE;
				}
			}
		} // End of HiSi DB support.
		
		DB_UNLOCK();
	}
	
	if(TRUE == bTrackFound)
	{
		qActv->format = _getMediaType(qActv->fname);
		//UI_assert(qActv->format!=AF_NULL, UI_PLAYQUEUE3);
		
		fp = FAT_bfopen(qActv->fname, rb, &qActv->file);
		//UI_assert(fp!=NULL, UI_PLAYQUEUE);
		if(fp) FAT_fclose(fp);
		else qActv->format = AF_NULL;
	}
	else qActv->format = AF_NULL;
	
	//if(SYS_isHDDpresent()) HDD_setPowerMode(HDD_STANDBY_IMMEDIATE, 0);
	//if(SYS_isHDDpresent()) HDD_setPowerMode(HDD_SLEEP, 0);
	if(SYS_isHDDpresent()) HDD_setPowerMode(HDD_POWEROFF, 0);	
	
	if( (2 != sysParam.repeat)&&(2 == sysParam.shuffle) )
	{
		if( (SYS_isUseSavedRandomPattern())&&
			(sysParam.randomPattern < qGbl.totalTracks)&&
			(sysParam.randomPattern > 0)&&
			(qGbl.totalTracks%sysParam.randomPattern) )
		{	
			qGbl.trackStep = sysParam.randomPattern;
		}
		else qGbl.trackStep =  _initRandomMode(qGbl.totalTracks);
	}
	else qGbl.trackStep = 1;
	
	if(AF_NULL != qActv->format) qGbl.flag |= F_PLAYQGBL_TRACKVALID;
	return qActv;
}

#pragma CODE_SECTION(UI_playQshutdown, ".decoder_code")
///
/// Function shuts down the play queue and closes all opened handles if any.
///
void UI_playQshutdown( void )
{
	sysParam.randomPattern = qGbl.trackStep;
	
	DB_queryClose(dbHdl);
	if(SYS_isHDDpresent()) HDD_setPowerMode( HDD_POWEROFF, 0 );
	dbHdl = DB_INVALID_HDL;
}

#pragma CODE_SECTION(UI_playQreset, ".decoder_code")
///
/// Function resets the play queue if queue was generated out of Mymix.
///
/// @param mode
///			Reset mode, 0: record added, 
///						1: record removed, 
///						DONTCARE: shuffle mode change.
/// @return
///			TRUE if queue is not empty, otherwise FALSE.
///
BOOL UI_playQreset(int mode)
{
	if( 0x1234 == mode )
	{
		#ifdef M3U_SUPPORT
		UI_setPlaySource(PLAY_FROM_PLAYQ);
		qGbl.flag |= F_PLAYQGBL_FROMPLAYQ;
		qGbl.totalTracks = UI_m3uEntryNum(0);
		#endif
	}
	else if( mode != DONTCARE )
	{
		if(qGbl.flag & F_PLAYQGBL_FROMPLAYLIST)
		{
			char mymix[8];
			GEN_readXstr((ULONG)mymixRecord, (USHORT*)mymix, 8);		
			if(strcmp(qGbl.playlist, mymix+1) == 0) 
			{	
				if(0==mode)
				{
					qGbl.totalTracks++;
				}
				else if(1==mode)
				{
					if(1>=qGbl.totalTracks) return FALSE;
					qGbl.totalTracks--;
				}
				
				// Reopen DB query controls.
				DB_queryClose(dbHdl);
				dbHdl = DB_queryFirst(DBnav.audio, 1, 1, 1, NULL);
			}
		}
		else if( qGbl.flag & F_PLAYQGBL_FROMPLAYQ )
		{
			#ifdef M3U_SUPPORT
			if(0==mode)
			{
				qGbl.totalTracks++;
			}
			else if(1==mode)
			{
				if(1>=qGbl.totalTracks) return FALSE;
				qGbl.totalTracks--;
			}
			else return FALSE;
			#endif	
		}
	}
	
	_qInit(qActv);
	
	if( (2 != sysParam.repeat)&&(2 == sysParam.shuffle) )
	{
		qGbl.trackStep =  _initRandomMode(qGbl.totalTracks);
	}
	else qGbl.trackStep = 1;
	
	return TRUE;
}


#pragma CODE_SECTION(UI_getPlayQGbl, ".decoder_code")
///
/// Function fetches play queue global controls.
///
/// @return
///			Play queue global data pointer.
///
st_PLAYQGBL * UI_getPlayQGbl(void)
{
	return &qGbl;
}


#pragma CODE_SECTION(UI_playQnext, ".decoder_code")
///
/// Function advances the play queue.
///
/// @return
///			Play queue after being advanced.
///
st_PLAYQ * UI_playQnext(void)
{
	if(0 == qGbl.totalTracks) return NULL;
	
	if(qGbl.playCounter == qGbl.totalTracks)
	{
		qGbl.playCounter = 1;
		if(sysParam.repeat == 1) return NULL;
		else if(!(qGbl.flag&F_PLAYQGBL_TRACKVALID)) return NULL;
	}
	qActv = _playQnext(qActv);	
	qGbl.playCounter++;
	if(qActv)
	{
		if(AF_NULL != qActv->format) qGbl.flag |= F_PLAYQGBL_TRACKVALID;
	}
	return qActv;	
}


#pragma CODE_SECTION(UI_playQprevious, ".decoder_code")
///
/// Function moves the play queue backward.
///
/// @return
///			Play queue after being moved.
///
st_PLAYQ * UI_playQprevious(void)
{
	unsigned short 	actvTrack;
	USHORT			record[DB_MAXRECLEN];
	USHORT *		pD = &record[0];
	File *			fp;
	
	if( (0 == qGbl.totalTracks) || 
		((qGbl.totalTracks == 1)&&((qActv->size ==0)||(sysParam.repeat == 1))) )
	{
		return NULL;
	}
	
	if(sysParam.repeat == 2)
	{
		if(qActv->format != AF_NULL) return qActv;
		else return NULL;
	}
	
	if(qGbl.playCounter>1) qGbl.playCounter--;
	
	actvTrack = (qGbl.totalTracks+qActv->actvTrack-qGbl.trackStep)%qGbl.totalTracks;
	actvTrack = (actvTrack==0)? qGbl.totalTracks:actvTrack;
	
	if(qActv != qHead)
	{
		// Track is queued already.
		qActv = qActv->prev;
		return qActv;
	}
	
	else
	{
		if(qTail->actvTrack == actvTrack)
		{
			// At head, and track is queued already, in which case 
			// the queue is big enough to hold all tracks.
			qActv = qTail; 
			return qActv;
		}
		
		// Queue track now.
		qActv = qActv->prev;
		qHead = qActv;
		
		if(qActv == qTail)
		{
			// Queue rollover.
			qTail = qTail->prev;
		}
		
		qActv->actvTrack = actvTrack;
	}
	
	DB_LOCK(SYS_FOREVER);
	
	qActv->format = AF_NULL;
	if(qGbl.flag & F_PLAYQGBL_FROMPLAYQ)
	{
		#ifdef M3U_SUPPORT
		if(SYS_isHDDpresent())
		{
			qActv->fname[0] = 'C';
			qActv->fname[1] = ':';
		}
		else
		{
			qActv->fname[0] = 'D';
			qActv->fname[1] = ':';
		}

		if(TRUE == UI_m3uGet(0, actvTrack,
								qActv->fname+2,
								qActv->artist,
								qActv->title,
								qActv->album,
								qActv->genre,
								&qActv->duration,
								&qActv->size ) )
		{
			qActv->format = _getMediaType(qActv->fname);
				
			fp = FAT_bfopen(qActv->fname, rb, &qActv->file);
			if(fp) FAT_fclose(fp);
			else qActv->format = AF_NULL;
		}
		#endif
	}
	else
	{
		if(TRUE == DB_queryNext(dbHdl, actvTrack, (DB_DATA *)record))
		{
			qActv->mdb = ((ULONG)(*pD)<<16)|*(pD+1);
			if(TRUE == _interpretRecord(pInfo, (DB_DATA*)(pD+2), qActv))
			{
				qActv->format = _getMediaType(qActv->fname);
				//UI_assert(qActv->format!=AF_NULL, UI_PLAYQUEUE3);
				
				fp = FAT_bfopen(qActv->fname, rb, &qActv->file);
				//UI_assert(fp!=NULL, UI_PLAYQUEUE1);
				if(fp) FAT_fclose(fp);
				else qActv->format = AF_NULL;
			}
		}
	}
	
	//if(SYS_isHDDpresent()) HDD_setPowerMode(HDD_STANDBY_IMMEDIATE, 0);
	//if(SYS_isHDDpresent()) HDD_setPowerMode(HDD_SLEEP, 0);
	if(SYS_isHDDpresent()) HDD_setPowerMode(HDD_POWEROFF, 0);
	DB_UNLOCK();
	return qActv;			
}


#pragma CODE_SECTION(UI_playQcurrent, ".decoder_code")
///
/// Function returns current active queue pointer.
///
/// @return
///			Current play queue.
///
st_PLAYQ * UI_playQcurrent(void)
{
	return qActv;
}


#pragma CODE_SECTION(UI_getCurrentAudioFileFromPlayQ, ".decoder_code")
///
/// Function returns current audio file pointer from play queue.
///
File * UI_getCurrentAudioFileFromPlayQ(void)
{
	return &qActv->file;
}


// bobris: gapless playback state, see DECODER/gapless.h. In on-chip IDATA so
// the media and coder tasks see it too (this file's .bss is in external
// SRAM data, which only the UI task's environment maps).
#pragma DATA_SECTION(Gapless, ".idata_resident")
st_GAPLESS Gapless;

#pragma CODE_SECTION(GAPLESS_arm, ".decoder_code")
void GAPLESS_arm(File * file, unsigned long duration)
{
	TSK_disable();
	if(GAP_REQUESTED == Gapless.state)
	{
		Gapless.file     = *file;
		Gapless.duration = duration;
		Gapless.state    = GAP_ARMED;
	}
	TSK_enable();
}

#pragma CODE_SECTION(GAPLESS_none, ".decoder_code")
void GAPLESS_none(void)
{
	TSK_disable();
	if(GAP_REQUESTED == Gapless.state) Gapless.state = GAP_NONE;
	TSK_enable();
}

#pragma CODE_SECTION(GAPLESS_disarm, ".decoder_code")
void GAPLESS_disarm(void)
{
	// Before the file switch only; the demux asks again if needed.
	TSK_disable();
	if(Gapless.state <= GAP_ARMED || GAP_NONE == Gapless.state) Gapless.state = GAP_IDLE;
	TSK_enable();
}

#pragma CODE_SECTION(UI_playQpeekNext, ".decoder_code")
///
/// bobris: the track UI_playQnext would return, without advancing the queue
/// (queues it if needed, like the cache look-ahead does).
///
st_PLAYQ * UI_playQpeekNext(void)
{
	if(0 == qGbl.totalTracks) return NULL;
	if(qGbl.playCounter == qGbl.totalTracks)
	{
		if(sysParam.repeat == 1) return NULL;
		else if(!(qGbl.flag&F_PLAYQGBL_TRACKVALID)) return NULL;
	}
	return _playQnext(qActv);
}

#pragma CODE_SECTION(UI_setCurrentAudioFileInPlayQ, ".decoder_code")
///
/// Function sets the current active audio file pointer in play queue.
///
void UI_setCurrentAudioFileInPlayQ(void)
{
	qCache = qActv;
}


#pragma CODE_SECTION(UI_getNextAudioFileFromPlayQ, ".decoder_code")
///
/// Function returns next audio file pointer from play queue.
///
/// @param setCacheFile
///			If non-zero, reset the cache file, otherwise seek next track only.
///
File * UI_getNextAudioFileFromPlayQ(int setCacheFile)
{
	st_PLAYQ * q = _playQnext(qCache);
	
	if(setCacheFile)
	{
		qCache = (q)? q:qCache;	
		if(AF_NULL != qCache->format) return &qCache->file;
	}
	
	return NULL;
}

#pragma CODE_SECTION(_playQnext, ".decoder_code")
// Function looks for next track in queue.
static st_PLAYQ * _playQnext(st_PLAYQ * q)
{
	unsigned short 	actvTrack;
	USHORT			record[DB_MAXRECLEN];
	USHORT *		pD = &record[0];
	File *			fp;
	
	if( (qGbl.totalTracks == 1)&&(
		(q->size ==0)||(sysParam.repeat == 1)) )
	{
		return NULL;
	}
	
	if(sysParam.repeat == 2)
	{
		if(q->format != AF_NULL) return q;
		else return NULL;
	}

	actvTrack = (q->actvTrack+qGbl.trackStep)%qGbl.totalTracks;
	actvTrack = (actvTrack==0)? qGbl.totalTracks:actvTrack;
	
	if(q != qTail)
	{
		// Track is queued already.
		q = q->next;
		return q;
	}

	else
	{
		if(qHead->actvTrack == actvTrack)
		{
			// At tail, and track is queued already, in which case 
			// the queue is big enough to hold all tracks.
			q = qHead; 
			return q;
		}
		
		// Queue track now.
		q = q->next;
		qTail = q;
		
		if(q == qHead)
		{
			// Queue rollover.
			//FAT_fclose(qHead->file);
			qHead = qHead->next;
		}
		q->actvTrack = actvTrack;
	}

	DB_LOCK(SYS_FOREVER);
	
	q->format = AF_NULL;
	
	if(qGbl.flag & F_PLAYQGBL_FROMPLAYQ)
	{
		#ifdef M3U_SUPPORT
		if(SYS_isHDDpresent())
		{
			qActv->fname[0] = 'C';
			qActv->fname[1] = ':';
		}
		else
		{
			qActv->fname[0] = 'D';
			qActv->fname[1] = ':';
		}

		if(TRUE == UI_m3uGet(0, actvTrack,
								q->fname+2,
								q->artist,
								q->title,
								q->album,
								q->genre,
								&q->duration,
								&q->size ) )
		{
			q->format = _getMediaType(q->fname);
				
			fp = FAT_bfopen(q->fname, rb, &q->file);
			if(fp) FAT_fclose(fp);
			else q->format = AF_NULL;
		}
		#endif
	}
	else
	{
		if(TRUE == DB_queryNext(dbHdl, actvTrack, (DB_DATA *)record))
		{
			q->mdb = ((ULONG)(*pD)<<16)|*(pD+1);
			if(TRUE == _interpretRecord(pInfo, (DB_DATA*)(pD+2), q))
			{
				q->format = _getMediaType(q->fname);
				//UI_assert(q->format!=AF_NULL, UI_PLAYQUEUE3);
				
				fp = FAT_bfopen(q->fname, rb, &q->file);
				//UI_assert(fp!=NULL, UI_PLAYQUEUE2);
				if(fp) FAT_fclose(fp);
				else q->format = AF_NULL;
			}
		}
	}
		
	//if(SYS_isHDDpresent()) HDD_setPowerMode(HDD_STANDBY_IMMEDIATE, 0);
	//if(SYS_isHDDpresent()) HDD_setPowerMode(HDD_SLEEP, 0);
	if(SYS_isHDDpresent()) HDD_setPowerMode(HDD_POWEROFF, 0);
	DB_UNLOCK();
	return q;			
}

#pragma CODE_SECTION(_getMediaType, ".decoder_code")
// Function returns the audio format based on file extention.
static AUDIO_FORMAT _getMediaType( const char * name)
{
	unsigned short 	ii;
	char *			pC;
	char			ext[5];

	memcpy(ext, name+strlen(name)-4, 5);
	pC = &ext[0];
	for(ii = 0; ii < 4; ii++) 
	{
		*pC = toupper(*pC);
		pC++;
	}
	
		 if (strcmp( &ext[0], strMP3EXT) == 0 )	return AF_MP3;
	else if (strcmp( &ext[0], strWMAEXT) == 0 )	return AF_WMA;
	else if (strcmp( &ext[0], strOGGEXT) == 0 )	return AF_OGG;
	else if (strcmp( &ext[0], strWAVEXT) == 0 )	return AF_WAV;
	#ifdef FLAC_SUPPORT
	else if (strcmp( &ext[0], strFLACEXT+1) == 0 )	return AF_FLAC;	// "song.flac"
	#endif
	else										return AF_NULL;

}

#pragma CODE_SECTION(_qInit, ".decoder_code")
// Function initializes the play queue structure.
static void _qInit(st_PLAYQ * qStart)
{
	USHORT actvTrack = 0;
	if(qStart) actvTrack = qStart->actvTrack;
	
	// Initialize queue to be a circular list.
	qActv = &playQUEUE[0];	
	qActv->actvTrack = 0;
	qActv->prev = &playQUEUE[MAX_QED_TRACKS-1];
	qActv->next = qActv+1;
	qActv++;
	while(qActv < &playQUEUE[MAX_QED_TRACKS-1])
	{
		qActv->actvTrack = 0;
		qActv->prev = qActv-1;
		qActv->next = qActv+1;
		qActv++;
	}
	qActv->actvTrack = 0;
	qActv->prev = qActv-1;
	qActv->next = &playQUEUE[0];
	
	if(qStart) 
	{
		qActv = qStart;
		qActv->actvTrack = actvTrack;
	}
	
	qHead =	qTail = qCache = qActv;
}

#pragma CODE_SECTION(_interpretRecord, ".decoder_code")
static BOOL _interpretRecord(st_DBINFO * dbInfo, DB_DATA * record, st_PLAYQ *q)
{
	DB_ID rootId = DB_rootID(dbInfo->id);
	
	if(DBnav.audio == rootId)
	{
		return UI_interpretAudioRecord(dbInfo, (USHORT *)record,
									q->fname,
									q->artist,
									q->title,
									q->album,
									q->genre,
									//q->playlist,
									NULL,
									q->recordings,
									&q->duration,
									&q->size );
	}
	else if(DBnav.idedhisi == rootId)
	{
		q->duration = 30;
		return UI_interpretIdentifiedHisiRecord(dbInfo, (USHORT *)record,
									q->fname,
									q->artist,
									q->title,
									q->album,
									q->genre,
									//q->playlist,
									NULL,
									q->recordings,
									NULL,
									&q->size );
	}
	else if(DBnav.unidedhisi == rootId)
	{
		q->duration = 30;
		return UI_interpretUnidentifiedHisiRecord(dbInfo, (USHORT *)record,
									q->fname,
									q->artist,
									q->title,
									q->album,
									q->genre,
									//q->playlist,
									NULL,
									q->recordings,
									NULL,
									&q->size );
	}
	else if(DBnav.failedhisi == rootId)
	{
		q->duration = 30;
		return UI_interpretFailedHisiRecord(dbInfo, (USHORT *)record,
									q->fname,
									q->artist,
									q->title,
									q->album,
									q->genre,
									//q->playlist,
									NULL,
									q->recordings,
									NULL,
									&q->size );
	}
	else SYS_die(UI_PLAYQUEUE_INTERPRETRECORD);
}

#pragma CODE_SECTION(_initRandomMode, ".decoder_code")
static USHORT _initRandomMode(USHORT total)
{
	USHORT i;
	USHORT upBound;
	USHORT lowBound;
	USHORT step;

	if (total < 3 ) return 1;

	// set random step boundry, if playlist is small(<10),
	// random step is at least 2. otherwise, it must bigger
	// than playlist's 1/4 size and less than 3/4 size. 
	// for example, if playlist has
	// 100 songs, the random step must bigger than 25 and less than 75, 
	// this makes the random mode more like "random".
	if (total > 10)
	{
		upBound = (USHORT)( ((unsigned long)total * 3) / 4);
		lowBound = total / 4;
	}
	else
	{
		lowBound = 2;
		upBound = 8;
	}
	
	do
	{
		step = rand() % total;
		if (step < lowBound) continue;		 
		while( (i = _prime(total, step)) >1 ) step /= i;
	} while ( (step < lowBound) || (step > upBound) );
	
	return step;
}

#pragma CODE_SECTION(_prime, ".decoder_code")
static USHORT _prime(USHORT a, USHORT b)
{
	USHORT temp;
	if (b > a)
	{
		temp = a;
		a = b;
		b = temp;
	}

	while(b)
	{
		temp = a % b;
		a = b;
		b = temp;
	}

	return a;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
