/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides user interface parent task handle.
///
/// <B>REVISION</B>
/// @li 10/24/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/13/2004 M.GAO	<br>
///		Sets flag to indicate power up sequence completion.
/// @li 01/26/2004 M.GAO	<br>
///		Disable auto-resume if it is hisi powerup.
/// @li 02/02/2004 M.GAO	<br>
///		Disable auto-resume if battery is low.
/// @li 02/09/2004 M.GAO	<br>
///		Preserve random pattern if playback history is available.
/// @li 04/29/2004 M.GAO	<br>
///		Initialize m3u controls upon powerup.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../basicboot/bootmode.h"
#include "../system/sys_main.h"
#include "../system/sys_hardware.h"
#include "../system/sys_led.h"
#include "../system/rtc_inc.h" 
#include "../usb/usb.h"
#include "ui.h"
#include "ui_assert.h"
#include "m3u.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

#ifdef ALARM_SUPPORT
static void _alarmPowerupTest(void);
#define ALARM_TEST() _alarmPowerupTest()
#else
#define ALARM_TEST() ;
#endif

static BOOL _autoResume(void);
static void _loadCurStateCode(PARENT_STATE);
#define UI_getParentSFhdl(s)	PSFHDL_TABLE[s]

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_parent, ".saram0_3_resident")
///
/// Function serves as user interface parent task handle. Parent task is
/// responsible to handle macro level states, such as USB, playback,
/// recording, radio etc.
/// 
void UI_parent( void )
{	
    st_MSG 			msgIN;
    st_MSG			msgOUT;
    MSG_ID      	id;
    MSG_DATA		d1;
    MSG_DATA		d2;
    PARENT_STATE	p_oldstate = P_NULL;
    PARENT_STATE 	p_curstate = P_NULL;
    PSFHDL 			PSFHDL_TABLE[] = 
					{			
						UI_PSF_null,
						UI_PSF_sleep,
						UI_PSF_autosync,
						UI_PSF_play,
						UI_PSF_radio,
						UI_PSF_record,
						UI_PSF_recorddone,
						UI_PSF_hisi,
						UI_PSF_hisidone
					};
    
    uiParentMsgQ = MSG_createQ(UI_MSG_Q_LENGTH);
    
    while(1)
    {
    	mMSG_get(uiParentMsgQ, &msgIN, SYS_FOREVER);
    	
    	id = msgIN.id;     
    	d1 = msgIN.d1; 
    	d2 = msgIN.d2;
		
		if( (SYS_MSG_ID == id)&&(SPOWERUP_SEQUENCEDONE == d1) )
		{
			SYS_deleteDiskDbTask(SYS_FOREVER);
			
			#ifdef M3U_SUPPORT
			UI_m3uInit();
			#endif
			
			// System has been fully powered up, check to auto-resume
			// if USB is not plugged and it is not hisi powerup.
			if(SYS_isHisiPowerup())
			{
				SYS_powerupSequenceDone();
				mMSG_send(sysMsgQ, SYS_MSG_ID, SSTART2HISI, DONTCARE, SYS_FOREVER);
				continue;
			}
			
			if( (!USB_isCalbePlugged())&&(!SYS_isLowBattery()) )
			{
				if(FALSE == _autoResume())
				{
					SYS_autoffEnable();		
				}
			}			
			SYS_usbEnabled();
			SYS_powerupSequenceDone();
			continue;
		}
		
    	p_curstate = UI_getParentSFhdl(p_oldstate)(&msgIN);
    	while(p_curstate != p_oldstate) 
    	{
    		p_oldstate = p_curstate;
    		_loadCurStateCode(p_curstate);
    		
    		msgOUT.id = SYS_MSG_ID;
    		msgOUT.d1 = SSTATE_START;
    		// msgIN.d2 is carried over here.
    		msgOUT.d2 = msgIN.d2;

    		p_curstate = UI_getParentSFhdl(p_oldstate)(&msgOUT);
    	}
    	
    	// Report to system the following message status.
	    if( (SYS_MSG_ID == id)&&(SSTATE_END == d1) )
	    {
	    	mMSG_send(sysMsgQ, SYS_MSG_ID, SSTATE_END_ACK, DONTCARE, SYS_FOREVER);	
	    }

    	UI_stackassert(UI_PARENT);
    }
}


#pragma CODE_SECTION(_loadCurStateCode, ".sram3_resident")
// Function checks to load current state code into RAM.
static void _loadCurStateCode( PARENT_STATE p_state )
{
	switch( p_state ) 
	{
	case P_AUTOSYNC:
		GEN_load(SYNC_CODE);
		GEN_load(SYNC_CONST);
		GEN_reinit(SYNC_OBJ);
		break;	
	case P_PLAY:
		GEN_load(PLAY_CODE);
		GEN_load(DECODER_CODE);
		break;
	case P_RADIO:
		GEN_load(RADIO_CODE);
		GEN_load(TUNER_CODE);
		break;
	case P_SLEEP:
		GEN_load(SLEEP_CODE);
		break;
	case P_RECORD:
		GEN_load(RECORD_CODE);
		GEN_load(ENCODERINIT_CODE);
		GEN_load(ENCODER_CODE);		
		GEN_reinit(ENCODER_OBJ);
		break;
	case P_RECORDDONE:
		GEN_load(RECORDDONE_CODE);
		break;
	case P_HISI:
		GEN_load(HISI_CODE);
		GEN_load(ENCODERINIT_CODE);
		GEN_load(ENCODER_CODE);
		GEN_reinit(ENCODER_OBJ);
		break;
	case P_HISIDONE:
		GEN_load(HISIDONE_CODE);
		break;
	}	
}

#pragma CODE_SECTION(_autoResume, ".sram0_resident")
// Function checks to auto-resume.
static BOOL _autoResume(void)
{
	ALARM_TEST();
	
	if( (!SYS_isBkpkSwapPending())&&(!SYS_isBkpkNewPair())&&(SYS_isNormalPowerup()) ) 
	{ 
		SYS_notUseSavedRandomPattern();
		
		if(TRUE == UI_isPresetValid(0))
		{
			if( PRESET_RADIO == UI_presetType(0) )
			{
				if(SYS_isHDDpresent())	HDD_setPowerMode( HDD_POWEROFF, 0 );
			}
			else
			{
				SYS_useSavedRandomPattern();
			}
			mMSG_send(sysMsgQ, KBD_MSG_ID, KEY_PRESET0, DONTCARE, SYS_FOREVER);
			return TRUE;
		}
	}
	else 
	{	
		SYS_breakPreset(0);
		SYS_setParams(PRESET_CTL, &nandSysParam.preset);
	}	
	
	if(SYS_isHDDpresent())	HDD_setPowerMode( HDD_POWEROFF, 0 );

	return FALSE;
}	

#ifdef ALARM_SUPPORT
#pragma CODE_SECTION(_alarmPowerupTest, ".sram0_resident")
// Alarm power up test code, shall be removed once alarm code
// is fully implemented.
static void _alarmPowerupTest(void)
{
  	st_TIME  t;
   	st_ALARM alm;
   	USHORT   cur;

   	RTC_readTime(&t);
   	
   	alm.Weekday = t.Weekday;
   	alm.Day     = t.Day;
	alm.Hour    = t.Hour;
   	cur = RTC_BCD2INT(MINUTE, t.Minute);
   	
   	if(cur < 56)
   	{	   	
	   	alm.Minute  = RTC_INT2BCD(cur + 2);
	}
	else
	{
		t.Minute = RTC_INT2BCD(0);
		RTC_setTime(&t);
		alm.Minute = RTC_INT2BCD(2);
	}
	
	RTC_setAlarm(&alm);    	
	
   	if( KBD_isKeyDown(KREWIND) == FALSE )
   	{
   		mMSG_send(sysMsgQ, KBD_MSG_ID, KEY_HPLAY, DONTCARE, 0);
   	}
}    
#endif


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
