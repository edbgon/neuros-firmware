/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module interpretes various DB records.
///
/// <B>REVISION</B>
/// @li 11/11/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_main.h"
#include "../system/sys_clock.h"
#include "../menu/tmplt.h"
#include "../db/db.h"
#include "playQ.h"
#include "ui.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_interpretAudioRecord, ".sram3_resident")
///
/// Funciton interprets audio DB record and sets up player
/// display controls.
///
/// @param pInfo
///				Audio database info.
/// @param buf
///				DB record data buffer.
/// @param fname
///				File path name.
/// @param artist
///				Artist name.
/// @param title
///				Title name.
/// @param album
///				Album name
///	@param genre
///				Genre name
/// @param playlist
///				Playlist name.
/// @param recordings
///				Recordings category name.
/// @param pDuration
///				Duration in seconds of current audio record.				
/// @param pSize
///				Size in bytes of current audio track file.
/// @return
///			TRUE if successfully interpreted, otherwise FALSE.
///
/// NOTE:   1) DB field are currently all hard-coded.
///			2) NULL pointer is checked to support buffer allocation
///				one at a time.
///
BOOL UI_interpretAudioRecord ( st_DBINFO * pInfo,
								USHORT * 	buf, 
								char *		fname,
								char *		artist,
								char *		title,
								char *		album,
								char *		genre,
								char *		playlist,
								char *		recordings,
								ULONG *		pDuration,
								ULONG *		pSize
								 )
{
	
	int	len;
	
	// Fetch title.
	if(title)
	{
		if(0 == DB_getField((DB_DATA *)buf, 0, (DB_DATA*)title, pInfo))
		{
			*title = 0;
		}
	}
	
	// Fetch playlist.
	if(playlist)
	{
		if(0 == DB_getField((DB_DATA *)buf, 1, (DB_DATA*)playlist, pInfo))
		{
			*playlist = 0;
		}
	}
	
	// Fetch artist.
	if(artist)
	{
		if(0 == DB_getField((DB_DATA *)buf, 2, (DB_DATA*)artist, pInfo))
		{
			//*artist = 0;
			GEN_readXstr((ULONG)text_unknownArtist, (USHORT*)artist, 16);
		}
	}
		
	// Fetch album.
	if(album)
	{
		if(0 == DB_getField((DB_DATA *)buf, 3, (DB_DATA*)album, pInfo))
		{
			*album = 0;
		}
	}
	
	// Fetch genre.
	if(genre)
	{
		if(0 == DB_getField((DB_DATA *)buf, 4, (DB_DATA*)genre, pInfo))
		{
			*genre = 0;
		}
	}
	
	// Fetch recording category.
	if(recordings)
	{
		if(0 == DB_getField((DB_DATA *)buf, 5, (DB_DATA*)recordings, pInfo))
		{
			*recordings = 0;
		}
	}

	// Extract time length.
	if(pDuration)
	{
		DB_getField((DB_DATA *)buf, 6, (DB_DATA *)pDuration, pInfo);
	}
	
	// Extract size.
	if(pSize)
	{
		DB_getField((DB_DATA *)buf, 7, (DB_DATA *)pSize, pInfo);
	}
	
	// Extract path info.
	if(fname)
	{
		len = DB_getField((DB_DATA *)buf, AUDIO_PATH_DBFLDIDX, (DB_DATA *)fname, pInfo);
		GEN_strUnpack((UINT16*)fname, len);
	}
	
	return TRUE;
}

#pragma CODE_SECTION(UI_interpretIdentifiedHisiRecord, ".sram3_resident")
///
/// Funciton interprets identified HiSi record and sets up player
/// display controls.
///
/// @param pInfo
///				Identified HiSi database info.
/// @param buf
///				DB record data buffer.
/// @param fname
///				File path name.
/// @param artist
///				Artist name.
/// @param title
///				Title name.
/// @param album
///				Album name
///	@param genre
///				Genre name
/// @param playlist
///				Playlist name.
/// @param recordings
///				Recordings category name.
/// @param pDuration
///				Duration in seconds of current audio record.				
/// @param pSize
///				Size in bytes of current audio track file.
/// @return
///			TRUE if successfully interpreted, otherwise FALSE.
///
/// NOTE:   1) DB field are currently all hard-coded.
///			2) NULL pointer is checked to support buffer allocation
///				one at a time.
///
BOOL UI_interpretIdentifiedHisiRecord ( st_DBINFO * pInfo,
										USHORT * 	buf, 
										char *		fname,
										char *		artist,
										char *		title,
										char *		album,
										char *		genre,
										char *		playlist,
										char *		recordings,
										ULONG *		pDuration,
										ULONG *		pSize )
{
	
	int				len;

	// Fetch title.  0, points to clip name, 5, identified track name.
	if(title)
	{
		if(0 == DB_getField((DB_DATA *)buf, 5, (DB_DATA*)title, pInfo))
		{
			*title = 0;
		}
	}
	
	// Fetch artist.
	if(artist)
	{
		if(0 == DB_getField((DB_DATA *)buf, 2, (DB_DATA*)artist, pInfo))
		{
			//*artist = 0;
			GEN_readXstr((ULONG)text_unknownArtist, (USHORT*)artist, 16);
		}
	}
	
	// Fetch album.
	if(album)
	{
		if(0 == DB_getField((DB_DATA *)buf, 3, (DB_DATA*)album, pInfo))
		{
			*album = 0;
		}
	}

	// Fetch playlist.
	if(playlist) *playlist = 0;
	// Fetch genre.
	if(genre)	*genre = 0;
	// Fetch recording category.
	if(recordings) *recordings = 0;
	
	// Extract time length.
	if(pDuration)
	{
		DB_getField((DB_DATA *)buf, 6, (DB_DATA *)pDuration, pInfo);
	}
	
	// Extract size.
	if(pSize)
	{
		DB_getField((DB_DATA *)buf, 7, (DB_DATA *)pSize, pInfo);
	}
	
	// Extract path info.
	if(fname)
	{
		len = DB_getField((DB_DATA *)buf, AUDIO_PATH_DBFLDIDX, (DB_DATA *)fname, pInfo);
		GEN_strUnpack((UINT16*)fname, len);
	}
	
	return TRUE;
}

#pragma CODE_SECTION(UI_interpretUnidentifiedHisiRecord, ".sram3_resident")
///
/// Funciton interprets unidentified HiSi record and sets up player
/// display controls.
///
/// @param pInfo
///				Unidentified HiSi database info.
/// @param buf
///				DB record data buffer.
/// @param fname
///				File path name.
/// @param artist
///				Artist name.
/// @param title
///				Title name.
/// @param album
///				Album name
///	@param genre
///				Genre name
/// @param playlist
///				Playlist name.
/// @param recordings
///				Recordings category name.
/// @param pDuration
///				Duration in seconds of current audio record.				
/// @param pSize
///				Size in bytes of current audio track file.
/// @return
///			TRUE if successfully interpreted, otherwise FALSE.
///
/// NOTE:   1) DB field are currently all hard-coded.
///			2) NULL pointer is checked to support buffer allocation
///				one at a time.
///
BOOL UI_interpretUnidentifiedHisiRecord ( st_DBINFO * pInfo,
										USHORT * 	buf, 
										char *		fname,
										char *		artist,
										char *		title,
										char *		album,
										char *		genre,
										char *		playlist,
										char *		recordings,
										ULONG *		pDuration,
										ULONG *		pSize )
{
	
	int				len;

	// Fetch title.
	if(title)
	{
		if(0 == DB_getField((DB_DATA *)buf, 0, (DB_DATA*)title, pInfo))
		{
			*title = 0;
		}
	}
	
	// Fetch artist.
	//if(artist)	*artist = 0;
	if(artist)	GEN_readXstr((ULONG)text_toBeIdedArtist, (USHORT*)artist, 16);
	// Fetch album.
	if(album)	*album = 0;
	// Fetch playlist.
	if(playlist) *playlist = 0;
	// Fetch genre.
	if(genre)	*genre = 0;
	// Fetch recording category.
	if(recordings) *recordings = 0;
	
	// Extract time length.
	if(pDuration)
	{
		DB_getField((DB_DATA *)buf, 6, (DB_DATA *)pDuration, pInfo);
	}
	
	// Extract size.
	if(pSize)
	{
		DB_getField((DB_DATA *)buf, 7, (DB_DATA *)pSize, pInfo);
	}
	
	// Extract path info.
	if(fname)
	{
		len = DB_getField((DB_DATA *)buf, HISI_PATH_DBFLDIDX, (DB_DATA *)fname, pInfo);
		GEN_strUnpack((UINT16*)fname, len);
	}
	
	return TRUE;
}

#pragma CODE_SECTION(UI_interpretFailedHisiRecord, ".sram3_resident")
///
/// Funciton interprets failed HiSi record and sets up player
/// display controls.
///
/// @param pInfo
///				Failed HiSi database info.
/// @param buf
///				DB record data buffer.
/// @param fname
///				File path name.
/// @param artist
///				Artist name.
/// @param title
///				Title name.
/// @param album
///				Album name
///	@param genre
///				Genre name
/// @param playlist
///				Playlist name.
/// @param recordings
///				Recordings category name.
/// @param pDuration
///				Duration in seconds of current audio record.				
/// @param pSize
///				Size in bytes of current audio track file.
/// @return
///			TRUE if successfully interpreted, otherwise FALSE.
///
/// NOTE:   1) DB field are currently all hard-coded.
///			2) NULL pointer is checked to support buffer allocation
///				one at a time.
///
BOOL UI_interpretFailedHisiRecord ( st_DBINFO * pInfo,
										USHORT * 	buf, 
										char *		fname,
										char *		artist,
										char *		title,
										char *		album,
										char *		genre,
										char *		playlist,
										char *		recordings,
										ULONG *		pDuration,
										ULONG *		pSize )
{
	
	int				len;

	// Fetch title.
	if(title)
	{
		if(0 == DB_getField((DB_DATA *)buf, 0, (DB_DATA*)title, pInfo))
		{
			*title = 0;
		}
	}
	
	// Fetch artist.
	//if(artist)	*artist = 0;
	if(artist)	GEN_readXstr((ULONG)text_unIdedArtist, (USHORT*)artist, 16);
	// Fetch album.
	if(album)	*album = 0;
	// Fetch playlist.
	if(playlist) *playlist = 0;
	// Fetch genre.
	if(genre)	*genre = 0;
	// Fetch recording category.
	if(recordings) *recordings = 0;
	
	// Extract time length.
	if(pDuration)
	{
		DB_getField((DB_DATA *)buf, 6, (DB_DATA *)pDuration, pInfo);
	}
	
	// Extract size.
	if(pSize)
	{
		DB_getField((DB_DATA *)buf, 7, (DB_DATA *)pSize, pInfo);
	}
	
	// Extract path info.
	if(fname)
	{
		len = DB_getField((DB_DATA *)buf, HISI_PATH_DBFLDIDX, (DB_DATA *)fname, pInfo);
		GEN_strUnpack((UINT16*)fname, len);
	}
	
	return TRUE;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
