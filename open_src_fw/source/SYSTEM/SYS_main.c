/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides operating system task handle.
///
/// <B>REVISION</B>
/// @li 09/26/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/13/2004 M.GAO	<br>
///		Does not allow HPLAY to power down before system has
///		been fully powered up.
///	@li 01/16/2004 M.GAO	<br>
///		Check the SBATLOW_SHUTDOWN message in UI_child.
/// @li 01/26/2004 M.GAO	<br>
///		Modified st_AUDIO to use bit-map flag to determine if it is hisi
///		recording or not.
///		Added myfi shutdown timer support code.
/// @li 01/29/2004 M.GAO	<br>
///		Disable keyboard upon low power shutdown.
/// @li 02/08/2004 M.GAO	<br>
///		SPOWER_UNPLUG message needs to be passed over to GUI.
/// @li 02/13/2004 M.GAO
///		Disable preset and hisi button while in linkIt mode.
/// @li 02/18/2004 M.GAO
///		Do NOT respond to HiSi/Preset button before power sequence is done.
/// @li 03/05/2004 M.GAO
///		Added HDD delayed power control code.
/// @li 03/22/2004 M.GAO
///		Disabled Auto-off timer right before USB interface is started.
/// @li 04/08/2004 M.GAO
///		Shut down HDD in child UI.
///	@li 07/21/2004 M.GAO
///		Disable keyboard when shutdown request is detected.
/// @li 07/28/2004 M.GAO
///		Backlight stays on upon power plug only when it is not set to off.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "sys_main.h"
#include "sys_hardware.h"
#include "sys_hiddenfeature.h"
#include "sys_clock.h"
#include "sys_led.h"
#include "sys_assert.h"
#include "../keyboard/keyboard.h"
#include "../message/message.h"
#include "../coder/coder.h"
#include "../encoder/encoder.h"
#include "../lcd/lcd.h"
#include "../usb/usb.h"
#include "../db/db.h"
#include "../ui/ui.h"
#include "../basicboot/bootmode.h"
#include "../generic/eeprom.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
#define F_WAIT_UI_CHILD		0x0001
#define F_WAIT_UI 			0x0002
#define F_WAIT_UI_PARENT	0x0004

#define UI_getKSFhdl(s)	KSFHDL_TABLE[s]
#define RETURN_K_WAIT_IDLE() { waitKEY_HISI = FALSE; return K_WAIT_IDLE;}

static void _wait2record(int);
static void _hfDetect(st_MSG *);

// Following to support a key sequence hidden feature.
enum
{
	_HF_BEGIN,
	_HF_K1DETECT,
	_HF_K2DETECT,
	_HF_K3DETECT,
	_HF_K4DETECT
};

/*-- STATIC DATA ------------------------------------------------------------*/
static MSG_DATA	waitMsgData1 = 0x0ffff;
static MSG_DATA waitMsgData2 = DONTCARE;
static UINT		waitFlag;
static BOOL		waitKEY_HISI = FALSE;
int				SYS_lockLight = 0;	// bobris: the lock switch holds the backlight on (SLOCKLIGHT)
static int 		hfState;

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(SYS_main, ".saram0_3_resident")
///
/// Function serves as operating system task handle.
/// 
void SYS_main( void )
{	
    st_MSG 		msgIN;
    MSG_ID      id;     
    MSG_DATA	d1; 
    MSG_DATA	d2;
    KSTATE		curstate = K_IDLE;
	KSFHDL 		KSFHDL_TABLE[] = 
					{			
						SYS_SF_idle,
						SYS_SF_waitIdle
					};
    SYS_hwInit();
#ifdef RTS_SELFTEST
	{	// bobris: test build only (TEST=rts), before any disk access
		extern void RTS_selfTest(void);
		RTS_selfTest();
	}
#endif
    MSG_init();
    FAT_hdlInit();
    sysMsgQ = MSG_createQ(SYS_MSG_Q_LENGTH);
    hfState = _HF_BEGIN;
    
    while(1)
    {
    	mMSG_get(sysMsgQ, &msgIN, SYS_FOREVER);
    	id = msgIN.id;     
    	d1 = msgIN.d1; 
    	d2 = msgIN.d2;

    	// Generic system messages.
    	if(SYS_MSG_ID == id)
    	{
    		switch(d1)
    		{
	    		case SLOCKLIGHT:	// bobris: the lock switch holds the light on
	    		{
	    			SYS_lockLight = d2;
	    			if(d2)
	    			{
	    				TMR_delete(TMR_BACKLIGHT);
	    				SYS_onOffLEDs(KBD_LED, LED_ON);
	    			}
	    			else if(1 == sysParam.backlight) SYS_onOffLEDs(KBD_LED, LED_OFF);
	    			else if(!SYS_isPowerPlugged())
	    			{
	    				ULONG backlite[2] = {500, 1500};
	    				TMR_create(TMR_BACKLIGHT, backlite[sysParam.backlight-2], 
	    							TBACKLIGHTOFF, 0, NO_RELOAD);
	    			}
	    			continue;
	    		}
	    		case SAUDIOCTL:
		   		{
		   			switch(d2)
		   			{
		   				case AI_CONFIG: AUDIO_config();	break;
		   				case AI_START: 	AUDIO_start();	break;
		   				case AI_PAUSE: 	AUDIO_pause();	break;
		   				case AI_STOP:	AUDIO_stop();	break;
		   				case AI_SHUTDOWN: AUDIO_shutdown();	break;
		   				case AI_UNMUTE: AUDIO_unmute();	break;
		   			}
		   			continue;
		   		}
		   	}
    	}
    	else if(KBD_MSG_ID == id)
    	{
    		SYS_autoffReset();
    		_hfDetect(&msgIN);
    		if( (sysParam.backlight != 1)&&(!SYS_isPowerPlugged())&&(!SYS_lockLight) )
    		{
    			ULONG backlite[2] = {500, 1500};
				SYS_onOffLEDs(KBD_LED, LED_ON);
				TMR_create(TMR_BACKLIGHT, backlite[sysParam.backlight-2], 
							TBACKLIGHTOFF, 0, NO_RELOAD);
    		}
    	}
    	else if(TMR_MSG_ID == id)
    	{
    		if(TBACKLIGHTOFF == d1) 
    		{
    			if(!SYS_lockLight) SYS_onOffLEDs(KBD_LED, LED_OFF);	// bobris
    			continue;
    		}
    		else if(TMYFISHUTDOWN == d1)
    		{
    			AUDIO_myfiShutdown();
    			continue;
    		}
    		else if(THDDPOWEROFF == d1)
    		{
    			MSG_send(uiChildMsgQ, &msgIN, SYS_FOREVER);
    			continue;
    		}
    		else if(THFKEYSEQUENCE == d1)
    		{
    			hfState = _HF_BEGIN;
    			continue;
    		}
    	}
    	
    	curstate = UI_getKSFhdl(curstate)(&msgIN);
   		SYS_stackassert(SYS_MAIN);
    }
}

#pragma CODE_SECTION(SYS_SF_idle, ".sram3_resident")
///
/// Function serves as the system idle state handle.
/// 
/// @param msgIN
///			Input message.
/// @return
///			Next state.
///
KSTATE SYS_SF_idle( st_MSG * msgIN )
{
	MSG_ID      	id = msgIN->id;     
    MSG_DATA		d1 = msgIN->d1; 
    MSG_DATA		d2 = msgIN->d2;
    
    switch( id )
    {
   	case KBD_MSG_ID:
   		// If a different key detected before double click of hisi is verfied, 
   		// discard hisi key.
   		if( (TRUE == waitKEY_HISI)&&(KEY_HISI != d1) )
   		{ 
   			TMR_delete(TMR_HISI_DOUBLE_CLICK);
   			waitKEY_HISI = FALSE;
   		}
   		switch(d1)
   		{
   			case KEY_HPLAY:
	   		{   			
	   			if(SYS_isDiagnosisMode()) return K_IDLE;
	   			if(!SYS_isPowerupSequenceDone()) return K_IDLE;
	   			
	   			SYS_kbdDisabled();
	   			
	   			SYS_breakPreset(0);
	   			waitMsgData1 = SSHUT_DOWN;
	   			waitMsgData2 = DONTCARE;
				waitFlag    = F_WAIT_UI_CHILD|F_WAIT_UI|F_WAIT_UI_PARENT;
				mMSG_send(uiChildMsgQ, SYS_MSG_ID, SSTATE_END, DONTCARE, SYS_FOREVER);
	   			RETURN_K_WAIT_IDLE();
	   		}
	   		case KEY_HPRESET1:
	   		case KEY_HPRESET2:
	   		case KEY_HPRESET3:
	   		case KEY_HPRESET4:
	   		case KEY_HPRESET5:
	   		{
	   			if(SYS_isDiagnosisMode()) return K_IDLE;
	   			if(SYS_HF_linkit()) return K_IDLE;
	   			if(!SYS_isPowerupSequenceDone()) return K_IDLE;
	   			
	   			if(SYS_isPresetable())
	   			{
	   				waitMsgData1 = SPRESET;
	   				waitMsgData2 = d1-KEY_HPRESET1+1;
					waitFlag    = F_WAIT_UI_CHILD;
					mMSG_send(uiChildMsgQ, SYS_MSG_ID, SSTATE_END, DONTCARE, SYS_FOREVER);
	   				RETURN_K_WAIT_IDLE();
	   			}
	   			else UI_msgbxCreate(SYS_isAudioActive()? MSGBX_TIP_PRESETNA: MSGBX_TIP_PRESET);	
	   			return K_IDLE;
	   		}
	   		case KEY_PRESET0:
	   		case KEY_PRESET1:
	   		case KEY_PRESET2:
	   		case KEY_PRESET3:
	   		case KEY_PRESET4:
	   		case KEY_PRESET5:
	   		{
	   			int ii = d1-KEY_PRESET0;
	   			
	   			if(SYS_isDiagnosisMode()) return K_IDLE;
	   			if(SYS_HF_linkit()) return K_IDLE;
	   			if((!SYS_isPowerupSequenceDone())&&(KEY_PRESET0 != d1)) return K_IDLE;
	   			
	   			if( (TRUE == UI_isPresetValid(ii))&&(!SYS_isRecordActive()) )
	   			{
	   				waitMsgData1 = SGO2PRESET;
	   				waitMsgData2 = ii;
	   				// Only preserve radio
	   				waitFlag =(SYS_isRadioActive())?
	   					F_WAIT_UI_CHILD|F_WAIT_UI:F_WAIT_UI_PARENT|F_WAIT_UI_CHILD|F_WAIT_UI;
					mMSG_send(uiChildMsgQ, SYS_MSG_ID, SSTATE_END, DONTCARE, SYS_FOREVER);
	   				RETURN_K_WAIT_IDLE();
	   			}
	   			return K_IDLE;
	   		}
   			case KEY_HISI:
   			{
   				if(SYS_isDiagnosisMode()) return K_IDLE;
   				if(SYS_HF_linkit()) return K_IDLE;
   				if(!SYS_isPowerupSequenceDone()) return K_IDLE;
   				
   				// If HiSi or Record command is already issued, HiSi double click 
   				// detection is disabled.
   				if(SYS_isRecordActive()) break;
   				else
   				{
	   				// bobris: Xtra Gear > HiSi Key = Record: one press records.
	   				if(SYS_isHisiRecord())
	   				{
	   					_wait2record(1);
	   					return K_WAIT_IDLE;
	   				}
	   				if( TRUE == waitKEY_HISI)
	   				{
	   					// Double click of HISI detected.
	   					TMR_delete(TMR_HISI_DOUBLE_CLICK);
	   					_wait2record(1);
	   					return K_WAIT_IDLE;
	   				}
	   				else
	   				{
	   					waitKEY_HISI = TRUE;
	   					TMR_create(TMR_HISI_DOUBLE_CLICK, 40, THISI_DOUBLECLICK, 0, NO_RELOAD);
	   				}
	   				return K_IDLE;
	   			}
   			}
   		}
   		break;
    	
   	case SYS_MSG_ID:
   		switch( d1 )
   		{
			case SSTART2HISI:
			{
				// This happens only when player is powered up to HiSi mode.
				_wait2record(0);
				return K_WAIT_IDLE;
			}
			case SCREATETASK:
			{
				switch(d2)
				{
					case DECODER_TASKS:
						if(!SYS_isDecoderTaskCreated())
						{
							SYS_createDecoderTask();
							SYS_decoderTaskCreated();
						}
						break;
					case ENCODER_TASKS:
						SYS_createEncoderTask();
						break;	
					default:
						GEN_load(DISKDB_CODE);
						GEN_load(DISKDB_CONST);
						GEN_reinit(DISKDB_OBJ);
						SYS__createDiskDbTask((DDT_HDL)d2);
						break;
				}
				return K_IDLE;
			}
	   		// USB support start.
	   		case SUSB_PLUG:
	   		{
	   		 	waitMsgData1 = SUSB_PLUG;
	   		 	waitMsgData2 = d2;
				waitFlag    = F_WAIT_UI_CHILD|F_WAIT_UI|F_WAIT_UI_PARENT;
				mMSG_send(uiChildMsgQ, SYS_MSG_ID, SSTATE_END, DONTCARE, SYS_FOREVER);
	   			RETURN_K_WAIT_IDLE();
	   		}    			
	   		case SUSB_START:
	   		{
	   			SYS_autoffDisable();
	   			SYS_kbdDisabled();
	   			if(d2 == 0)
	   			{
		   			GEN_load(USB_CODE);
					GEN_load(USB_CONST);
		   			GEN_reinit(USB_OBJ);
		   			USB_createTask();
		   		}
	   			return K_IDLE;
	   		}
	   		case SUSB_UNPLUG:
	   		{
	   			if(d2 == 0) USB_deleteTask();
	   			SYS_kbdEnabled();
	   			break; 			
	   		}
	   		case SUSB_STOP:	
	   		{
	   			SYS_autoffEnable();
	   			return K_IDLE;
	   		}
	   		// USB support end.
	   		case SSTART2PLAY:
	   		{
	   			waitMsgData1 = SSTART2PLAY;
	   			waitMsgData2 = d2;
				waitFlag     = F_WAIT_UI_CHILD;
				mMSG_send(uiChildMsgQ, SYS_MSG_ID, SSTATE_END, DONTCARE, SYS_FOREVER);
	   			RETURN_K_WAIT_IDLE();
	   		}
	   		case SPOWER_LOW:
	   		{
	   			SYS_kbdDisabled();
	   			waitMsgData1 = SBATLOW_SHUTDOWN;
	   			waitMsgData2 = DONTCARE;
	   			waitFlag     = F_WAIT_UI_CHILD;
				mMSG_send(uiChildMsgQ, SYS_MSG_ID, SSTATE_END, DONTCARE, SYS_FOREVER);
	   			RETURN_K_WAIT_IDLE();
	   		}
	   		case SPOWER_PLUG:
	   		{
	   			if(1 != sysParam.backlight)
	   			{
	   				TMR_delete(TMR_BACKLIGHT);
	   				SYS_onOffLEDs(KBD_LED, LED_ON);
	   			}
	   			return K_IDLE;
	   		}
	   		case SPOWER_UNPLUG:
	   		{
	   			if(!SYS_lockLight) SYS_onOffLEDs(KBD_LED, LED_OFF);	// bobris
	   			break;
	   		}
	   		case SHIDDENFEATURE:
	   		{
	   			waitMsgData1 = SHIDDENFEATURE;
	   			waitMsgData2 = d2;
	   			waitFlag     = F_WAIT_UI_CHILD;
	   			mMSG_send(uiChildMsgQ, SYS_MSG_ID, SSTATE_END, DONTCARE, SYS_FOREVER);
	   			RETURN_K_WAIT_IDLE();
	   		}
	   		case SSTATE_END_ACK:	return K_IDLE;	   		
   		}
   		break;
    		
   	case TMR_MSG_ID:
   		switch(d1)
   		{
	   		case TSHUTDOWN:
	   		{
	   			SYS_kbdDisabled();
	   			
	   			SYS_breakPreset(0);
	   			waitMsgData1 = SSHUT_DOWN;
				waitFlag    = F_WAIT_UI_CHILD|F_WAIT_UI|F_WAIT_UI_PARENT;
				mMSG_send(uiChildMsgQ, SYS_MSG_ID, SSTATE_END, DONTCARE, SYS_FOREVER);
	   			RETURN_K_WAIT_IDLE();
	   		}
	   		case TRESUMEPLAY:
	   		{
	   			waitMsgData1 = SRESUMEPLAY;
				waitFlag    = F_WAIT_UI_CHILD;					
	   			mMSG_send(uiChildMsgQ, SYS_MSG_ID, SSTATE_END, DONTCARE, SYS_FOREVER);
	   			RETURN_K_WAIT_IDLE();
	   		}
	   		case THISI_DOUBLECLICK:
	   		{
	   			// Single click of HISI detected.
	   			// bobris: HiSi clips are gone (their web service no longer
	   			// exists); a double click still starts a normal recording.
	   			waitKEY_HISI = FALSE;
				return K_IDLE;	   			
	   		}
	   	}
   		break;
   	}
    
   	MSG_send(uiChildMsgQ, msgIN, SYS_FOREVER);
	return K_IDLE;
}

#pragma CODE_SECTION(SYS_SF_waitIdle, ".sram3_resident")
///
/// Function serves as the system wait idle state handle.
/// 
/// @param msgIN
///			Input message.
/// @return
///			Next state.
///
KSTATE SYS_SF_waitIdle( st_MSG * msgIN )
{
	MSG_ID      	id = msgIN->id;     
    MSG_DATA		d1 = msgIN->d1; 
    MSG_DATA		d2 = msgIN->d2;
	
	if( SYS_MSG_ID == id )
	{
		if(SSF_NULL == d1)  	 waitFlag &= ~F_WAIT_UI;	
		else if(SCSF_NULL == d1) waitFlag &= ~F_WAIT_UI_CHILD;
    	else if(SPSF_NULL == d1) waitFlag &= ~F_WAIT_UI_PARENT;
    	else
    	{
	    	if(waitFlag&F_WAIT_UI_CHILD)
	    	{ 	
	    		mMSG_send(uiChildMsgQ, SYS_MSG_ID, SSTATE_END, DONTCARE, SYS_FOREVER);
	    	}
	    	else if(waitFlag&F_WAIT_UI)
	   		{
	   			waitFlag |= F_WAIT_UI_CHILD;
	    		mMSG_send(uiMsgQ, SYS_MSG_ID, SSTATE_END, DONTCARE, SYS_FOREVER);
	    	}
	    	else if(waitFlag&F_WAIT_UI_PARENT)
	    	{
	    		waitFlag |= F_WAIT_UI|F_WAIT_UI_CHILD;
	    		mMSG_send(uiParentMsgQ, SYS_MSG_ID, SSTATE_END, DONTCARE, SYS_FOREVER);
	   		}
	    	else
	    	{	
	    		mMSG_send(uiChildMsgQ, SYS_MSG_ID, waitMsgData1, waitMsgData2, SYS_FOREVER);	    		
	    		waitMsgData1 = 0x0ffff;
	    		waitMsgData2 = DONTCARE;
	   			return K_IDLE;
	   		}
	   	}
    }
    else if( (TMR_MSG_ID == id)&&(TSYSBUSY == d1) )
    {
    	// Pass this message through to indicate system busy status.
    	MSG_send(uiChildMsgQ, msgIN, 0);
    }    
    
    return K_WAIT_IDLE;
}


#pragma CODE_SECTION(SYS_reboot, ".sram3_resident")
///
/// Function reboots the system to given mode.
/// 
/// @param mode
///			Bootup mode control, defined in bootmode.h.
///
static int _bootmode;
void SYS_reboot( int mode )
{
	int * p;
	asm(" SSBX INTM");
	_bootmode = mode;
	PMST |=  0x0008; 
	SWWSR &= ~0x0E00;
	// bobris: back to the 2.23 program wait states (XPA = 0, 14) for the
	// boot loader.
	SWWSR = (SWWSR & 0x7FC0) | 0x0038;
	asm(" nop"); 
	asm(" nop"); 
	asm(" nop");
	asm(" nop");
	
	p = (int*) 0xFFFE;
	*p++ = MW_LAUNCH;							
	*p   = _bootmode;
	GEN_reboot();		
}

#pragma CODE_SECTION(_wait2record, ".sram3_resident")
// Function prepares system to record/hisi.
static void _wait2record(int mode)
{
	ES_SOURCE es;
	
	SYS_recordActive();
	waitKEY_HISI = FALSE;
	
	// Record Logic:
	// if line present, line-in record.
	// else if radio active, FM record.
	// else mic record.

	// HiSi Logic:
	// if line present, line-in HiSi.
	// else if radio active, FM HiSi.
	// else mic HiSi.	   			
	if(SYS_isLIpresent())
	{
   		waitFlag = F_WAIT_UI_CHILD|F_WAIT_UI|F_WAIT_UI_PARENT;
   		es       = ES_LINEIN;
   	}
	else if(SYS_isRadioActive())
   	{
   		waitFlag = F_WAIT_UI_CHILD|F_WAIT_UI;
   		es       = ES_RADIO;
   	}
   	else
   	{
   		waitFlag = F_WAIT_UI_CHILD|F_WAIT_UI|F_WAIT_UI_PARENT;
   		es       = ES_MIC;
   	}
   	if( mode == 1)
   	{
   		waitMsgData1 = SSTART2RECORD;
   		AUDIO_notHisiRecording();
   	}
   	else
   	{
   		waitMsgData1 = SSTART2HISI;
   		AUDIO_hiseRecording();
   	}
	//waitMsgData1 = (mode==1)? SSTART2RECORD: SSTART2HISI;
	waitMsgData2 = es;

	mMSG_send(uiChildMsgQ, SYS_MSG_ID, SSTATE_END, DONTCARE, SYS_FOREVER);
}


#pragma CODE_SECTION(_hfDetect, ".sram1_resident")
// Function detects the hidden feature button sequence.
static void _hfDetect( st_MSG * pMsgIn)
{
	MSG_DATA	d1 = pMsgIn->d1; 
	
	switch(hfState)
	{
		default: 
		case _HF_BEGIN:
			if(KEY_DOWN == d1) 
			{
				hfState = _HF_K1DETECT;
				// Key sequence has to be completed in 5 seconds.
				TMR_create(TMR_HFKEYSEQUENCE, 250, THFKEYSEQUENCE, 0, NO_RELOAD);
				return;
			}
			break;
		case _HF_K1DETECT:
			if(KEY_REWIND == d1) 
			{
				hfState = _HF_K2DETECT;
				return;
			}
			break;
		case _HF_K2DETECT:
			if(KEY_FORWARD == d1) 
			{
				hfState = _HF_K3DETECT;
				return;
			}
			break;
		case _HF_K3DETECT:
			if(KEY_UP == d1) 
			{
				hfState = _HF_K4DETECT;
				return;
			}
			break;
		case _HF_K4DETECT:
			switch(d1)
			{
				case KEY_UP:
					pMsgIn->id = SYS_MSG_ID;
					pMsgIn->d1 = SHIDDENFEATURE;
					pMsgIn->d2 = 1;
					break;
				case KEY_DOWN:
				case KEY_REWIND:
				case KEY_FORWARD:
					break;
			}
			break;
	}
	
	hfState = _HF_BEGIN;	
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
