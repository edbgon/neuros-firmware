/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides coder media task handle.
///
/// <B>REVISION</B>
/// @li 11/05/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "coder.h"


/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(CODER_media, ".coder_code")
///
/// Function serves as the encoder/decoder media data task handle. 
///
void CODER_media(void)
{
	if(Coder.mediaInit) Coder.mediaInit();
	
	while(1)
	{
		SEM_pend(SEM_media, SYS_FOREVER);
		SEM_reset(SEM_media, 0);
		
		// Feed data to decoder or fetch data out of encoder.
		if(F_CODER_SETIDLE & Coder.flag)  SEM_post(SEM_mediaIdle);
		else if(Coder.media())
		{
			if(SEM_count(SEM_coder) == 0) SEM_post(SEM_coder);
		}
	}
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
