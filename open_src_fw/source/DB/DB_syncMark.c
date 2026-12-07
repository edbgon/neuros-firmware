/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages DB synchronization mark.
///
/// <B>REVISION</B>
/// @li 10/22/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "db.h"
#include "db_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/

#pragma CODE_SECTION (DB_setSyncMark, ".dbinit_code")
///
/// Function sets the DB sync mark. The mark is set by firmware and cleared
/// by NSM.
///
/// @param drive
///			Drive letter string.
///
void DB_setSyncMark( const char * drive )
{
	st_DBHEADER			header;
	File *				file;
	
	FAT_cd(drive);	
	if( TRUE == FAT_cd(strDBDIR) )
	{
		if( TRUE == FAT_cd(strAUDIODIR) )
		{
			if(file = FAT_fopen(strAUDIO, r_b))
			{
				FAT_fseek(file, 0, SEEK_HEAD);
				if( FAT_fread(file, (unsigned short *)&header, sizeof(st_DBHEADER)) 
					== sizeof(st_DBHEADER) ) 
				{
					header.status |= 0x0002;	
				}
				FAT_fseek(file, 0, SEEK_HEAD);
				FAT_fwrite(file, (unsigned short *)&header, sizeof(st_DBHEADER)); 
				FAT_fclose(file);
			}
		}
	}
}

#pragma CODE_SECTION (DB_checkSyncMark, ".dbinit_code")
///
/// Function checks the DB sync mark. 
///
/// @param drive
///			Drive letter string.
/// @return
///			TRUE if sync mark is set.
///
BOOL DB_checkSyncMark( const char * drive )
{
	st_DBHEADER			header;
	BOOL				ret = TRUE;
	File *				file;
	
	FAT_cd(drive);
	if( TRUE == FAT_cd(strDBDIR) )
	{
		if( TRUE == FAT_cd(strAUDIODIR) )
		{
			if(file = FAT_fopen(strAUDIO, rb))
			{
				if( FAT_fread(file, (unsigned short *)&header, sizeof(st_DBHEADER)) 
					== sizeof(st_DBHEADER) ) 
				{
					if( !(header.status & 0x0002) ) ret = FALSE;
				}
				FAT_fclose(file);
			}
		}
	}
			
	return ret;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
