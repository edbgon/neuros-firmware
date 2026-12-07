/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides parent null state handle.
///
/// <B>REVISION</B>
/// @li 10/27/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/26/2004 M.GAO	<br>
///		Do not respond PLAY button in diagnosis mode.
/// @li 02/13/2004 M.GAO	<br>
///		LinkIt style MyFi hidden feature support.
/// @li 03/08/2004 M.GAO	<br>
///		Check to reserialize Neuros and do battery calibration.
/// @li 04/29/2004 M.GAO	<br>
///		Shut down GUI before passing to system level shutdown support.
/// @li 06/09/2004 M.GAO	<br>
///		Set battery calibration flag to prevent low battery shutdown when in 
///		calibration mode.
/// @li 07/22/2004 M.GAO	<br>
///		Force-off message support.
///
/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "ui.h"
#include "../system/sys_main.h"
#include "../system/sys_hiddenfeature.h"
#include "../keyboard/keyboard.h"
#include "../generic/eeprom.h"
#include "../battery/battery.h"
#include "../system/sys_led.h"
#include "m3u.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
static void _batCalibrate(void);

/*-- STATIC DATA ------------------------------------------------------------*/
		
/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_PSF_null, ".sram3_resident")
///
/// Function serves as the parent null state handle.
/// 
/// @param msgIN
///			Input message.
/// @return
///			Next state.
///
PARENT_STATE UI_PSF_null( st_MSG * msgIN )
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
			case SDIAGNOSIS:
    		case SENDOFMENU:
			{
				mMSG_send(uiMsgQ, SYS_MSG_ID, SBROWSE, DONTCARE, SYS_FOREVER);
				break;
			}
    		case SSTATE_END:
	    	{
	    		mMSG_send(sysMsgQ, SYS_MSG_ID, SPSF_NULL, DONTCARE, SYS_FOREVER);
	    		break;
	    	}
    		case SUSB_PLUG:
	    	{
				// GUI level clean up before switching to USB mode.
	    		#ifdef M3U_SUPPORT
	    		UI_m3uClose(0);
	    		#endif
	    		
				SYS_createDiskDbTask(DDT_2SYNC);				
				// Ready the disk.
				SYS_deleteDiskDbTask(SYS_FOREVER);
	    	  	return P_AUTOSYNC;
	    	}
    		case SSHUT_DOWN:
	    	{
	    		// GUI level clean up before shutting down.
	    		#ifdef M3U_SUPPORT
	    		UI_m3uClose(0);
	    		#endif
	    		
				UI_msgbxCreate(MSGBX_SHUTDOWN);
				SYS_deleteDiskDbTask(SYS_FOREVER);
				SYS_createDiskDbTask(DDT_SHUTDOWN);
	    		break;
	    	}
    		case SSTARTRADIO: 	return P_RADIO;
    		case SSTART2PLAY: 	return P_PLAY;
    		case SSTART2RECORD: 
    		case SSTART2HISI:	
    		{
    			// Ready the disk.
				SYS_deleteDiskDbTask(SYS_FOREVER);
    			return((SSTART2RECORD == d1)? P_RECORD:P_HISI);
    		}
    		case SMSGBOX_EXIT:
    		{
    			if(MENU_curMsgbx() == MSGBX_SHUTDOWN)
    			{
    				if(FALSE == SYS_deleteDiskDbTask(0))
    				{
    					UI_msgbxCreate(MSGBX_SHUTDOWN);
    				}
    				else return P_SLEEP;
    			}
    			break;
    		}
    		case SGO2PRESET:
    		{
    			if(UI_presetType(d2) == PRESET_RADIO)
	    		{
	    			sysParam.station = UI_presetStation(d2);
	    			return P_RADIO;
	    		}
	    		else 
	    		{
    				SYS_deleteDiskDbTask(SYS_FOREVER);
    				return P_PLAY;
    			}
    		}
    		case SHIDDENFEATURE:
    		{
    			if(1 == d2)
	    		{
	    			SYS_serialNumber(SN_FILEREAD, NULL);
	    			SYS_onOffLEDs(HISI_LED, LED_ON);
	    			SYS_HF_batCaliEnable();
	    			BAT_caliEnable();
	    		}
    			break;
    		}
    		case SFORCEOFF: return P_SLEEP;
    	}
    	break;
    	
    case KBD_MSG_ID:
    	switch(d1)
    	{
    		case KEY_PLAY:
	    	{
	    		// Prepare for playback, properly shut down any msgbox, xim, ready
	    		// the data etc.
				if(!SYS_isDiagnosisMode())
				{
					if(KBD_isKeyDown(KFORWARD))
					{
						mMSG_send(sysMsgQ, SYS_MSG_ID, SSTART2PLAY, 0xA5A5, SYS_FOREVER);
					}					
					else mMSG_send(sysMsgQ, SYS_MSG_ID, SSTART2PLAY, DONTCARE, SYS_FOREVER);
				}
				break;
	    	}
    		case KEY_HBACK:
    		{
    			if(SYS_HF_batCalibration())	_batCalibrate();
    			break;    		
    		}
    		case KEY_HHISI:
    		{
    			if(SYS_HF_batCalibration())
    			{
	    			BAT_calibrate();
	    			SYS_HF_batCaliDisable();
	    			BAT_caliDisable();
	    			SYS_onOffLEDs(HISI_LED, LED_OFF);		
	    		}
    			break;
    		}    		
    	}
    	break;
    	
    case TMR_MSG_ID:
    	break;
    }
    
    return P_NULL;
}


#pragma CODE_SECTION(_batCalibrate, ".sram3_resident")
// Function calibrate the battery monitor as part MFT.
static void _batCalibrate(void)
{
	unsigned short  FallTime;
	int 			i;

	FallTime = (UINT16)(((UINT32)BAT_deltaAvg()/1000L)>>4);
	
	if (BatteryData.Flags & BAT_CAL3V)
	{
		// turn on LED for 3.0V calibration
		SYS_onOffLEDs(HISI_LED, LED_ON);
		i = BAT_3_DISCHARGE_MSB;		// really 2.5V now
	}
	else
	{
		// turn off LED for 2.5V calibration	
		SYS_onOffLEDs(HISI_LED, LED_OFF);		
		i = BAT_2_DISCHARGE_MSB;
	};
	BatteryData.Flags ^= BAT_CAL3V;	
	GEN_eepromWrite(i, 2, (int *)&FallTime);
}



/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
