/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module inserts record to various DB.
///
/// <B>REVISION</B>
/// @li 12/27/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/19/2004 M.GAO	<br>
///		Reserve space for record delimiters to prevent
///		memory corruption.
/// @li 03/24/2004 M.GAO	<br>
///		Added audio preset integrity check after deletion and insertion.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_main.h"
#include "../system/sys_clock.h"
#include "../db/db.h"
#include "ui.h"
#include "ui_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
static unsigned short _processDBchar(unsigned long, char *);
static char * _constructRecord(const char *);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_insertHisiRecord, ".hisidone_code")
///
/// Function inserts a HiSi clip to unidentified HiSi database.
///
/// @param pTitle
///			Title string.
/// @param pSrc
///			HiSi source string embedded with hisi source identifier.
/// @param pPath
///			HiSi clip full path.
/// @return
///			TRUE if record successfully inserted, otherwise FALSE.
///
BOOL UI_insertHisiRecord( const char * pTitle, 
						  const char * pSrc,
						  const char * pPath )
{	
	char *		record;
	char *		pC;
	int			len1;
	int 		len2;
	int 		len3;
	int			ii;
	BOOL		ret;
	
	/* Construct the primary data entry. */
	len1 = strlen(pTitle);
	len2 = strlen(pSrc);
	len3 = strlen(pPath);
	
	// 3 extra NULL holder + 1 record flag + 
	/// 3 delimiter + 2 reserved for safe.
	ii = ( (len1 + len2 + len3)/2 ) + 9; 	

	record = (char *)calloc(ii, sizeof(char));
	if(NULL == record) SYS_die(UI_INSERTRECORD);
	
	pC = record;
	
	*pC++= 0x8000;		// Record flag.
	
	pC += GEN_strPack(pC, pTitle, len1);
	
	*pC++ = DB_FLDDLMT; 
	
	pC += GEN_strPack(pC, pSrc, len2);

	*pC++ = DB_FLDDLMT; 

	pC += GEN_strPack(pC, pPath, len3);
	
	*pC = DB_RECDLMT;
	
	
	/* Insert to unidentified HiSi DB. */
	ret = DB_insertRecord(DBnav.unidedhisi, (DB_DATA *)&record);	

	free(record);	
	
	return ret;
}


#pragma CODE_SECTION(UI_insertAudioRecord, ".sram0_resident")
///
/// Function inserts an audio record from the root of audio DB.
/// Note that in case the audio DB is updated future, this funciton needs to be
/// rewritten.
/// NOTE: pTitle and pPath are mandatory and must NOT be null pointers.
///
/// @param pTitle 
///			Audio record time.
///	@param pPlaylist
///			Audio record playlist string.
/// @param pArtist
///			Audio record artist string.
/// @param pAlbum
///			Audio record album string.
/// @param pGenre
///			Audio record genre string.
/// @param pRecordings
///			Audio record recording source string.
/// @param timeLen
///			Audio record duration.
/// @param size
///			Audio file size in kilo-bytes.
/// @param pPath
///			Audio record full path.
/// @return
///			TRUE if successfully inserted, otherwise FALSE.
///
BOOL UI_insertAudioRecord( 	const char * pTitle,
							const char * pPlaylist,
							const char * pArtist,
							const char * pAlbum, 
							const char * pGenre,
							const char * pRecordings,
							ULONG 	 	 timeLen,		// Time length in seconds.
							ULONG		 size,			// Size in kilo bytes.
							const char * pPath){
	
	char *		title;
	char *  	playlist;
	char *		artist;
	char *		album;
	char *		genre;
	char *		recordings;
	char *		pC;
	char		emptyRecord[] = {0x8000, DB_RECDLMT};
	//char *	record[6] = { title, playlist, artist, album, genre, recordings };
	char *		record[6];
	
	int			ii;
	int			len1, len2;
	BOOL		ret;
	BOOL		bPlaylistAllocated = TRUE;
	BOOL		bArtistAllocated = TRUE;
	BOOL		bAlbumAllocated = TRUE;
	BOOL		bGenreAllocated = TRUE;
	BOOL		bRecordingsAllocated = TRUE;
	
	UI_assert (pTitle      != NULL		, UI_INSERTAUDIORECORD);
	UI_assert (pPath       != NULL		, UI_INSERTAUDIORECORD2);
	
	/* Construct the primary data entry. */
	len1 = strlen(pTitle);
	len2 = strlen(pPath);
	
	ii = ( (len1 + len2)/2 ) + 30; 	// 2 extra NULL holder + 15 child DB entry holder.
									// + 1 record flag + 4 timeLen + 4 size 
									// + 4 reserved for safe.
												
	title = (char *)calloc(ii, sizeof(char));
	if(NULL == title) SYS_die(UI_INSERTAUDIORECORD3);

	pC = title;
	*pC++= 0x8000;		// Record flag.
	
	pC += GEN_strPack(pC, pTitle, len1);
	*pC++ = DB_FLDDLMT; // end of title field.
	
	*pC++ = 0;
	*pC++ = 0;
	*pC++ = DB_FLDDLMT; // playlist entry holder.
	
	*pC++ = 0;
	*pC++ = 0;
	*pC++ = DB_FLDDLMT; // artist entry holder.

	*pC++ = 0;
	*pC++ = 0;
	*pC++ = DB_FLDDLMT; // album entry holder.

	*pC++ = 0;
	*pC++ = 0;
	*pC++ = DB_FLDDLMT; // genre entry holder.

	*pC++ = 0;
	*pC++ = 0;
	*pC++ = DB_FLDDLMT; // recordings entry holder.
	
	// Let's handle the special characters.
	pC += _processDBchar(timeLen, pC);
	pC += _processDBchar(size, pC);

	pC += GEN_strPack(pC, pPath, len2);
	
	*pC = DB_RECDLMT;
	
	// Contruct playlist record entry. 
	if( (playlist = _constructRecord(pPlaylist)) == NULL ) 
	{
		playlist = emptyRecord;
		bPlaylistAllocated = FALSE;
	}

	// Contruct playlist record entry.
	if( (artist = _constructRecord(pArtist)) == NULL ) {
		
		artist = emptyRecord;
		bArtistAllocated = FALSE;
	}
	
	// Contruct Album record entry. 
	if( (album = _constructRecord(pAlbum)) == NULL ) 
	{		
		album = emptyRecord;
		bAlbumAllocated = FALSE;
	}

	// Contruct Genre record entry.
	if( (genre = _constructRecord(pGenre)) == NULL ) 
	{		
		genre = emptyRecord;		
		bGenreAllocated = FALSE;
	}
	
	// Contruct recordings record entry. 
	if( (recordings = _constructRecord(pRecordings)) == NULL ) 
	{		
		recordings = emptyRecord;		
		bRecordingsAllocated = FALSE;
	}
	
	// Initialize record.
	record[0] = title;
	record[1] = playlist;
	record[2] = artist;
	record[3] = album;
	record[4] = genre;
	record[5] = recordings;

	// Insert to audio DB.
	ret = DB_insertRecord(DBnav.audio, (DB_DATA *)record);	
	
	free(title);
	if(bPlaylistAllocated == TRUE) free(playlist);
	if(bArtistAllocated == TRUE) free(artist);
	if(bAlbumAllocated == TRUE) free(album);
	if(bGenreAllocated == TRUE) free(genre);
	if(bRecordingsAllocated == TRUE) free(recordings);
	
	UI_audioPresetUpdate(1);
	
	return ret;
}


#pragma CODE_SECTION(_constructRecord, ".sram0_resident")
// Funciton contructs simple DB record that has one field only. 
char * _constructRecord(const char * str)
{
	char * 	pC1, * pC2;
	int 	ii, len;
	
	if( str )
	{
		len = strlen(str);
		ii = ( len / 2 ) + 5; 	// 1 extra NULL holder + 1 record flag
								// + 1 end record mark + 2 reserved for safe.

		pC1 = 
		pC2 = (char *) calloc(ii, sizeof(char));
		if(NULL == pC1) SYS_die(UI_INSERTRECORD_CONSTRUCTRECORD);
		
		*pC2++ = 0x8000;
		pC2 += GEN_strPack(pC2, str, len);
		*pC2 = DB_RECDLMT;
		return pC1;
	}
	else return NULL;
}

#pragma CODE_SECTION(_processDBchar, ".sram0_resident")
// Process DB reserved characters.
static unsigned short _processDBchar( unsigned long val, char * pC)
{
   int ii;
   int len = 0;
   
   ii = (char)((ULONG)val >> 16);
   
   if( (ii == '#') ||
       (ii == '%') ||
       (ii == '$') ||
       (ii == '/') )
   {
       *pC++ = '/';
       *pC++ = ii; 
       len++;  
   }
   else *pC++ = ii;
   
   ii = (char)((ULONG)val & 0x0FFFFL);
   
   if( (ii == '#') ||
       (ii == '%') ||
       (ii == '$') ||
       (ii == '/') )
   {
       *pC++ = '/';
       *pC++ = ii; 
       len++;  
   }
   else *pC++ = ii;

   *pC = DB_FLDDLMT;
	
    return len + 3;
} 

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
