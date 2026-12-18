/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides keyboard scanning functions.
///
/// <B>REVISION</B>
/// @li 09/24/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/29/2004 M.GAO	<br>
///		Added hidden feature support.
///	@li 02/08/2004 M.GAO	<br>
///		Added PLAY button press message support.
/// @li 02/12/2004 M.GAO	<br>
///		Sleep timer hidden feature support.
/// @li 07/23/2004 M.GAO	<br>
///		Run battery monitor as soon as possible upon system startup.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../message/message.h"
#include "../generic/generic.h"
#include "../system/sys_cpld.h"
#include "../system/sys_main.h"
#include "../system/sys_assert.h"
#include "../system/sys_hiddenfeature.h"
#include "../usb/usb.h"
#include "../timer/timer.h"
#include "keyboard.h"
#include "keyboard_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
///
/// Define to do skip keyboard filter.
/// NOTE: Current all key messages are filtered, in case this is not the case
///	   		in the future, this definition needs to be enabled, and it is up
///			to the application to do filter respectively.
//#define _SKIP_KBD_FILTER

#ifdef _SKIP_KBD_FILTER
#define mKBDMSG_send(q, msg) MSG_send(q, msg, 0)
#else
#define mKBDMSG_send(q, msg){KBD_msgFilter(msg);if( KEY_NOKEY != ((msg)->d1) ) MSG_send(q, msg, 0);}
#endif

#define SWITCH_SEL1_ADDR	port1003	
#define SWITCH_SEL2_ADDR	port1004	
#define SWITCH_SEL3_ADDR	port1005	
#define UP_ADDR 			port1006	
#define DWN_ADDR			port1008	
#define PLAY_ADDR			port100a	
#define HISI_ADDR			port100b	

static int readKeys(void);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(KBD_main, ".kbd_code")
///
/// Function serves as the keyboard scan handle.
/// 
void KBD_main( void )
{	
	KEY_STATE	lockState = RELEASED;
	int			light = 0, lightCount = 0;	// bobris: Lock Switch = Backlight
	st_KEY * 	pK;
	int			curKey = -1;
	KEY_ID		actKey = KNULL;
	KEY_ID		k;
	st_MSG		msg;
	st_KEY 		keys[13];
	int 		battery = 0;
	
    // Initialize keyboard.
    KBD_init();
	GEN_zeroOut((UINT16*)&keys[0], sizeof(keys));	// bobris: was 14 entries, one past the end
	msg.id = KBD_MSG_ID;

	while(1)
	{
		// Battery monitor runs off a 50ms timer.
		battery ^= 1;
		if(battery) BAT_main();	
		
		TSK_sleep(4);
		SYS_swWdtTick();
		// If dog has slept longer than 4 minutes, system is timed out.
		if(SYS_isWatchDogSlept(12000)) SYS_die(SYS_WDSLEPT);
		
		TMR_main();
		
		if(SYS_isUsbEnabled()) USB_cableDetect();
		if(!SYS_isKbdEnabled()) continue;
		
		// Wait till PLAY/HiSi is released on power up.
		if(curKey == -1)
		{
			if( readKeys()&((1<<KPLAY)|(1<<KHISI)) ) continue;
			else curKey = 0;
		}
		
		curKey = readKeys();		
		// bobris: Lock Switch = Backlight: the switch never locks; its lock
		// position (steady for two scans) holds the backlight on.
		{
			int lit = SYS_isLockSwitchLight() && (curKey & (1<<KLOCK));
			if(lit == light) lightCount = 0;
			else if((++lightCount >= 2) && 
					mMSG_send(sysMsgQ, SYS_MSG_ID, SLOCKLIGHT, lit, 0))
			{
				light = lit;
				lightCount = 0;
			}
		}
		// bobris: with the lock switch disabled in Settings it always reads
		// as released (a locked state still pending is released below).
		if( (curKey & (1<<KLOCK)) && !SYS_isLockSwitchIgnored() )
		{
			if( RELEASED == lockState )	lockState = PRESS_PENDING;
			
			else if( PRESS_PENDING == lockState )
			{
				lockState = PRESSED;
				msg.d1 = KLOCK_DN;
				msg.d2 = 0;
				mKBDMSG_send(sysMsgQ, &msg);
			}
		}
		else
		{
			if( PRESSED == lockState ) lockState = RELEASE_PENDING;

			else if( RELEASE_PENDING == lockState )
			{
				lockState = RELEASED;
				msg.d1 = KLOCK_UP;
				msg.d2 = 0;
				mKBDMSG_send(sysMsgQ, &msg);
			}
		}		
		
		if( RELEASED == lockState )
		{
			pK = &keys[KUP-1];
			
			for( k = KUP; k < KNULL; k++ )
			{
				if( curKey & (1<<k) )
				{
					if( RELEASED == pK->state )	pK->state = PRESS_PENDING;

					else if( PRESS_PENDING == pK->state )
					{
						pK->state = PRESSED;
						
						pK->counter = 0;
					}
					
					if( PRESSED == pK->state )
					{
						// Sending out message every 25ms.
						msg.d1 = k | KEY_PRESSED;
						msg.d2 = pK->counter;
						mKBDMSG_send(sysMsgQ, &msg);
						
						pK->counter++; 
						
						if( actKey != k )
						{
							if( KNULL != actKey )keys[actKey-1].state = RELEASE_PENDING;
							actKey = k;
							
							break;
						}
					}					
				}
				else
				{
					if( PRESSED == pK->state )	pK->state = RELEASE_PENDING;
					
					else if( RELEASE_PENDING == pK->state )
					{
						pK->state = RELEASED;
						
						msg.d1 = k | KEY_RELEASED;
						msg.d2 = pK->counter;
						mKBDMSG_send(sysMsgQ, &msg);						
						
						if( actKey == k ) actKey = KNULL;
					}
				}						
				
				pK++;
			} // End of FOR loop.
			
		} // End of if( RELEASED == lockState )
		
		KBD_stackassert(KBD_MAIN);
	}    
}


//#pragma CODE_SECTION(KBD_isKeyDown, ".kbd_code")
#pragma CODE_SECTION(KBD_isKeyDown, ".sram0_resident")
///
/// This function tells if the specified key has been pressed down. 
///
/// @param id
///			key ID.
/// @return
///			TRUE if key is pressed down, otherwise FALSE.
///
BOOL KBD_isKeyDown( KEY_ID id )
{
	return( (readKeys()&(1<<id))? TRUE : FALSE);
}


#pragma CODE_SECTION(_kbdRepeat, ".sram3_resident")
// bobris: Up/Down repeat interval shortens the longer the key is held:
// every 8 counts (~160 ms) for the first 40 counts of repeating, then every
// 4, then every 2 (counts are ~20 ms). The hold times stay multiples of 8.
static BOOL _kbdRepeat(MSG_DATA d2, MSG_DATA hold)
{
	MSG_DATA t;
	if(d2 <= hold) return FALSE;
	t = d2 - hold;
	if(t < 40) return (BOOL)(0 == (t & 7));
	if(t < 80) return (BOOL)(0 == (t & 3));
	return (BOOL)(0 == (t & 1));
}

//#pragma CODE_SECTION(KBD_msgFilter, ".kbd_code")
#pragma CODE_SECTION(KBD_msgFilter, ".sram3_resident")
///
/// Function serves as the default keyboard message filter.
///
/// @param msg
///			keyboard message.
///
void KBD_msgFilter( st_MSG * msg )
{
	MSG_ID      	id 		= msg->id;     
    MSG_DATA		d1 		= msg->d1; 
    MSG_DATA		dout 	= KEY_NOKEY;
    MSG_DATA		d2 		= msg->d2;
    
	if(id != KBD_MSG_ID) return;
	switch(d1)
	{
		case KLOCK_DN:
			dout = KEY_LOCK;
			if(KBD_isKeyDown(KDOWN)) 		
			{
				SYS_HF_batteryEnable();
			}
			else if(KBD_isKeyDown(KUP))	 	
			{
				sysParam.sleepCount = sysParam.sleepTimer;
				mMSG_send(sysMsgQ, SYS_MSG_ID, SRTC_UPDT, DONTCARE, SYS_FOREVER);
				SYS_HF_sleepTimerEnable(); 			
			}
			break;

		case KLOCK_UP:
			dout = KEY_UNLOCK;
			if(KBD_isKeyDown(KDOWN)) 
			{
				SYS_HF_batteryDisable();
				SYS_HF_sleepTimerDisable();
				mMSG_send(sysMsgQ, SYS_MSG_ID, SRTC_UPDT, DONTCARE, SYS_FOREVER);
			}
			break;
			
		case KUP_DN:
			if(d2 == KUP_HOLD_TIME) 		dout = KEY_HUP;
			else if(_kbdRepeat(d2, KUP_HOLD_TIME))	dout = KEY_RUP;
			break;
			
		case KUP_UP:
			if(d2 < KUP_HOLD_TIME) 			dout = KEY_UP;
			break;
			
		case KDOWN_DN:
			if(d2 == KDOWN_HOLD_TIME) 		dout = KEY_HDOWN;
			else if(_kbdRepeat(d2, KDOWN_HOLD_TIME))	dout = KEY_RDOWN;
			break;
			
		case KDOWN_UP:
			if(d2 < KDOWN_HOLD_TIME) 		dout = KEY_DOWN;
			break;
			
		case KPLAY_DN:
			if(d2 == KPLAY_PRESS_TIME)		dout = KEY_PPLAY;
			if(d2 == KPLAY_HOLD_TIME) 		dout = KEY_HPLAY;
			break;
			
		case KPLAY_UP:
			if(d2 < KPLAY_HOLD_TIME) 		dout = KEY_PLAY;
			break;
			
		case KHISI_DN:
			if(d2 == KHISI_HOLD_TIME) 		dout = KEY_HHISI;
			break;
			
		case KHISI_UP:
			if(d2 < KHISI_HOLD_TIME) 		dout = KEY_HISI;
			break;
			
		case KBACK_DN:
			if(d2 == KBACK_HOLD_TIME) 		dout = KEY_HBACK;
			break;
			
		case KBACK_UP:
			if(d2 < KBACK_HOLD_TIME) 		dout = KEY_BACK;
			break;
			
		case KSELECT_DN:
			if(d2 == KSELECT_HOLD_TIME) 	dout = KEY_HSELECT;
			break;
		
		case KSELECT_UP:
			if(d2 < KSELECT_HOLD_TIME) 		dout = KEY_SELECT;
			break;
		
		case KPRESET1_DN:
			if(d2 == KPRESET1_HOLD_TIME) 	dout = KEY_HPRESET1;
			break;
			
		case KPRESET1_UP:
			if(d2 < KPRESET1_HOLD_TIME) 	dout = KEY_PRESET1;
			break;
			
		case KPRESET2_DN:
			if(d2 == KPRESET2_HOLD_TIME) 	dout = KEY_HPRESET2;
			break;
			
		case KPRESET2_UP:
			if(d2 < KPRESET2_HOLD_TIME) 	dout = KEY_PRESET2;
			break;

		case KPRESET3_DN:
			if(d2 == KPRESET3_HOLD_TIME) 	dout = KEY_HPRESET3;
			break;
			
		case KPRESET3_UP:
			if(d2 < KPRESET3_HOLD_TIME) 	dout = KEY_PRESET3;
			break;

		case KPRESET4_DN:
			if(d2 == KPRESET4_HOLD_TIME) 	dout = KEY_HPRESET4;
			break;
			
		case KPRESET4_UP:
			if(d2 < KPRESET4_HOLD_TIME) 	dout = KEY_PRESET4;
			break;

		case KPRESET5_DN:
			if(d2 == KPRESET5_HOLD_TIME) 	dout = KEY_HPRESET5;
			break;
			
		case KPRESET5_UP:
			if(d2 < KPRESET5_HOLD_TIME) 	dout = KEY_PRESET5;
			break;

		case KFORWARD_DN:
			if(d2 == KFORWARD_HOLD_TIME) 	dout = KEY_HFORWARD;
			else if( (d2>KFORWARD_HOLD_TIME)&&((d2&0x07)==0) )		
											dout = KEY_RFORWARD;
			break;
			
		case KFORWARD_UP:
			if(d2 < KFORWARD_HOLD_TIME) 	dout = KEY_FORWARD;
			break;

		case KREWIND_DN:
			if(d2 == KREWIND_HOLD_TIME) 	dout = KEY_HREWIND;
			else if( (d2>KREWIND_HOLD_TIME)&&((d2&0x07)==0) )		
											dout = KEY_RREWIND;
			break;
			
		case KREWIND_UP:
			if(d2 < KREWIND_HOLD_TIME) 		dout = KEY_REWIND;
			break;
	}
	msg->d1 = dout;
}

//----------------------------------------------------------------------------
#pragma CODE_SECTION(readKeys, ".kbd_code")
// Function returns bit-map key registers.
static int readKeys( void )
{
	int keyRegister = 0;
	
	keyRegister = KBD__readLockKey() |
					(((UP_ADDR&0x01)^0x01)   << KUP) |
					(((DWN_ADDR&0x01)^0x01)  << KDOWN) |
					(((PLAY_ADDR&0x01)^0x01) << KPLAY)|
					(((HISI_ADDR&0x01)^0x01) << KHISI);
	
	GPIOSR = GPIOSR & ~SWITCHBANK1;
	keyRegister |= ((((SWITCH_SEL1_ADDR&0x01)^0x01) << KBACK) |
					(((SWITCH_SEL2_ADDR&0x01)^0x01) << KREWIND) |
					(((SWITCH_SEL3_ADDR&0x01)^0x01) << KFORWARD));
	GPIOSR = GPIOSR | SWITCHBANK1;		

	GPIOSR = GPIOSR & ~SWITCHBANK2;
	keyRegister |= ((((SWITCH_SEL1_ADDR&0x01)^0x01) << KSELECT) |
					(((SWITCH_SEL2_ADDR&0x01)^0x01) << KPRESET1) |
					(((SWITCH_SEL3_ADDR&0x01)^0x01) << KPRESET2));
	GPIOSR = GPIOSR | SWITCHBANK2;		

	GPIOSR = GPIOSR & ~SWITCHBANK3;
	keyRegister |= ((((SWITCH_SEL1_ADDR&0x01)^0x01) << KPRESET3) |
					(((SWITCH_SEL2_ADDR&0x01)^0x01) << KPRESET4) |
					(((SWITCH_SEL3_ADDR&0x01)^0x01) << KPRESET5));
	GPIOSR = GPIOSR | SWITCHBANK3;		
	
	return keyRegister;
}
 
/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
