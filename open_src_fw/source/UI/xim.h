/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// XIM module C header file.
///
/// <B>REVISION</B>
/// @li 10/31/2003 M.GAO	<br>
///     Initial creation.
///

#ifndef XIM__H
#define XIM__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"

/*-- SHARED DEFINITIONS -----------------------------------------------------*/

/**
 * Prefixed device XIM ID mask.
 */
#define XIM_DEV_IDMASK	0x0000

/**
 * Prefixed interactive XIM ID mask.
 */
#define XIM_INT_IDMASK	0x4000

/**
 * Prefixed PC XIM ID mask.
 */
#define XIM_PC_IDMASK	0x8000


/*
** XIM action type definitions.
*/
typedef enum {

	XIM_ACT_DEV = 0,
	XIM_ACT_PC  = 1,
	XIM_ACT_INT = 2,
	
	XIM_ACT_invalid

} XIM_ACTTYPE;


/*
** XIM action ID type definitions
*/
typedef enum {

	XIM_DEV_POWEROFF 	= XIM_DEV_IDMASK | 0, 		/* Power down device */
	XIM_DEV_REBOOT		= XIM_DEV_IDMASK | 1,		/* Reboot unit. */
	XIM_DEV_FMOUT		= XIM_DEV_IDMASK | 2,		/* turn on/off FM out. */
	XIM_DEV_SHUFFLE		= XIM_DEV_IDMASK | 3, 		/* control player shuffle playmode. */
	XIM_DEV_REPEAT		= XIM_DEV_IDMASK | 4,		/* control player repeat mode. */
	XIM_DEV_EQ			= XIM_DEV_IDMASK | 5,		/* EQ controls. */
	XIM_DEV_MYFIGAIN	= XIM_DEV_IDMASK | 6,		/* myfi gain controls. */
	XIM_DEV_PLAY		= XIM_DEV_IDMASK | 0x20,	/* play active file. */
	XIM_DEV_DELETE		= XIM_DEV_IDMASK | 0x21,	/* delete active file. */
	XIM_DEV_REMOVE		= XIM_DEV_IDMASK | 0x22,	/* remove active file. */
	XIM_DEV_ADD2QUEUE	= XIM_DEV_IDMASK | 0x23,	/* add active file to playlist. */
	XIM_DEV_OPEN		= XIM_DEV_IDMASK | 0x24,	/* open dedtailed info of active file. */
	XIM_DEV_DELETEHISICLIP = XIM_DEV_IDMASK | 0x25,	/* delete hisi clip file. */
	XIM_DEV_DELETEHISIINFO = XIM_DEV_IDMASK | 0x26,	/* delete hisi meta data. */
	XIM_DEV_STOP_PLAY	= XIM_DEV_IDMASK | 0x027,	/* stop current audio playback. */
	XIM_DEV_DJ			= XIM_DEV_IDMASK | 0x028,	/* bring up DJ control. */
	XIM_DEV_ADD2Q		= XIM_DEV_IDMASK | 0x029,	/* bring up add to queue control. */
	XIM_DEV_REMOVEALL	= XIM_DEV_IDMASK | 0x030,	/* remove all records. */
	XIM_DEV_DELETEALL	= XIM_DEV_IDMASK | 0x031,	/* delete all records. */
	XIM_DEV_MOVEUP		= XIM_DEV_IDMASK | 0x032,	/* move item up. */
	XIM_DEV_MOVEDOWN	= XIM_DEV_IDMASK | 0x033,	/* move item down. */
	XIM_DEV_BROWSEARTIST = XIM_DEV_IDMASK | 0x034,	/* bobris: tracks by this track's artist. */
	XIM_DEV_BROWSEALBUM	= XIM_DEV_IDMASK | 0x035,	/* bobris: tracks of this track's album. */
	XIM_DEV_SONGMAP		= XIM_DEV_IDMASK | 0x036,	/* bobris: Song Map of this track. */
	XIM_DEV_LYRICS		= XIM_DEV_IDMASK | 0x037,	/* bobris: Lyrics of this track. */
	XIM_DEV_COVER		= XIM_DEV_IDMASK | 0x038,	/* bobris: Album cover of this track. */
		
	XIM_DEV_EXIT		= XIM_DEV_IDMASK | 0x3FFF,	/* exit current XIM. */

	/**
	 * All interactive ID shall prefix a XIM_INT_IDMASK.
	 */
	XIM_INT_FGET		= XIM_INT_IDMASK | 0x00,
	XIM_INT_EMAIL2		= XIM_INT_IDMASK | 0x01,
	XIM_DELETE_ONSYNC   = XIM_INT_IDMASK | 0x02,
	
	/**
	 * All PC ID shall prefix a 0x8000.
	 */
	
	Invalid_XIM_actID
	
} XIM_ACTID;

/*-- GLOBAL DATA OBJECT REFERENCE -------------------------------------------*/

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* XIM__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

