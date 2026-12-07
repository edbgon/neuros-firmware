/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// Play Queue support module C header file.
///
/// <B>REVISION</B>
/// @li 11/11/2003 M.GAO	<br>
///     Initial creation.
/// @li 02/06/2004 M.GAO	<br>
///		Modified UI_getNextAudioFileFromPlayQ function definition.
///

#ifndef PLAYQ__H
#define PLAYQ__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"
#include "../fat/fat.h"
#include "../audio/audio.h"

/*-- SHARED DEFINITIONS -----------------------------------------------------*/

#define MAX_QED_TRACKS		18
#define ARTIST_CHARNUM		64
#define TITLE_CHARNUM		128
#define ALBUM_CHARNUM		64
#define GENRE_CHARNUM		64
#define PLAYLIST_CHARNUM	64
#define RECORDINGS_CHARNUM  16

///
/// Play queue global structure definition.
typedef struct
{
	USHORT			playCounter;
	USHORT			totalTracks;
	USHORT			trackStep;
	USHORT			flag;
	char			playlist[PLAYLIST_CHARNUM];
} st_PLAYQGBL;
#define F_PLAYQGBL_FROMPLAYLIST	0x0001	// To tell if play was from playlist.
#define F_PLAYQGBL_TRACKVALID	0x0002	// To tell if at least one track is valid in queue.
#define F_PLAYQGBL_FROMPLAYQ	0x0004 	// To tell if play was from play queue.

///
/// Play queue structure definition.
typedef struct st_PLAYQ
{
	struct st_PLAYQ * 	prev;
	struct st_PLAYQ *	next;
	ULONG				mdb;
	ULONG				duration;	
	ULONG				size;
	File 				file;
	USHORT				actvTrack;	
	AUDIO_FORMAT 		format;
	char				fname[FAT_MAXLFN];
	char 				artist[ARTIST_CHARNUM];
	char 				title[TITLE_CHARNUM];
	char 				album[ALBUM_CHARNUM];
	char 				genre[GENRE_CHARNUM];	
	char				recordings[RECORDINGS_CHARNUM];
} st_PLAYQ;


/*-- GLOBAL DATA OBJECT REFERENCE -------------------------------------------*/


/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/
st_PLAYQ *		UI_setupPlayQ(DB_ID,DB_FIELDIDX,DB_ENTRY,USHORT);
st_PLAYQ *		UI_playQnext(void);
st_PLAYQ *		UI_playQpeekNext(void);	// bobris: gapless look-ahead
st_PLAYQ *		UI_playQprevious(void);
st_PLAYQ *		UI_playQcurrent(void);
BOOL			UI_playQreset(int);
void			UI_playQshutdown(void);
void			UI_setCurrentAudioFileInPlayQ(void);
File * 			UI_getCurrentAudioFileFromPlayQ(void);
File * 			UI_getNextAudioFileFromPlayQ(int);
st_PLAYQGBL *	UI_getPlayQGbl(void);

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* PLAYQ__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

