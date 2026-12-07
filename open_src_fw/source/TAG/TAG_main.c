/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2004 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides tag support for MP3, WMA, OGG and WAV files.
///
/// <B>REVISION</B>
/// @li 05/25/2004 M.GAO	<br>
///     Initial creation.
///
/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "tag.h"
#include "../coder/coder.h"
#ifdef SP_SUPPORT

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
#define _MP3 1
#define _WMA 2
#define _OGG 3
#define _WAV 4

BOOL TAG__getMp3(File *, st_FATFILEINFO *, st_NDBENTRY *);
BOOL TAG__getWma(File *, st_FATFILEINFO *, st_NDBENTRY *);
BOOL TAG__getOgg(File *, st_FATFILEINFO *, st_NDBENTRY *);
BOOL TAG__getWav(File *, st_FATFILEINFO *, st_NDBENTRY *);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(TAG_get, ".tag_code")
///
/// Function fetches tag information from given media file.
///
/// @param file
///			Media file pointer.
/// @param info
///			Media file info data pointer.
/// @param entry
///			Media tag info data pointer.
/// @param mediaType
///			Media type ID. 
///
///	@return
///			TRUE if valid media tag info found, otherwise FALSE.
///
BOOL TAG_get(File * file, st_FATFILEINFO * info, st_NDBENTRY * entry, int mediaType )
{
	BOOL ret = FALSE;
	
	// Ignore tiny files.
	if(file->size > 1024)
	{
		st_NDBENTRYHEADER * h;
		h = &entry->header;
		
		// Initialize header.
		h->reserved1   =
		h->reserved2   = 0;
		h->size        = file->size;
				
		switch(mediaType)
		{
			case _MP3: ret = TAG__getMp3(file, info, entry); break;
			case _WMA: ret = TAG__getWma(file, info, entry); break;
			case _OGG: ret = TAG__getOgg(file, info, entry); break;
			case _WAV: ret = TAG__getWav(file, info, entry); break;
		}
	}
	return ret;
}


#pragma CODE_SECTION(TAG__getWav, ".tag_code")
///
/// Function fetches tag information from WAV media file.
///
/// @param file
///			Media file pointer.
/// @param info
///			Media file info data pointer.
/// @param entry
///			Media tag info data pointer.
///
///	@return
///			TRUE if valid media tag info found, otherwise FALSE.
///
BOOL TAG__getWav(File * file, st_FATFILEINFO * info, st_NDBENTRY * entry)
{
	st_NDBENTRYHEADER * h;
	st_WAVHEADER        wvHeader;
	unsigned short      buf[32];
				
	h = &entry->header;
				
	FAT_fread(file, buf, 32);
				
	// Parse WAV header.
	wvHeader.chID[0] = buf[0] >> 8;
	wvHeader.chID[1] = buf[0] & 0x0FF;
	wvHeader.chID[2] = buf[1] >> 8;
	wvHeader.chID[3] = buf[1] & 0x0FF;
	
	wvHeader.ckSize = (buf[3] << 8) | ((buf[3] >> 8) & 0x0FF);	
	wvHeader.ckSize = (wvHeader.ckSize<<16) | (buf[2] << 8) | ((buf[2] >> 8) & 0x0FF);
				
	wvHeader.wave_ckID[0] = buf[4] >> 8;
	wvHeader.wave_ckID[1] = buf[4] & 0x0FF;
	wvHeader.wave_ckID[2] = buf[5] >> 8;
	wvHeader.wave_ckID[3] = buf[5] & 0x0FF;
				
	wvHeader.fmt_ckID[0] = buf[6] >> 8;
	wvHeader.fmt_ckID[1] = buf[6] & 0x0FF;
	wvHeader.fmt_ckID[2] = buf[7] >> 8;
	wvHeader.fmt_ckID[3] = buf[7] & 0x0FF;
				
	wvHeader.fmt_ckSize = (buf[9] << 8) | ((buf[9] >> 8) & 0x0FF);
	wvHeader.fmt_ckSize = (wvHeader.fmt_ckSize<<16) | (buf[8] << 8) | ((buf[8] >> 8) & 0x0FF);
				
	wvHeader.formatTag = (buf[10] << 8) | ((buf[10] >> 8) & 0x0FF);
				
	wvHeader.nChannels = (buf[11] << 8) | ((buf[11] >> 8) & 0x0FF);
	wvHeader.nSamplesPerSec = (buf[13] << 8) | ((buf[13] >> 8) & 0x0FF);
	wvHeader.nSamplesPerSec = (wvHeader.nSamplesPerSec<<16) | (buf[12] << 8) | ((buf[12] >> 8) & 0x0FF);
					
	wvHeader.nAvgBytesPerSec = (buf[15] << 8) | ((buf[15] >> 8) & 0x0FF);	
	wvHeader.nAvgBytesPerSec = (wvHeader.nAvgBytesPerSec<<16) | (buf[14] << 8) | ((buf[14] >> 8) & 0x0FF);
				
	wvHeader.nBlockAlign = (buf[16] << 8) | ((buf[16] >> 8) & 0x0FF);	
	wvHeader.nBitsPerSample = (buf[17] << 8) | ((buf[17] >> 8) & 0x0FF);
				
	/* Check if is a right wav file */
	if( (strncmp(wvHeader.chID,"RIFF",4) != 0)||
	   	(strncmp(wvHeader.wave_ckID,"WAVE",4) != 0)||
	   	(strncmp(wvHeader.fmt_ckID,"fmt ",4) != 0)||
	   	(wvHeader.formatTag != 1))
	{	//return wrong_format;
		return FALSE;
	}
	else
	{
		char 			info[4];
			
	    /* Skip rest of fmt header */
		FAT_fseek(file, sizeof(st_WAVHEADER)-6 + ((wvHeader.fmt_ckSize-16)/2), SEEK_HEAD);
		
		/* There may be additional subchunks in Wave. */
		while (1)
	    {
   			FAT_fread(file, buf, 2);

			info[0] = buf[0] >> 8;
			info[1] = buf[0] & 0x0FF;
			info[2] = buf[1] >> 8;
			info[3] = buf[1] & 0x0FF;
						
			if (strncmp(info,"data",4) == 0)
			{
				break;
			}
			else if (strncmp(info,"fact",4) == 0)
			{	
				unsigned long tempSize;
						
				/* Some other type of chunk -- skip it */
				FAT_fread(file, buf, 2);

				tempSize = (buf[1] << 8) | ((buf[1] >> 8) & 0x0FF);
				tempSize = (tempSize<<16) | (buf[0] << 8) | ((buf[0] >> 8) & 0x0FF);
											
				FAT_fseek(file, (tempSize/2), SEEK_MID); /* skip rest of header */
			}
			else
			{
				return FALSE;
			}
	    }
	}
	
	h->duration = (file->size-file->ptr)*2/wvHeader.nAvgBytesPerSec;
	
	{
		unsigned short ii;
		char           path[FAT_MAXLFN];
		
		// Put title, cut off file extention.
		ii = GEN_strPack( 	(char *)entry->title, 
							(const char *)info->lname, 
							strlen((const char *)info->lname)-4);
		h->lengOfEntry = sizeof(st_NDBENTRYHEADER) + ii;
		
		h->albumOffset =
		h->artistOffset=
		h->genreOffset =
		h->pathOffset = ii;
		
		// Put path.
		strcpy(path, FAT__getCurWorkDir()->path);
		strcat(path, (const char *)info->lname);
		h->lengOfEntry += GEN_strPack( 	(char *)entry->path,
										(const char *)path,
										strlen(path));
		// Create header checksum.
		h->checksum = NDB__checksum(h);
	}
		
	return TRUE;
}


#pragma CODE_SECTION(TAG__getMp3, ".tag_code")
///
/// Function fetches tag information from MP3 media file.
///
/// @param file
///			Media file pointer.
/// @param info
///			Media file info data pointer.
/// @param entry
///			Media tag info data pointer.
///
///	@return
///			TRUE if valid media tag info found, otherwise FALSE.
///
BOOL TAG__getMp3(File * file, st_FATFILEINFO * info, st_NDBENTRY * entry)
{
	st_NDBENTRYHEADER * h;
				
	h = &entry->header;
	
	{
		unsigned short ii;
		char           path[FAT_MAXLFN];
		
		// Put title, cut off file extention.
		ii = GEN_strPack( 	(char *)entry->title, 
							(const char *)info->lname, 
							strlen((const char *)info->lname)-4);
		h->lengOfEntry = sizeof(st_NDBENTRYHEADER) + ii;

		h->artistOffset= ii;
		memcpy(entry->artist, entry->title, 5);
		entry->artist[5] = 0;
		h->lengOfEntry += 6;
		
		h->albumOffset = ii+6;
		memcpy(entry->album, entry->title, 7);
		entry->album[7] = 0;
		h->lengOfEntry += 8;
		
		h->genreOffset = ii + 14;
		memcpy(entry->genre, entry->title, 3);
		entry->genre[3] = 0;
		h->lengOfEntry += 4;
		
		
		//h->pathOffset = ii;
		h->pathOffset = ii + 18;
		
		// Put path.
		strcpy(path, FAT__getCurWorkDir()->path);
		strcat(path, (const char *)info->lname);
		h->lengOfEntry += GEN_strPack( 	(char *)entry->path,
										(const char *)path,
										strlen(path));
		// Create header checksum.
		h->checksum = NDB__checksum(h);
	}
	
	return TRUE;
}

#pragma CODE_SECTION(TAG__getWma, ".tag_code")
///
/// Function fetches tag information from WMA media file.
///
/// @param file
///			Media file pointer.
/// @param info
///			Media file info data pointer.
/// @param entry
///			Media tag info data pointer.
///
///	@return
///			TRUE if valid media tag info found, otherwise FALSE.
///
BOOL TAG__getWma(File * file, st_FATFILEINFO * info, st_NDBENTRY * entry)
{
	st_NDBENTRYHEADER * h;
				
	h = &entry->header;
	
	{
		unsigned short ii;
		char           path[FAT_MAXLFN];
		
		// Put title, cut off file extention.
		ii = GEN_strPack( 	(char *)entry->title, 
							(const char *)info->lname, 
							strlen((const char *)info->lname)-4);
		h->lengOfEntry = sizeof(st_NDBENTRYHEADER) + ii;
		
		h->albumOffset =
		h->artistOffset=
		h->genreOffset =
		h->pathOffset = ii;
		
		// Put path.
		strcpy(path, FAT__getCurWorkDir()->path);
		strcat(path, (const char *)info->lname);
		h->lengOfEntry += GEN_strPack( 	(char *)entry->path,
										(const char *)path,
										strlen(path));
		// Create header checksum.
		h->checksum = NDB__checksum(h);
	}
	
	return TRUE;
}

#pragma CODE_SECTION(TAG__getOgg, ".tag_code")
///
/// Function fetches tag information from OGG media file.
///
/// @param file
///			Media file pointer.
/// @param info
///			Media file info data pointer.
/// @param entry
///			Media tag info data pointer.
///
///	@return
///			TRUE if valid media tag info found, otherwise FALSE.
///
BOOL TAG__getOgg(File * file, st_FATFILEINFO * info, st_NDBENTRY * entry)
{
	st_NDBENTRYHEADER * h;
				
	h = &entry->header;
	
	{
		unsigned short ii;
		char           path[FAT_MAXLFN];
		
		// Put title, cut off file extention.
		ii = GEN_strPack( 	(char *)entry->title, 
							(const char *)info->lname, 
							strlen((const char *)info->lname)-4);
		h->lengOfEntry = sizeof(st_NDBENTRYHEADER) + ii;
		
		h->albumOffset =
		h->artistOffset=
		h->genreOffset =
		h->pathOffset = ii;
		
		// Put path.
		strcpy(path, FAT__getCurWorkDir()->path);
		strcat(path, (const char *)info->lname);
		h->lengOfEntry += GEN_strPack( 	(char *)entry->path,
										(const char *)path,
										strlen(path));
		// Create header checksum.
		h->checksum = NDB__checksum(h);
	}
	
	return TRUE;
}

#endif
/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
