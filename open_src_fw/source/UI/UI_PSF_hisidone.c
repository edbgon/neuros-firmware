/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides parent HiSi complete state handle.
///
/// <B>REVISION</B>
/// @li 12/11/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/13/2004 M.GAO	<br>
///		Adjust clip audio duration to 30 seconds.
///	@li 01/14/2004 M.GAO	<br>
///		Set up play source before initiating playbac.
/// @li 03/22/2004 M.GAo	<br>
///		Added audio file full path support.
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
#define HISI_FROM_FMRADIO 	0x01
#define HISI_FROM_MIC		0x02
#define HISI_FROM_LINE		0x03


static void _loadHisiDoneTmplt(const char *, int);
static void _addHisi2Db(void);
static PARENT_STATE _ximAction(st_MSG *);
static void _playHisi(st_MSG *);

/*-- STATIC DATA ------------------------------------------------------------*/
static HMENU			menu = INVALID_MENU_HDL;

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_PSF_hisidone, ".hisidone_code")
///
/// Function serves as the parent HiSi complete state handle.
/// 
/// @param msgIN
///			Input message.
/// @return
///			Next state.
///
PARENT_STATE UI_PSF_hisidone( st_MSG * msgIN )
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
	    		_loadHisiDoneTmplt(Ui.fname, (int)ENCODER_getSource());
	    		menu = mMENU_create((void *)&MENU_buf[0]);
	    		TMR_create(TMR_HISIDONE, 250, THISIDONE, 0, NO_RELOAD);
	    		return P_HISIDONE;
	    	}
	    	case SSTATE_END:
	    	{
	    		mMENU_action(menu, MENU_CLOSE);
	    		TMR_delete(TMR_HISIDONE);
    			_addHisi2Db();
    			if(SYS_isRadioActive()) 
    			{
    				AUDIO_setInterface(AI_SHUTDOWN);
    			}
	    		return P_NULL;
	    	}
	    	case SMSGBOX_EXIT:
	    	{
	    		if(MENU_curMsgbx() == MSGBX_DELETEHISICLIP)
	    		{
	    			if(BTN_YES == d2)
	    			{
	    				mMENU_action(menu, MENU_CLOSE);
	    				TMR_delete(TMR_HISIDONE);
	    				FAT_delete(Ui.path);
	    				
	    				if(SYS_isRadioActive()) return P_RADIO;
    					return P_NULL;	    				
	    			}
	    			else TMR_create(TMR_HISIDONE, 250, THISIDONE, 0, NO_RELOAD);
	    		}	    		
	    	}
	    	case SXIM_EXIT:	return _ximAction(msgIN);	
		}	
    	break;
    
    case TMR_MSG_ID:
    	switch(d1)
    	{
    		case THISIDONE:
    		{
    			mMENU_action(menu, MENU_CLOSE);
    			mMSG_send(uiChildMsgQ, SYS_MSG_ID, SSTATE_END, DONTCARE, SYS_FOREVER);
    			_addHisi2Db();
    			if(SYS_isRadioActive()) return P_RADIO;
    			return P_NULL;
    		}
    	}
    	break;
    	
    case KBD_MSG_ID:
    	switch(d1)
    	{
    		case KEY_BACK:
    			TMR_delete(TMR_HISIDONE);
    			mMENU_action(menu, MENU_CLOSE);
    			_addHisi2Db();
    			if(SYS_isRadioActive()) return P_RADIO;
    			return P_NULL;

    		case KEY_PLAY:
    			_playHisi(msgIN);
	    		return P_PLAY;
	    	
	    	case KEY_SELECT:
	    		TMR_delete(TMR_HISIDONE);
				mMSG_send(uiChildMsgQ, SYS_MSG_ID, SXIM_CREATE, XIMWIN_HISIDONE, SYS_FOREVER);
				break;			
    	}
    	break;
    }
    
    return P_HISIDONE;
}

#pragma CODE_SECTION(_loadHisiDoneTmplt, ".hisidone_code")
// Function loads the HiSi done template data.
static void _loadHisiDoneTmplt( const char * pFname, int src )
{
	MENU_buf[0] = DP_HISIDONE;
	
	// data structure.
	// 0: 	file name data pointer.
	// 1:	audio source
	MENU_buf[1] = (int)pFname;	
	MENU_buf[2] = src; 
}

#pragma CODE_SECTION(_playHisi, ".hisidone_code")
// Function plays back the newly recorded hisi clip.
static void _playHisi(st_MSG * msgIN)
{
	TMR_delete(TMR_HISIDONE);
	// Adjust clip audio length.
	Audio.duration = 30;
	
	mMENU_action(menu, MENU_CLOSE);
	SYS_fromHisi();
	UI_setPlaySource(PLAY_FROM_HISI_DONE);
	msgIN->d2 = DONTCARE;
	if(SYS_isRadioActive())
	{
		AUDIO_setInterface(AI_SHUTDOWN);
	}
}

#pragma CODE_SECTION(_addHisi2Db, ".hisidone_code")
// Function adds the newly recorded hisi clip to db.
static void _addHisi2Db(void)
{
	USHORT 	ii;
	char 	strSrc[20]; // HiSi source string specifier. 
						// 0:   source ID. 
						// 1-x: source description string.
	char * 	pC = &strSrc[0];
	int		pri;
	char 	strHISIDIR[16];

	pri = SYS_SETPRI(SYS_BGDPRI);
	SYS_setBusy();
	
	switch(ENCODER_getSource())
	{
		case ES_MIC:
				*pC++ = HISI_FROM_MIC;
				*pC++ = 'M';
				*pC++ = 'I';
				*pC++ = 'C';
				*pC = 0;
				break;
				
		case ES_LINEIN:
				*pC++ = HISI_FROM_LINE;
				*pC++ = 'L';
				*pC++ = 'I';
				*pC++ = 'N';
				*pC++ = 'E';
				*pC = 0;
				break;
				
		case ES_RADIO:
		default:
				*pC++ = HISI_FROM_FMRADIO;
				*pC++ = 'F';
				*pC++ = 'M';
				*pC++ = ' ';
				pC += GEN_int2ASCII( sysParam.station, pC, FALSE, 0);
				/* Insert '.' */
				*pC     = *(pC-1);
				*(pC-1) = '.';
				*(pC+1) = 0;
				break;
	}
	
	UI_insertHisiRecord(Ui.fname, strSrc, Ui.path);
	
	if(SYS_isHDDpresent())
	{
		UI_earPut(strDISKC, HISI_RECOGNIZATION,(PEAR_DATA)Ui.fname,strlen(Ui.fname)+1, 0);
		SYS_NAND_DBMOD_2HDD_PENDING();
	}
	else
	{
		UI_earPut(strDISKD, HISI_RECOGNIZATION,(PEAR_DATA)Ui.fname,strlen(Ui.fname)+1, 0);
		SYS_NAND_CONTENTS_CHANGED();
	}	
	
	SYS_clearBusy();
	SYS_SETPRI(pri);
}


#pragma CODE_SECTION(_ximAction, ".hisidone_code")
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
			TMR_delete(TMR_HISIDONE);
			UI_msgbxCreate(MSGBX_DELETEHISICLIP);
			return P_HISIDONE;
   			
		case XIM_DEV_PLAY:
			_playHisi(msgIN);
			return P_PLAY;			
		}
		break;
	}
	
	TMR_create(TMR_HISIDONE, 250, THISIDONE, 0, NO_RELOAD);
	// All defaults to simply close XIM and do nothing.
	return P_HISIDONE;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
