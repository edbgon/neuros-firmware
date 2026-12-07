/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides parent record complete state handle.
///
/// <B>REVISION</B>
/// @li 12/11/2003 M.GAO	<br>
///     Initial creation.
///	@li 01/14/2004 M.GAO	<br>
///		Set up play source before initiating playbac.
/// @li 03/22/2004 M.GAo	<br>
///		Added audio file full path support.
/// @li 07/06/2004 M.GAO	
///		Added recordings auto-recovery support.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../system/sys_main.h"
#include "../system/sys_clock.h"
#include "../system/sys_param.h"
#include "../audio/audio.h"
#include "../encoder/encoder.h"
#include "../ear/ear.h"
#include "ui.h"
#include "xim.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
static void _loadRecorderDoneTmplt(const char *, int);
static void _addRecord2Db(void);
static PARENT_STATE _ximAction(st_MSG *);
static void _playRecord(st_MSG *);

/*-- STATIC DATA ------------------------------------------------------------*/
static HMENU			menu = INVALID_MENU_HDL;

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_PSF_recorddone, ".recorddone_code")
///
/// Function serves as the parent record complete state handle.
/// 
/// @param msgIN
///			Input message.
/// @return
///			Next state.
///
PARENT_STATE UI_PSF_recorddone( st_MSG * msgIN )
{	
	MSG_ID      	id = msgIN->id;     
    MSG_DATA		d1 = msgIN->d1; 
    MSG_DATA		d2 = msgIN->d2;

	switch(id)
	{
	case SYS_MSG_ID:
		
		switch(d1)
		{
			case SSTATE_START:
	    	{
	    		char 	strDuration[16];	    		

	    		_loadRecorderDoneTmplt(Ui.fname, (int)ENCODER_getSource());
	    		menu = mMENU_create((void *)&MENU_buf[0]);
				GEN_createTimeString(SYS_getCurRecordDuration(), strDuration);			
				mMENU_update(menu, 4, (ULONG)strDuration, FALSE);
				mMENU_refresh(menu);
				TMR_create(TMR_RECORDDONE, 250, TRECORDDONE, 0, NO_RELOAD);

	    		return P_RECORDDONE;
	    	}
	    	case SSTATE_END:
	    	{
	    		mMENU_action(menu, MENU_CLOSE);
	    		TMR_delete(TMR_RECORDDONE);

    			_addRecord2Db();

    			if(SYS_isRadioActive()) 
    			{
    				AUDIO_setInterface(AI_SHUTDOWN);
    			}
	    		return P_NULL;
	    	}
	    	case SMSGBOX_EXIT:
	    	{
	    		if(MENU_curMsgbx() == MSGBX_DELETERECORDFILE)
	    		{
	    			if(BTN_YES == d2)
	    			{
	    				mMENU_action(menu, MENU_CLOSE);
	    				TMR_delete(TMR_RECORDDONE);
	    				FAT_delete(Ui.path);
	    				
	    				if(SYS_isRadioActive()) return P_RADIO;
    					return P_NULL;	    				
	    			}
	    			else TMR_create(TMR_RECORDDONE, 250, TRECORDDONE, 0, NO_RELOAD);
	    		}	    		
	    	}
	    	case SXIM_EXIT:	return _ximAction(msgIN);	
		}	
    	break;
    
    case TMR_MSG_ID:
    	switch(d1)
    	{
    		case TRECORDDONE:
    		{
    			mMENU_action(menu, MENU_CLOSE);
    			mMSG_send(uiChildMsgQ, SYS_MSG_ID, SSTATE_END, DONTCARE, SYS_FOREVER);
    			_addRecord2Db();
    			if(SYS_isRadioActive()) return P_RADIO;
    			return P_NULL;
    		}
    	}
    	break;
    	    	
    case KBD_MSG_ID:
    	switch(d1)
    	{
    		case KEY_BACK:
    			TMR_delete(TMR_RECORDDONE);
    			mMENU_action(menu, MENU_CLOSE);
    			_addRecord2Db();
    			if(SYS_isRadioActive()) return P_RADIO;
    			return P_NULL;

    		case KEY_PLAY:
    			_playRecord(msgIN);
	    		return P_PLAY;
			
			case KEY_SELECT:
	    		TMR_delete(TMR_RECORDDONE);
				mMSG_send(uiChildMsgQ, SYS_MSG_ID, SXIM_CREATE, XIMWIN_RECORDDONE, SYS_FOREVER);
				break;			
    	}
    	break;
    }
    
    return P_RECORDDONE;
}

#pragma CODE_SECTION(_loadRecorderDoneTmplt, ".recorddone_code")
// Function loads the recorder tmplate data.
static void _loadRecorderDoneTmplt( const char * pFname, int src )
{
	MENU_buf[0] = DP_RECORDERDONE;
	
	// data structure.
	// 0: 	file name data pointer.
	// 1:	audio source
	MENU_buf[1] = (int)pFname;	
	MENU_buf[2] = src; 
}

#pragma CODE_SECTION(_playRecord, ".recorddone_code")
// Function plays back the newly recorded file.
static void _playRecord(st_MSG * msgIN)
{
	TMR_delete(TMR_RECORDDONE);
	mMENU_action(menu, MENU_CLOSE);
	UI_setPlaySource(PLAY_FROM_RECORD_DONE);
	SYS_fromRecording();
	msgIN->d2 = DONTCARE;
	if(SYS_isRadioActive())
	{
		AUDIO_setInterface(AI_SHUTDOWN);
	}
}

#pragma CODE_SECTION(_addRecord2Db, ".recorddone_code")
// Function adds the newly recorded hisi clip to db.
static void _addRecord2Db(void)
{
	USHORT 	ii;
	char 	strSrc[20]; // Record source string specifier. 
						// 0:   source ID. 
						// 1-x: source description string.
	char * 	pC = &strSrc[0];
	int		pri;
	char 	strRECORDDIR[16];
	
	SYS_kbdDisabled();
	pri = SYS_SETPRI(SYS_BGDPRI);
	SYS_setBusy();
	
	switch(ENCODER_getSource())
	{
		case ES_MIC:
				*pC++ = 'M';
				*pC++ = 'i';
				*pC++ = 'c';
				*pC++ = 'r';
				*pC++ = 'o';
				*pC++ = 'p';
				*pC++ = 'h';
				*pC++ = 'o';
				*pC++ = 'n';
				*pC++ = 'e';
				*pC = 0;
				break;
				
		case ES_LINEIN:
				*pC++ = 'L';
				*pC++ = 'i';
				*pC++ = 'n';
				*pC++ = 'e';
				*pC++ = ' ';
				*pC++ = 'I';				
				*pC++ = 'n';
				*pC = 0;
				break;
				
		case ES_RADIO:
		default:
				*pC++ = 'F';
				*pC++ = 'M';
				*pC++ = ' ';
				*pC++ = 'R';
				*pC++ = 'a';
				*pC++ = 'd';
				*pC++ = 'i';
				*pC++ = 'o';
				*pC = 0;				
				break;
	}
	
	UI_insertAudioRecord(	Ui.fname,
							NULL,
							NULL,
							NULL,
							NULL,
							(char*)strSrc,
							SYS_getCurRecordDuration(),
							Audio.file.size/512,
							Ui.path );
	
	if(SYS_isHDDpresent())
	{
		UI_earPut(strDISKC, ADD_RECORDINGS,(PEAR_DATA)Ui.path,strlen(Ui.path) + 1,0 );
		SYS_NAND_DBMOD_2HDD_PENDING();
	}
	else
	{
		UI_earPut(strDISKD, ADD_RECORDINGS,(PEAR_DATA)Ui.path,strlen(Ui.path) + 1,0 );
		SYS_NAND_CONTENTS_CHANGED();
	}	
	
	// Delete history.
	{
		unsigned short history[128];
		history[0] = 0;
		SYS_setParams(UNFINISHED_ACTION, (void *)history);
	}
	
	SYS_clearBusy();
	SYS_SETPRI(pri);
	SYS_kbdEnabled();
}


#pragma CODE_SECTION(_ximAction, ".recorddone_code")
// Function handles various XIMs.
static PARENT_STATE _ximAction(st_MSG * msgIN)
{
	XIM_ACTTYPE			actType;
	XIM_ACTID	 		actID;
	UINT 				ximID = msgIN->d2;
	
	actType = (XIM_ACTTYPE)((ximID & 0xC000)>>14);			
	actID = (XIM_ACTID)(ximID & 0x3FFF);

	switch( actType ) 
	{
	case XIM_ACT_DEV:	/* Device completed actions. */
		actID = (XIM_ACTID)(actID | XIM_DEV_IDMASK);
		switch( actID ) 
		{
		case XIM_DEV_DELETE:			
			TMR_delete(TMR_RECORDDONE);
			UI_msgbxCreate(MSGBX_DELETERECORDFILE);
			return P_RECORDDONE;
   			
		case XIM_DEV_PLAY:
			_playRecord(msgIN);
			return P_PLAY;			
		}
		break;
	}
	
	TMR_create(TMR_RECORDDONE, 250, TRECORDDONE, 0, NO_RELOAD);
	// All defaults to simply close XIM and do nothing.
	return P_RECORDDONE;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
