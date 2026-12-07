/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module defines all DB globals.
///
/// <B>REVISION</B>
/// @li 10/22/2003 M.GAO	<br>
///     Initial creation.
/// @li 06/08/2004 M.GAO	<br>
///		Added backup DB directory string definition.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "db.h"
#include "db_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
const char    strDBBUPDIR[]   = "BAK_DB";
const char    strDBDIR[]      = "WOID_DB";
const char    strAUDIODIR[]	  = "audio";
const char    strAUDIO[]      = "audio.mdb";
const char    strPCAUDIO[]    = "pcaudio.mdb";
const char    strFAILEDHISI[] = "failedhisi.mdb";
const char    strIDEDHISI[]   = "idedhisi.mdb";
const char    strUNIDEDHISI[] = "unidedhisi.mdb";
st_DBREGIST	  DB_registration[DB_MAX_ID];	/* DB ID registration record. */
st_DBIDTREE	  DB_idtree;					/* DB ID registration tree. */
st_DBQUERYCTL DB_qctl[DB_OPENMAX];
st_DBINFO	  DB_qinfo[DB_OPENMAX];

st_DBNAV	  DBnav;

//DB_CTL		DB_ctl;
/*-- FUNCTIONS --------------------------------------------------------------*/

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
