/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides GUI browse support.
///
/// <B>REVISION</B>
/// @li 12/22/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "ui.h"
#include "ui_assert.h"
#include "../system/sys_main.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/


/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_menuBrowse, ".sram0_resident")
///
/// Function kicks off the generic menu browsing. Menu system maintains its
/// own history and returns the specified system message when browsing to where
/// it was started.
///
/// NOTE: 1) It is the caller's responsibility to make sure request is NOT 
///			cascaded, in other words, do not send another browse request
///			before current request reaches its root.
/// 	  2) This API can NOT be called from UI task, it can be called from
///			parent UI, child UI, system etc.
///
/// @param msgD1
///			Returning system message data1.
/// @param msgD2
///			Returning system message data2
/// @param menu
///			Browsing menu ID.
///
void UI_menuBrowse(MSG_DATA msgD1, MSG_DATA msgD2, MENU_STATE menu)
{	
	static UINT mbREQUEST[3];
	UINT *		pD = &mbREQUEST[0];
	*pD++ = (UINT)msgD2;
	*pD++ = (UINT)msgD1;
	*pD++ = (UINT)menu;
	mMSG_send(uiMsgQ, SYS_MSG_ID, SMENUBROWSE, (int)&mbREQUEST[0], SYS_FOREVER);
}

#pragma CODE_SECTION(UI_dbBrowse, ".sram0_resident")
///
/// Function kicks off the generic DB browsing. DB menu system maintains
/// its own history and returns the specified system message when
/// browsing back to what it was started.
/// 
/// NOTE: 1) It is the caller's responsibility to make sure request is NOT 
///			cascaded, in other words, do not send another browse request
///			before current request reaches its root.
/// 	  2) This API can NOT be called from UI task, it can be called from
///			parent UI, child UI, system etc.
///
/// @param msgD1
///			Returning system message data1.
/// @param msgD2
///			Returning system message data2
/// @param db
///			Browsing DB ID.
/// @param dbEntry
///			DB record entry.
///	@param fldEntry
///			DB field entry.
/// @param fldIdx
///			DB field index.
///
void UI_dbBrowse(	MSG_DATA msgD1, 
					MSG_DATA msgD2, 
					DB_ID db, 
					DB_ENTRY dbEntry, 
					DB_ENTRY fldEntry, 
					DB_FIELDIDX fldIdx)
{
	static UINT dbREQUEST[6];
	UINT *		pD = &dbREQUEST[0];
	*pD++ = (UINT)msgD2;
	*pD++ = (UINT)msgD1;
	*pD++ = (UINT)dbEntry;
	*pD++ = (UINT)fldEntry;
	*pD++ = (UINT)fldIdx;
	*pD++ = (UINT)db;
	mMSG_send(uiMsgQ, SYS_MSG_ID, SDBBROWSE, (int)&dbREQUEST[0], SYS_FOREVER);
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
