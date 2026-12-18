/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides idle state handle.
///
/// <B>REVISION</B>
/// @li 10/27/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/16/2004 M.GAO	<br>
///		Always refresh menu when DB is modified, add/delete/remove etc.
/// @li 01/20/2004 M.GAO	<br>
///		When PLAY is initiated and no specific track is selected, set start 
///		entry as DONTCARE, let the playQ routine determine what track to 
///		start from based on current shuffle mode.
/// @li 02/02/2004 M.GAO	<br>
///		When PLAY is not initiated from track list, reset controls to
///		access from root DB.
/// @li 02/09/2004 M.GAO	<br>
///		Preserve random pattern if playback history is available.
/// @li 02/18/2004 M.GAO	<br>
///		Fixed browse step change value overflow due to a shift bigger than 16.
///		Define FWD/RWD to search track indexed on leading character.
///		Disable keyboard when system is busy with DB interface.
/// @li 03/23/2004 M.GAO	<br>
///		Album under artist support.
/// @li 03/24/2004 M.GAO	<br>
///		Added audio preset integrity check after deletion and insertion.
/// @li 04/05/2004 M.GAO	<br>
///		If nothing is specifically picked, play all instead.
/// @li 04/28/2004 M.GAO	<br>
///		Add to Queue XIM support.
/// @li 05/14/2004 M.GAO	<br>
///		Added text scrolling support.
/// @li 06/29/2004 M.GAO	<br>
///		Remove "Add to My Mix" XIM when browsing Mymix.
/// @li 07/21/2004 M.GAO	<br>
///		Play all always when nothing is specifically picked.
///
/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_clock.h"
#include "../system/sys_main.h"
#include "../system/sys_hardware.h"
#include "ui.h"
#include "ui_assert.h"
#include "xim.h"
#include "../audio/audio.h"
#include "../ear/ear.h"
#include "playQ.h"
#include "m3u.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
static USHORT _validateDB(void);
static int	  _navDB(void);
static ULONG _getDBdspDptr(UINT, ULONG);
static ULONG _getDBentDptr(UINT, ULONG);
static ULONG _setupDBxim(DB_HDL);
static STATE _dbStateEnd(void);
static STATE _ximAction(UINT);
static void _deleteHisiClip(void);
#ifdef M3U_SUPPORT
static void _add2queue(void);
#endif
static void _add2mymix(void);
static BOOL _isMymix(void);
static void _deleteRecord(void);
static void _pcdeleteRecord(void);
static void _deleteOnsync(void);
static void _removeRecord(void);
static void _preserveDbSystem(void);
static void _restoreDbSystem(void);

/*-- STATIC DATA ------------------------------------------------------------*/
static HMENU 			menu = INVALID_MENU_HDL;

static DB_ID			DB_id;
static int				DB_selected;
static int 				DB_fldIdx;
static int 				DB_actvItem;
static int				DB_fldEntry;
static DB_HDL 			dbHdl = DB_INVALID_HDL;
static ITEMICONCTL 		icon; // This also determines if XIM is next state.

///
/// DB menu scratch buffer.
static USHORT dbBUF[DB_MAXRECLEN];
/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_SF_dbmenu, ".dbmenu_code")
///
/// Function serves as the DB menu state handle.
/// 
/// @param msgIN
///			Input message.
/// @return
///			Next state.
///
STATE UI_SF_dbmenu( st_MSG * msgIN )
{	
	MSG_ID      	id = msgIN->id;     
    MSG_DATA		d1 = msgIN->d1; 
    MSG_DATA		d2 = msgIN->d2;
	USHORT			ii;

	switch(id)
	{
	case SYS_MSG_ID:
		switch(d1)
		{
			case SSTATE_START:
	    	{
	    		// +-------------+
	    		// | dbID        |
	    		// +-------------+
	    		// | fldIdx      |
	    		// +-------------+
	    		// | fldEntry	 |
	    		// +-------------+
	    		// | actvItem    |
	    		// +-------------+
	    		// +-------------+
	    		// | Invalid dbID|
	    		// +-------------+
	    		// | Caller State|
	    		// +-------------+
				DB_id		= 	GEN_popStack();
				DB_fldIdx = 	GEN_popStack();
				DB_fldEntry = 	GEN_popStack();						
				DB_actvItem = 	GEN_popStack();
										
				if(_validateDB() == 0 )
				{
					UI_msgbxCreate(MSGBX_DBRECORDNA);
					return(_dbStateEnd());
					
				}
				else menu = mMENU_create((void*)&MENU_buf[0]);
	    		return S_DBMENU;
	    	}
	    	case SSTATE_END:
	    	{
	    		return(_dbStateEnd());
	    	}
	    	case SXIM_EXIT: 
	    	{
	    		return(_ximAction(d2));
	    	}
	    	case SMSGBOX_EXIT:
	    	{
	    		switch(MENU_curMsgbx())
	    		{
	    			case MSGBX_DELETEHISICLIP:
		    		{
		    			if(BTN_YES == d2)
		    			{
		    				mMENU_action(menu, MENU_CLOSE);
		    				_deleteHisiClip();
		    				if(_validateDB() == 0 )
							{
								return(_dbStateEnd());
							}
							menu = mMENU_create((void*)&MENU_buf[0]);
		    			}
		    			break;
		    		}
		    		case MSGBX_DELETERECORD:
		    		{
		    			if(BTN_NEUROS == d2)
		    			{
		    				mMENU_action(menu, MENU_CLOSE);
		    				_deleteRecord();
		    				if(_validateDB() == 0 )
							{
								return(_dbStateEnd());
							}
							menu = mMENU_create((void*)&MENU_buf[0]);
		    			}
		    			else if(BTN_PCDELETE == d2)
		    			{
		    				mMENU_action(menu, MENU_CLOSE);
		    				_pcdeleteRecord();
		    				if(_validateDB() == 0 )
							{
								return(_dbStateEnd());
							}
							menu = mMENU_create((void*)&MENU_buf[0]);
		    			}
		    			break;
		    		}
		    		case MSGBX_DELETEONSYNC:
		    		{
		    			if(BTN_YES == d2)
		    			{
		    				_deleteOnsync();
		    			}
		    			break;
		    		}
		    		case MSGBX_REMOVERECORD:
		    		{
		    			if(BTN_YES == d2)
		    			{	
		    				mMENU_action(menu, MENU_CLOSE);
		    				_removeRecord();
		    				if(_validateDB() == 0 )
							{
								return(_dbStateEnd());
							}
							menu = mMENU_create((void*)&MENU_buf[0]);
		    			}
		    			break;
		    		}		    		
	    		}
	    		return S_DBMENU;
	    	}
			case SSTART2PLAY:
	    	{
	    		mMENU_action(menu, MENU_SELECT);			
				mMENU_action(menu, MENU_CLOSE);

				GEN_pushStack(DB_actvItem); // actvItem
				GEN_pushStack(DB_fldEntry); // fldEntry
				GEN_pushStack(DB_fldIdx); // fldIdx
				GEN_pushStack(DB_id);	    		
	    		GEN_pushStack(S_DBMENU);
	    		
	    		SYS_notUseSavedRandomPattern();
	    		
	    		// Set up to play.
				if( (DB_rootID(DB_id) == DBnav.pcaudio) )
				{
					// Play all if no history available and queue is empty.   
		    		if( (FALSE == UI_isPresetValid(0))||(PRESET_RADIO == UI_presetType(0)) )
		    		{
		    			#ifdef M3U_SUPPORT
		    			if(UI_m3uEntryNum(0))
		    			{
		    				UI_presetAudio(0, 0x1234, UI_m3uActvItem(0), DONTCARE, DONTCARE, 0);
		    			}
		    			else
		    			#endif
		    			{
		    				UI_presetAudio(0, DBnav.audio, DONTCARE, 0, -1, 0);
		    			}
		    		}
		    		else
		    		{
		    			SYS_useSavedRandomPattern();
		    		}		    		
				}
				else
				{
					// If nothing is specifically selected here, play all instead.
					if(0 == DB_selected)
					{
	    				UI_presetAudio(0, DBnav.audio, DONTCARE, 0, -1, 0);
					}
				
					else
					{
						if(DB_id == DB_rootID(DB_id))
						{
							UI_presetAudio(0, DB_id, DB_actvItem, DB_fldEntry, DB_fldIdx, 0);
						}
						else
						{
							DB_ENTRY fldEntry;
							
							// Hard-coded to support artist under album, in which case always play
							// the first available album.
							if(6 == DB_id)
							{
								_navDB();
								{
									menu = mMENU_create((void*)&MENU_buf[0]);
									mMENU_action(menu, MENU_SELECT);
									mMENU_action(menu, MENU_CLOSE);
								}
							}
							
							fldEntry = DB_getSaiByMdb(((ULONG)dbBUF[0]<<16)|dbBUF[1], DB_id);
							
				
							//UI_presetAudio(0, DB_rootID(DB_id), DONTCARE, DB_actvItem, DB_fieldIndex(DB_id), 0);
							UI_presetAudio(0, DB_rootID(DB_id), DONTCARE, fldEntry, DB_fieldIndex(DB_id), 0);
						}
					}
				}

				GEN_pushStack(DONTCARE);
				mMSG_send(uiParentMsgQ, SYS_MSG_ID, SSTART2PLAY, 0, SYS_FOREVER);
				return S_NULL;
	    	}
	    	case SRESUMEPLAY:
	    	{
				mMENU_action(menu, MENU_SELECT);
				mMENU_action(menu, MENU_CLOSE);

				GEN_pushStack(DB_actvItem); // actvItem
				GEN_pushStack(DB_fldEntry); // fldEntry
				GEN_pushStack(DB_fldIdx); // fldIdx
				GEN_pushStack(DB_id);
				
				GEN_pushStack(S_DBMENU);
				
				GEN_pushStack(DONTCARE);				
				MSG_send(uiParentMsgQ, msgIN, SYS_FOREVER);
				return S_NULL;
	    	}
	    	case SMENUBROWSE:
	    	{
	    		UINT * pD = (UINT*)d2;
    			GEN_pushStack(S_NULL);
			    			
    			GEN_pushStack(*pD++);
    			if(*pD != DONTCARE)	GEN_pushStack(*pD);
    			pD++;
    			
    			GEN_pushStack(S_NULL);
    			GEN_pushStack(MENU_NULL);
    			GEN_pushStack(*pD);
    			return S_MENU;	    	
	    	}
		}    	    	 			
    	break;
    	
    case KBD_MSG_ID:
    	switch(d1)
    	{
    	case KEY_PLAY:
    		if(SYS_isAudioActive())
    		{
    			mMSG_send(uiParentMsgQ, SYS_MSG_ID, SSTATE_END, DONTCARE, SYS_FOREVER);	
    		}
			MSG_send(uiParentMsgQ, msgIN, SYS_FOREVER);
			return S_DBMENU;
					    		
    	case KEY_DOWN:
    	case KEY_HDOWN:
    		mMENU_action(menu, MENU_2NEXT);
    		return S_DBMENU;
		
    	case KEY_RDOWN:
    		ii = KSCROLL_STEP(d2);
    		ii = (ii > KSCROLL_MAXSTEP)? KSCROLL_MAXSTEP : ii;
    		mMENU_action(menu, MENU_JUMPDN|(2<<ii));
    		return S_DBMENU;
			
    	case KEY_UP:
    	case KEY_HUP:
    		mMENU_action(menu, MENU_2PREV);
    		return S_DBMENU;

    	case KEY_RUP:
    		ii = KSCROLL_STEP(d2);
    		ii = (ii > KSCROLL_MAXSTEP)? KSCROLL_MAXSTEP : ii;
    		mMENU_action(menu, MENU_JUMPUP|(2<<ii));
    		return S_DBMENU;

		case KEY_FORWARD:
		{
			unsigned char  curLeadCh = _char_sorting_table[dbBUF[3]>>8];
			unsigned short curItem;
			
			mMENU_action(menu, MENU_2NEXT);
			mMENU_action(menu, MENU_SELECT);
			curItem = DB_actvItem;
			while(1)
			{
				if(_char_sorting_table[dbBUF[3]>>8] != curLeadCh) break;
				mMENU_action(menu, MENU_TNEXT);
				mMENU_action(menu, MENU_TSELECT);
				if(DB_actvItem == curItem) break;
			}
			MENU_action(menu, MENU_JUMPDN);
			return S_DBMENU;
		}	

		case KEY_REWIND:
		{
			unsigned char  curLeadCh = _char_sorting_table[dbBUF[3]>>8];
			unsigned short curItem;
			
			mMENU_action(menu, MENU_2PREV);
			mMENU_action(menu, MENU_SELECT);
			curItem = DB_actvItem;
			while(1)
			{
				if(_char_sorting_table[dbBUF[3]>>8] != curLeadCh) break;
				mMENU_action(menu, MENU_TPREV);
				mMENU_action(menu, MENU_TSELECT);
				if(DB_actvItem == curItem) break;
			}
			MENU_action(menu, MENU_JUMPUP);
			return S_DBMENU;
		}	

		case KEY_SELECT:		
		{
			int 	navRet;
			DB_ID	_id;
			int 	_fldIdx;
			int 	_actvItem;
			int		_fldEntry;

			mMENU_action(menu, MENU_SELECT);			

   			// Save a copy of controls.
   			_actvItem = DB_actvItem;
   			_fldEntry = DB_fldEntry;
   			_fldIdx   = DB_fldIdx;
   			_id       = DB_id;
									
			navRet =_navDB();
			if( 0 == navRet )
			{
				// No record available, restore the original DB controls.
				DB_id       = _id;
				DB_fldIdx   = _fldIdx;
				DB_fldEntry = _fldEntry;
				DB_actvItem = _actvItem;
				_validateDB();
				
				UI_msgbxCreate(MSGBX_DBRECORDNA);
			}
			else if( -1 == navRet )
			{
				mMENU_action(menu, MENU_CLOSE);
				// Nav forward, save history on stack.
	   			GEN_pushStack(_actvItem); // actvItem
				GEN_pushStack(_fldEntry); // fldEntry
				GEN_pushStack(_fldIdx); // fldIdx
				GEN_pushStack(_id);
				menu = mMENU_create((void*)&MENU_buf[0]);
			}
			else
			{
				_setupDBxim(dbHdl);
				mMSG_send(uiChildMsgQ, SYS_MSG_ID, SXIM_CREATE, XIMWIN_DB|dbHdl, SYS_FOREVER);	
			} 
    		return S_DBMENU;
		}
		case KEY_BACK: return(_dbStateEnd());
			
    	}
    	break;
    	
    case TMR_MSG_ID:
    	switch(d1)
    	{
    		case TTXTSCROLL:
    			mMENU_action(menu, MENU_TXTSCROLL);
    			return S_DBMENU;
    	
    	}
    	break;
    }
    
   	MSG_send(uiParentMsgQ, msgIN, SYS_FOREVER);
	return S_DBMENU;
}

#pragma CODE_SECTION(_validateDB, ".dbmenu_code")
// Function checks to see if DB is displayable and sets up the menu buffer.
// Function uses the following globals and only possibly modify DB_avtvItem.
// DB_id;DB_fldIdx;DB_actvItem;DB_fldEntry
static USHORT _validateDB(void)
{
	UINT 		topItem;
	UINT		actvItem;
	UINT * 		pD = &MENU_buf[0];
	UINT		itemNum;
	PF_GETDPTR	fptr;
	st_DBINFO * pInfo;
	
	DB_selected = 0;
	
	DB_queryClose(dbHdl);
	dbHdl = DB_queryFirst(DB_id, DB_fldIdx, DB_fldEntry, 0, NULL);
	if(dbHdl == DB_INVALID_HDL) return 0;
	
	pInfo = DB_info(dbHdl);
	
	itemNum = pInfo->numOfKeys + 1;
	
	if(pInfo->bVirtual == TRUE)
	{
		itemNum = pInfo->numOfSAIent;
		if( 1 == itemNum ) return 0;
		else
		{ 
			if( DB_rootID(DB_id) == DB_parentID(DB_id) ) icon = ITEM_XIM_ICON;
			else							             icon = ITEM_DIR_ICON;
			
			fptr = _getDBentDptr;
			DB_selected = 1;
		}
	}
	else
	{
		if( (-1 == DB_fldIdx)&&(itemNum > 2) )
		{
			icon = ITEM_DIR_ICON;
			fptr = _getDBdspDptr;
			DB_selected = 0;
		}
		else 
		{
			if( (0 == DB_fldIdx)||((-1 == DB_fldIdx)&&(itemNum <= 2)) )itemNum = pInfo->numOfSAIent;
			else itemNum = pInfo->numOfPAIent;
		
			if( 1 == itemNum ) return 0;
			else
			{ 
				if( DB_rootID(DB_id) == DB_id )	icon = ITEM_XIM_ICON;
				else							icon = ITEM_DIR_ICON;
			
				fptr = _getDBentDptr;
				DB_selected = 1;
			}
		}
	}

	/* Check to maintain valid item controls. */
	while(DB_actvItem  >= itemNum ) DB_actvItem--;

	actvItem = DB_actvItem-1;
	topItem = 1;
	while(actvItem >= MENU_MAXITEMPERSCREEN)
	{
		actvItem--;
		topItem++;
	}


	*pD++ = DP_LISTMENU;
	*pD++ = itemNum;		// itemNum ( plus the title )
	*pD++ = actvItem;		// actvItem
	*pD++ = topItem;		// topItem
	*pD++ = icon; 			// itemicon.
					
	*pD++ = (ULONG)fptr>>16;
	*pD++ = (ULONG)fptr&0x0ffff;
	*pD++ = 0;				// getdptr controls
	*pD++ = (int)&MENU_buf[11];
	*pD++ = (UINT)&DB_actvItem;	// pValue
	*pD++ = (UINT)NULL;			// pActvItem
		
 	*pD++ = DB_id;			// actvDBid
	*pD++ = DB_fldIdx;		// fldIdx
	*pD++ = DB_fldEntry;	// fldEntry
	
	return itemNum;
}

#pragma CODE_SECTION(_navDB, ".dbmenu_code")
// Function checks to navigate forwad DB.
// Function uses the following globals and possibly modify them as needed.
// DB_id;DB_fldIdx;DB_actvItem;DB_topItem;DB_fldEntry
// return 	-1, forward successful
//			 0, no record available.
//			+1, XIM stage.
static int _navDB(void)
{
	st_DBINFO * 	pInfo;
	int 			navRet = 0;
	int             ret;
	
	if(icon == ITEM_XIM_ICON) return 1;
	
	pInfo = DB_info(dbHdl);
	if( -1 == (int)DB_fldIdx)
	{
		if(pInfo->numOfKeys > 1)
		{
			DB_id = DB_childID(DB_id, DB_actvItem-1);			
			DB_actvItem = 1;		
			if( _validateDB()) ret = -1;
			else ret = 0;
			
			if(TRUE == pInfo->bVirtual)
			{
				DB_id = DB_parentID(DB_id);
				DB_fldIdx = 0;
			}
			return ret;
		}
	}
	
	DB_fldIdx = DB_fieldIndex(DB_id);
	DB_fldEntry = DB_getSaiByMdb(((ULONG)dbBUF[0]<<16)|dbBUF[1], DB_id);
	DB_id = DB_parentID(DB_id);
	//DB_fldEntry = DB_actvItem;
	DB_actvItem = 1;
	if( _validateDB()) return -1;
	
	return navRet;
}


#pragma CODE_SECTION(_getDBdspDptr, ".dbmenu_code")
// Function returns display data pointer of given DB.
static ULONG _getDBdspDptr( UINT item, ULONG pCtl ) 
{
	//USHORT 	buf[DB_MAXNAMELEN];
	USHORT	len;
	
	/* Zero out first word for safe. */
	len = 0;	
	GEN_wrSRAM(DB_SRAM_BUF, &len, 1);
	
	len = DB_dspData((DB_ID)*((USHORT *)pCtl), (DB_DSPDATA)dbBUF+3, (DB_DSPDATAIDX)item );	
							
	GEN_wrSRAM(DB_SRAM_BUF, dbBUF+3, len );	
	return DB_SRAM_BUF;
}


#pragma CODE_SECTION(_getDBentDptr, ".dbmenu_code")
// Function returns entry data pointer of given DB.
static ULONG _getDBentDptr( UINT item, ULONG pCtl ) 
{
	USHORT				len;	
	//USHORT			buf[DB_MAXRECLEN];
	USHORT				fld[DB_MAXFIELDLEN<<1];
	USHORT *			p;

	p = (USHORT *)pCtl;
	
	/* Zero out first word for safe. */
	len = 0;	
	GEN_wrSRAM(DB_SRAM_BUF, &len, 1);
	
	/* Note that DB has a default emptry record. */
	if(0 == item)
	{			
		if(DB_qinfo[dbHdl].attribute & 0x04)
		{
			len = DB_dspData(*p, (DB_DSPDATA)fld, 0);
		}
		else
			len = DB_dspData(*p, (DB_DSPDATA)fld, 1);
	}
	else
	{
		UI_assert(dbHdl != DB_INVALID_HDL, UI_SF_DBMENU);
		if(TRUE == DB_queryNext(dbHdl, (DB_ENTRY)item, (DB_DATA*)dbBUF))
		{
			len = DB_getField((DB_DATA*)(dbBUF+2), 0, (DB_DATA*)fld, &DB_qinfo[dbHdl]);
		}
		else len = GEN_readXstr((ULONG)text_invalidDbRecord, fld, 16);
	}
	
	GEN_wrSRAM(DB_SRAM_BUF, fld, len );		
	return DB_SRAM_BUF;
}

//#pragma CODE_SECTION(_dbStateEnd, ".dbmenu_code")
#pragma CODE_SECTION(_dbStateEnd, ".sram0_resident")
// Function shuts down DB menu state.
static STATE _dbStateEnd(void)
{
	st_MSG msgOUT;
	
	mMENU_action(menu, MENU_BACK);
	mMENU_action(menu, MENU_CLOSE);			
	
	while(1)
	{
		DB_id = (DB_ID)GEN_popStack();
		if(DB_id == DB_INVALID_ID)	return((STATE)GEN_popStack());

		DB_fldIdx = 	GEN_popStack();
		DB_fldEntry = 	GEN_popStack();						
		DB_actvItem = 	GEN_popStack();
	
		if(_validateDB() == 0 )	continue;
		else 
		{	
			menu = mMENU_create((void*)&MENU_buf[0]);
			return S_DBMENU;
		}
	}
}

//#pragma CODE_SECTION(_ximAction, ".dbmenu_code")
#pragma CODE_SECTION(_ximAction, ".sram0_resident")
// Function handles various DB XIMs.
static STATE _ximAction(UINT ximID)
{
	XIM_ACTTYPE			actType;
	XIM_ACTID	 		actID;
	
	actType = (XIM_ACTTYPE)((ximID & 0xC000)>>14);			
	actID = (XIM_ACTID)(ximID & 0x3FFF);

	switch( actType ) 
	{
	case XIM_ACT_DEV:	/* Device completed actions. */
		actID = (XIM_ACTID)(actID | XIM_DEV_IDMASK);
		switch( actID ) 
		{
		case XIM_DEV_SHUFFLE:
		case XIM_DEV_REPEAT:
		case XIM_DEV_OPEN:		
			mMENU_action(menu, MENU_SELECT);
			mMENU_action(menu, MENU_CLOSE);

			GEN_pushStack(DB_actvItem); // actvItem
			GEN_pushStack(DB_fldEntry); // fldEntry
			GEN_pushStack(DB_fldIdx); // fldIdx
			GEN_pushStack(DB_id);
				
			GEN_pushStack(S_DBMENU);
			GEN_pushStack(MENU_NULL);
			if(XIM_DEV_SHUFFLE == actID) GEN_pushStack(MENU_SHUFFLE);
			else if(XIM_DEV_REPEAT == actID) GEN_pushStack(MENU_REPEAT);
			else 
			{
				// Kludgy!, push DB info and record buffer into stack, which 
				// will then be poped and checked by the menu code.
 				GEN_pushStack((UINT16)dbBUF+2);
				GEN_pushStack((UINT16)&DB_qinfo[dbHdl]);
				GEN_pushStack((UINT16)DB_id);
	
				GEN_pushStack(MENU_DBRECORDINFO);
			}
			return S_MENU;

		case XIM_DEV_DELETE:
			UI_msgbxCreate(MSGBX_DELETERECORD);
			break;
		case XIM_DEV_REMOVE:	
			// Remove records from default play queue.
			UI_msgbxCreate(MSGBX_REMOVERECORD);
			break;			
		case XIM_DEV_ADD2QUEUE:
			_add2mymix();
			break;
		case XIM_DEV_ADD2Q:
			#ifdef M3U_SUPPORT
			_add2queue();
			#endif
			break;
		case XIM_DEV_DELETEHISICLIP:
			UI_msgbxCreate(MSGBX_DELETEHISICLIP);
			break;
		case XIM_DEV_DELETEHISIINFO:
			break;
		case XIM_DEV_PLAY:
			if(SYS_isAudioActive())
    		{
    			mMSG_send(uiParentMsgQ, SYS_MSG_ID, SSTATE_END, DONTCARE, SYS_FOREVER);	
    		}
			mMSG_send(sysMsgQ, SYS_MSG_ID, SSTART2PLAY, DONTCARE, SYS_FOREVER);
			break;			
		}
		break;
		
	case XIM_ACT_PC:	/* PC completed actions. */
		actID = (XIM_ACTID)(actID | XIM_PC_IDMASK);

		// This action needs supporting data to proceed, we'll relay
		// XIM event to corresponding parent state who owns this XIM.

		break;
	
	case XIM_ACT_INT:	/* Interactive actions. */
		actID = (XIM_ACTID)(actID | XIM_INT_IDMASK);
		switch( actID ) 
		{		
		case XIM_INT_FGET:
		{	char 	fname[FAT_MAXLFN];
			USHORT 	len;
			long	size;
			
			len = DB_getField((DB_DATA *)(dbBUF+2), AUDIO_PATH_DBFLDIDX, 
										(DB_DATA *)fname, &DB_qinfo[dbHdl]);
			GEN_strUnpack((UINT16*)fname, len);
			
			// Hard-coded to get size field.
			DB_getField((DB_DATA *)(dbBUF+2), 
						AUDIO_SIZE_DBFLDIDX,(DB_DATA*)&size,&DB_qinfo[dbHdl]);
			if(TRUE == UI_earPut(SYS_isHDDpresent()?strDISKC:strDISKD,
					GET_AUDIO_FILE,(PEAR_DATA)fname,strlen(fname) + 1, -size))
			{
				UI_msgbxCreate(MSGBX_PCREQUESTSENT);
			}
			else
			{
				UI_msgbxCreate(MSGBX_DISKFULL);
			}
			break;
		}
		case XIM_DELETE_ONSYNC:
			UI_msgbxCreate(MSGBX_DELETEONSYNC);
			break;
		}			
		break;
	}
	
	// All defaults to simply close XIM and do nothing.
	return S_DBMENU;
}

//#pragma CODE_SECTION(_setupDBxim, ".dbmenu_code")
#pragma CODE_SECTION(_setupDBxim, ".sram0_resident")
// Function sets up DB XIM display.
static ULONG _setupDBxim(DB_HDL hdl)
{
	DB_ID		rootID;
	ULONG 		sramPtr = DB_SRAM_BUF;
	USHORT		len, tmp;
	st_DBINFO *	pInfo   = DB_info(hdl);
	File *		file;
	//USHORT *	pD;
	ULONG		dptr;
	int			ii, itemNum;
	int *		pD;
	int *		DBXIM_buf;
	
	rootID = DB_rootID(pInfo->id);
	
	/* Open MDB file. */
	DB__cdDBdir(DB__name(rootID, MDB));
	file = FAT_fopen(DB__name(rootID, MDB), rb);
	FAT_fseek(file, pInfo->ptrXIM, SEEK_HEAD);
	
	/* Read back XIM data len. */
	FAT_fread(file, &len, 1);
	UI_assert(len<512, UI_SF_DBMENU_ADDXIM);
	
	DBXIM_buf =
	pD        = (int *)nalloc(len+1+32); // Plus potential extra XIMs.
	
	UI_assert(DBXIM_buf != NULL, UI_SF_DBMENU_ADDXIM2);
	
	*pD++ = len;
	FAT_fread(file, (USHORT*)pD, len);
	FAT_fclose(file);

	// Check to add "REMOVE" XIM to manage the default queue. 
	if(TRUE == _isMymix())
	{
		UI_addXIM(DBXIM_buf, (long)XIM_DEF_devRemoveFromQueue,5 );
		// Remove "Add to My Mix" if browsing Mymix.
		UI_removeXIM(DBXIM_buf, 2);
	}
	
	#ifdef M3U_SUPPORT
	if(rootID == DBnav.audio)
	{
		UI_addXIM(DBXIM_buf, (long)XIM_DEF_devAdd2Queue, 2);
	}
	#endif
	
	/* Modify XIM data pointers. */
	/* Get itemNum. */
	//itemNum = DBXIM_buf[1] & 0x007F;
	itemNum = (*pD)&0x007F;	
	if(itemNum == 0) return 0L;
	
	/* Points to first XIM item data pointer. */
	pD = &DBXIM_buf[4];
	
	for(ii = 0; ii < itemNum; ii++)
	{
		dptr = ((unsigned long)(*pD)<<16)|(*(pD+1));
		
		/* If NULL, no data associated. */
		if(dptr)
		{		
			dptr += (long)DB_SRAM_BUF;
			*pD++ = dptr >> 16;		
			*pD++ = dptr & 0xFFFF;
		}
		else pD += 2;

		dptr = ((long)(*pD)<<16)|(*(pD+1));
		
		/* If NULL, no data associated. */
		if(dptr)
		{
			dptr += (long)DB_SRAM_BUF;
			
			*pD++ = dptr >> 16;		
			*pD++ = dptr & 0xFFFF;
		}
		else pD += 2;
	
		/* Points to next XIM item. */
		pD += 2;
	}
		
	GEN_writeXdata(DB_SRAM_BUF, (USHORT*)DBXIM_buf, len+1+32);
	nfree(DBXIM_buf);
	return DB_SRAM_BUF;
}

//#pragma CODE_SECTION(_deleteHisiClip, ".dbmenu_code")
#pragma CODE_SECTION(_deleteHisiClip, ".sram0_resident")
// Function deletes the hisi clip upon XIM request.
static void _deleteHisiClip(void)
{
	char 	fname[FAT_MAXLFN];
	USHORT 	len;
	
	_preserveDbSystem();
		
	if(DB_id == DBnav.idedhisi)
	{
		len = DB_getField((DB_DATA *)(dbBUF+2), AUDIO_PATH_DBFLDIDX, 
								(DB_DATA *)fname, &DB_qinfo[dbHdl]);
	}
	else 
	{
	    len = DB_getField((DB_DATA *)(dbBUF+2), HISI_PATH_DBFLDIDX, 
	    						(DB_DATA *)fname, &DB_qinfo[dbHdl]);
	}
	GEN_strUnpack((UINT16*)fname, len);
	FAT_delete(fname);
	DB_deleteRecordByMdb(DB_id, ((ULONG)dbBUF[0]<<16)|dbBUF[1]);
	
	UI_earPut(SYS_isHDDpresent()? strDISKC:strDISKD,
		 		HISI_DELETE_UNIDED_CLIP,(PEAR_DATA)fname, strlen(fname)+1, 0);
	
	if(SYS_isHDDpresent())
	{
		SYS_NAND_DBMOD_2HDD_PENDING();
	}
	else
	{
		SYS_NAND_CONTENTS_CHANGED();
	}
	
	_restoreDbSystem();
}


//#pragma CODE_SECTION(_add2mymix, ".dbmenu_code")
#pragma CODE_SECTION(_add2mymix, ".sram0_resident")

// Function adds track to mymix playlist.
static void _add2mymix(void)
{
	USHORT fname[FAT_MAXLFN];
	USHORT len;
		
	len = DB_getField((DB_DATA *)(dbBUF+2), AUDIO_PATH_DBFLDIDX, 
								(DB_DATA *)fname, &DB_qinfo[dbHdl]);
	GEN_strUnpack((UINT16*)fname, len);
		
	// Check to see if it was from PC audio DB.
	if(DB_rootID(DB_id)==DBnav.pcaudio)
	{
		long   disksp;
		
		DB_getField((DB_DATA *)(dbBUF+2), AUDIO_SIZE_DBFLDIDX, 
								(DB_DATA *)&disksp, &DB_qinfo[dbHdl]);

		if(TRUE == UI_earPut(SYS_isHDDpresent()? strDISKC:strDISKD,
		 		ADD_PC_AUDIO_2Q,(PEAR_DATA)fname, strlen((const char*)fname)+1, -disksp))
		{
			UI_msgbxCreate(MSGBX_PCREQUESTSENT);				  
		}
		else
		{
			UI_msgbxCreate(MSGBX_DISKFULL);
		}
		return;
	}
	else
	{		
		char mymix[8];
		BOOL isMymix;
		int  pri;

		DB_LOCK(SYS_FOREVER);
		pri = SYS_SETPRI(SYS_BGDPRI);
		SYS_kbdDisabled();
		SYS_setBusy();
	
		GEN_readXdata((ULONG)mymixRecord, (USHORT*)mymix, 8);
		isMymix = _isMymix();
		// Currently it is hard coded that playlist has to be second 
		// child of Audio DB. Ideally a string compare shall be done
		// to locate position of playlist key.
		if(FALSE == DB_add2child(((ULONG)dbBUF[0]<<16)|dbBUF[1], 
							DB_childID(DBnav.audio, 1), (DB_DATA *)mymix))
		{
			SYS_die(UI_SF_DBMENU_ADD2MYMIX);
		}
		
		if(FALSE == UI_earPut(SYS_isHDDpresent()? strDISKC:strDISKD,
		 		ADD_NEUROS_AUDIO_2Q,(PEAR_DATA)fname, strlen((const char*)fname)+1, 0))
		{
			UI_msgbxCreate(MSGBX_DISKFULL);
		}
		
	
		// If it was from playlist, also note that this "ADD" might create
		//  a "new" entry ( !Default queue) under playlist, We'll have to
		// modify DB_fldEntry to display the same contents as they were
		// before XIM was brought up. This also assume "!Default queue"
		// always gets inserted as the first field entry.			
		if( (DB_fldEntry == 1)&&(isMymix == FALSE)&&(DB_fldIdx == 1) )
		{
			DB_fldIdx++;
		}
		
		UI_audioPresetUpdate(1);
		
		DB_UNLOCK();
		SYS_clearBusy();
		SYS_SETPRI(pri);
		
		// If it was from Mymix, regenerate the menu.
		//if(TRUE == isMymix)
		{
			mMENU_action(menu, MENU_CLOSE);
			_validateDB();
		    menu = mMENU_create((void*)&MENU_buf[0]);
		}
		
		UI_msgbxCreate(MSGBX_ADD2MYMIXDONE);
	
		if( SYS_isPlayActive() )
		{
			mMSG_send(uiParentMsgQ, SYS_MSG_ID, SMYMIXCHANGED, 0, SYS_FOREVER);
		}
		
		if(SYS_isHDDpresent())
		{ 
			SYS_NAND_DBMOD_2HDD_PENDING();
		}
		else
		{
			SYS_NAND_CONTENTS_CHANGED();
		}
		SYS_kbdEnabled();
	}
}

//#pragma CODE_SECTION(_deleteRecord, ".dbmenu_code")
#pragma CODE_SECTION(_deleteRecord, ".sram0_resident")
// Function deletes selected record. 
// NOTE!!!  currently only works with root DB.
static void _deleteRecord(void)
{
	char 	fname[FAT_MAXLFN];
	USHORT 	len;
	
	_preserveDbSystem();
	
	len = DB_getField((DB_DATA *)(dbBUF+2), AUDIO_PATH_DBFLDIDX, 
								(DB_DATA *)fname, &DB_qinfo[dbHdl]);
	GEN_strUnpack((UINT16*)fname, len);
	FAT_delete(fname);
	DB_deleteRecordByMdb(DB_rootID(DB_id), ((ULONG)dbBUF[0]<<16)|dbBUF[1]);
	UI_audioPresetUpdate(-1);
		
	UI_earPut(SYS_isHDDpresent()? strDISKC:strDISKD,
		 		DELETE_NEUROS_AUDIO,(PEAR_DATA)fname, strlen(fname)+1, 0);

	if(SYS_isHDDpresent())
	{
		SYS_NAND_DBMOD_2HDD_PENDING();
	}
	else
	{
		SYS_NAND_CONTENTS_CHANGED();
	}
	
	_restoreDbSystem();
}

//#pragma CODE_SECTION(_pcdeleteRecord, ".dbmenu_code")
#pragma CODE_SECTION(_pcdeleteRecord, ".sram0_resident")
// Function deletes selected record on Neuros and inform PC to delete.
static void _pcdeleteRecord(void)
{
	char 	fname[FAT_MAXLFN];
	USHORT 	len;
	
	_preserveDbSystem();
	
	len = DB_getField((DB_DATA *)(dbBUF+2), AUDIO_PATH_DBFLDIDX, 
								(DB_DATA *)fname, &DB_qinfo[dbHdl]);
	GEN_strUnpack((UINT16*)fname, len);
	FAT_delete(fname);
	DB_deleteRecordByMdb(DB_rootID(DB_id), ((ULONG)dbBUF[0]<<16)|dbBUF[1]);
	
	UI_earPut(SYS_isHDDpresent()? strDISKC:strDISKD,
		 		DELETE_PC_AUDIO,(PEAR_DATA)fname, strlen(fname)+1, 0);
		 		
	if(SYS_isHDDpresent())
	{
		SYS_NAND_DBMOD_2HDD_PENDING();
	}
	else
	{
		SYS_NAND_CONTENTS_CHANGED();
	}
	
	_restoreDbSystem();
}

//#pragma CODE_SECTION(_deleteOnsync, ".dbmenu_code")
#pragma CODE_SECTION(_deleteOnsync, ".sram0_resident")
// Function informs PC to delete upon sync.
static void _deleteOnsync(void)
{
	int    pri;
	USHORT fname[FAT_MAXLFN];
	USHORT len;
	long   disksp;
		
	DB_LOCK(SYS_FOREVER);
	pri = SYS_SETPRI(SYS_BGDPRI);
	SYS_kbdDisabled();
	SYS_setBusy();
	
	len = DB_getField((DB_DATA *)(dbBUF+2), AUDIO_PATH_DBFLDIDX, 
								(DB_DATA *)fname, &DB_qinfo[dbHdl]);
	GEN_strUnpack((UINT16*)fname, len);
	
	DB_getField((DB_DATA *)(dbBUF+2), AUDIO_SIZE_DBFLDIDX, 
								(DB_DATA *)&disksp, &DB_qinfo[dbHdl]);
									
	UI_earPut(SYS_isHDDpresent()? strDISKC:strDISKD,
		 		DELETE_ON_SYNC,(PEAR_DATA)fname, strlen((const char*)fname)+1, disksp);
		
	DB_UNLOCK();
	SYS_clearBusy();
	SYS_SETPRI(pri);
	SYS_kbdEnabled();
}


//#pragma CODE_SECTION(_removeRecord, ".dbmenu_code")
#pragma CODE_SECTION(_removeRecord, ".sram3_resident")
// Function is hardcoded to remove record from Mymix.
static void _removeRecord(void)
{
	int    pri;
	USHORT fname[FAT_MAXLFN];
	USHORT len;
		
	DB_LOCK(SYS_FOREVER);
	pri = SYS_SETPRI(SYS_BGDPRI);
	SYS_kbdDisabled();
	SYS_setBusy();
	
	DB_removeRecord(DB_childID(DBnav.audio, 1), DB_fldEntry, DB_actvItem);

	len = DB_getField((DB_DATA *)(dbBUF+2), AUDIO_PATH_DBFLDIDX, 
								(DB_DATA *)fname, &DB_qinfo[dbHdl]);
	GEN_strUnpack((UINT16*)fname, len);
		
	UI_earPut(SYS_isHDDpresent()? strDISKC:strDISKD,
		 		REMOVE_FROM_QUEUE,(PEAR_DATA)fname, strlen((const char*)fname)+1, 0);

	if(SYS_isHDDpresent())
	{
		SYS_NAND_DBMOD_2HDD_PENDING();
	}
	else
	{
		SYS_NAND_CONTENTS_CHANGED();
	}
	
	UI_audioPresetUpdate(-1);
		
	DB_UNLOCK();
	SYS_clearBusy();
	SYS_SETPRI(pri);
	
	if( SYS_isPlayActive() )
	{
		mMSG_send(uiParentMsgQ, SYS_MSG_ID, SMYMIXCHANGED, 1, SYS_FOREVER);
	}
	SYS_kbdEnabled();
}


//#pragma CODE_SECTION(_isMymix, ".dbmenu_code")
#pragma CODE_SECTION(_isMymix, ".sram3_resident")
// Check to see if current record matches "!MyMix".
static BOOL _isMymix( void )
{
	USHORT		buf[5];
	USHORT 		record[DB_MAXRECLEN];
	DB_HDL		hdl;
	
	if((DB_fldIdx==1)&&(DB_fldEntry==1)&&(DBnav.audio == DB_id))
	{
		hdl = DB_queryFirst(DB_childID(DB_id, 1), 0, 0, 1, record);
		if(DB_INVALID_HDL != hdl)
		{
			DB_getField(record+2,0,record,&DB_qinfo[hdl]);
			DB_queryClose(hdl);
					
			if(record[0] == ( ('!'<<8)|'M') )
			{
				if(record[1] == ( ('y'<<8)|' ') )
				{
					if(record[2] == ( ('M'<<8)|'i') )
					{	
						if(record[3] == ( ('x'<<8)| 0) )
						{
							if(record[4] == 0) return TRUE;
						}
					}
				}
			}
		}
	}
	
	return FALSE;
}

static BOOL _bPlayPending;
static int  _pri;
//#pragma CODE_SECTION(_preserveDbSystem, ".dbmenu_code")
#pragma CODE_SECTION(_preserveDbSystem, ".sram3_resident")
// Function checks to maintain the DB system integrity by applying the 
// DB lock.
static void _preserveDbSystem(void)
{
	_bPlayPending = FALSE;
	_pri = SYS_SETPRI(SYS_BGDPRI);
	if(SYS_isPlayActive())
	{
		// Temporily stops playback.
		mMSG_send(uiParentMsgQ, SYS_MSG_ID, SSTATE_END,	DONTCARE, SYS_FOREVER);
		_bPlayPending = TRUE;
	}
	DB_LOCK(SYS_FOREVER);
 	SYS_kbdDisabled();
	SYS_setBusy();
}

//#pragma CODE_SECTION(_restoreDbSystem, ".dbmenu_code")
#pragma CODE_SECTION(_restoreDbSystem, ".sram3_resident")
// Function restores DB system operation, including playback resume.
static void _restoreDbSystem(void)
{
	SYS_clearBusy();
	DB_UNLOCK();
	SYS_SETPRI(_pri);
	
	if(TRUE == _bPlayPending)
	{
		mMSG_send(uiParentMsgQ, SYS_MSG_ID, SSTART2PLAY, 0, SYS_FOREVER);
		mMSG_send(uiParentMsgQ, KBD_MSG_ID, KEY_BACK, DONTCARE, SYS_FOREVER);
	}
	SYS_kbdEnabled();
}

#ifdef M3U_SUPPORT
//#pragma CODE_SECTION(_add2queue, ".dbmenu_code")
#pragma CODE_SECTION(_add2queue, ".sram0_resident")

// Function adds track to play queue.
static void _add2queue(void)
{
	ULONG				duration;
	ULONG				size;
	char				fname[FAT_MAXLFN];
	char 				artist[ARTIST_CHARNUM];
	char				title[TITLE_CHARNUM];
	char				album[ALBUM_CHARNUM];
	char 				genre[GENRE_CHARNUM];
	
	DB_LOCK(SYS_FOREVER);
		
	UI_interpretAudioRecord ( 	&DB_qinfo[dbHdl],
								(USHORT *)(dbBUF+2),
								fname,
								artist,
								title,
								album,
								genre,
								NULL,
								NULL,
								&duration,
								&size );		
	
	UI_m3uPut(0, fname, artist, title, album, genre, duration, size);
					

	DB_UNLOCK();
		
	
	if( SYS_isPlayActive() )
	{
		mMSG_send(uiParentMsgQ, SYS_MSG_ID, SPLAYQCHANGED, 0, SYS_FOREVER);
	}
		
	//	if(SYS_isHDDpresent())
	//	{ 
	//		SYS_NAND_DBMOD_2HDD_PENDING();
	//	}
	//	else
	//	{
	//		SYS_NAND_CONTENTS_CHANGED();
	//	}
}

#endif // M3U_SUPPORT
/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
