/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2001 Digital Innovations LLC, All rights reserved.

    Digital Innovations, LLC.
    2 North Riverside Plaza, Suite 200, 
    Chicago, IL 60606 U.S.A.

******************************************************************************/

/// @file
///
/// Keyboard module C header file.
///
/// <B>REVISION</B>
/// @li 04/08/2003 M.GAO	<br>
///     Initial creation.
///	@li 02/08/2004 M.GAO	<br>
///		Added PLAY button press message support.
///

#ifndef KEYBOARD__H
#define KEYBOARD__H

#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"
#include "../message/message.h"

/*-- SHARED DEFINITIONS -----------------------------------------------------*/

#define SWITCHBANK1 0x01    // Set this bit to read bank 1 of keyboard.
#define SWITCHBANK2 0x02    // Set this bit to read bank 2 of keyboard.
#define SWITCHBANK3 0x04    // Set this bit to read bank 3 of keyboard.

#define SWITCH_SEL1_ADDR	port1003	
#define SWITCH_SEL2_ADDR	port1004	
#define SWITCH_SEL3_ADDR	port1005	
#define UP_ADDR 			port1006	
#define DWN_ADDR			port1008	
#define PLAY_ADDR			port100a	
#define HISI_ADDR			port100b	

#define KBACK_HOLD_TIME		80
// bobris: Up/Down start fast scrolling after half the original hold time
// (40 x ~20 ms scan = ~0.8 s, was 80 = ~1.6 s). Keep a multiple of 8: the
// repeat test in KBD_main is (counter & 7) == 0.
#define KDOWN_HOLD_TIME		40
#define KUP_HOLD_TIME		40
// bobris: fast-scroll jump size doubles every KSCROLL_RAMP_TIME counts after
// the hold starts (the original ramp: 80/2 counts).
#define KSCROLL_RAMP_TIME	40
#define KSCROLL_STEP(d2)	(((d2) > KDOWN_HOLD_TIME)? (((d2) - KDOWN_HOLD_TIME) / KSCROLL_RAMP_TIME) : 0)
// bobris: largest step in the database lists: a jump of 2<<4 = 32 entries
// every ~40 ms (was 2<<6 = 128, ~3200 entries a second: too fast to follow).
#define KSCROLL_MAXSTEP		4
#define KSELECT_HOLD_TIME	80

#define KPLAY_PRESS_TIME	5
#define KPLAY_HOLD_TIME		80
#define KFORWARD_HOLD_TIME 	80
#define KREWIND_HOLD_TIME	80

#define KHISI_HOLD_TIME		80

#define KPRESET1_HOLD_TIME	80
#define KPRESET2_HOLD_TIME	80
#define KPRESET3_HOLD_TIME	80
#define KPRESET4_HOLD_TIME	80
#define KPRESET5_HOLD_TIME	80

///
/// Keyboard key IDs.
typedef enum {
	KLOCK, 		///< 0
	KUP,		///< 1
	KDOWN, 		///< 2
	KPLAY,		///< 3
	KHISI,		///< 4
	KBACK,		///< 5
	KSELECT,	///< 6	
	KPRESET1,	///< 7
	KPRESET2,	///< 8
	KPRESET3,	///< 9
	KPRESET4,	///< 10
	KPRESET5,	///< 11
	KFORWARD,	///< 12
	KREWIND,	///< 13
	KNULL		///< 14
} KEY_ID;

///
/// Key states.
typedef enum {
	RELEASED,			///< 0
	RELEASE_PENDING,	///< 1
	PRESSED,			///< 2
	PRESS_PENDING		///< 3	
} KEY_STATE;


///
/// Key status enumeration.
typedef enum {
	KEY_PRESSED 	= 0x0000,
	KEY_RELEASED	= 0x4000,
	KEY_BROKEN		= (int)0x8000
} KEY_STATUS_ID;

///
/// Raw keyboard messages.
typedef enum {
	KLOCK_DN 	= KLOCK | KEY_PRESSED,
	KLOCK_UP	= KLOCK | KEY_RELEASED,
	KLOCK_XX	= KLOCK | KEY_BROKEN,
	KUP_DN 		= KUP | KEY_PRESSED,
	KUP_UP		= KUP | KEY_RELEASED,
	KUP_XX		= KUP | KEY_BROKEN,
	KDOWN_DN	= KDOWN | KEY_PRESSED, 		
	KDOWN_UP	= KDOWN | KEY_RELEASED,
	KDOWN_XX	= KDOWN | KEY_BROKEN,
	KPLAY_DN	= KPLAY | KEY_PRESSED,		
	KPLAY_UP 	= KPLAY | KEY_RELEASED,
	KPLAY_XX	= KPLAY | KEY_BROKEN,
	KHISI_DN	= KHISI | KEY_PRESSED,		
	KHISI_UP	= KHISI | KEY_RELEASED,
	KHISI_XX	= KHISI | KEY_BROKEN,
	KBACK_DN	= KBACK | KEY_PRESSED,		
	KBACK_UP	= KBACK | KEY_RELEASED,
	KBACK_XX	= KBACK | KEY_BROKEN,
	KSELECT_DN	= KSELECT | KEY_PRESSED,	
	KSELECT_UP	= KSELECT | KEY_RELEASED,
	KSELECT_XX	= KSELECT | KEY_BROKEN,
	KPRESET1_DN	= KPRESET1 | KEY_PRESSED,	
	KPRESET1_UP	= KPRESET1 | KEY_RELEASED,
	KPRESET1_XX	= KPRESET1 | KEY_BROKEN,
	KPRESET2_DN	= KPRESET2 | KEY_PRESSED,	
	KPRESET2_UP	= KPRESET2 | KEY_RELEASED,
	KPRESET2_XX	= KPRESET2 | KEY_BROKEN,
	KPRESET3_DN	= KPRESET3 | KEY_PRESSED,	
	KPRESET3_UP	= KPRESET3 | KEY_RELEASED,
	KPRESET3_XX	= KPRESET3 | KEY_BROKEN,
	KPRESET4_DN	= KPRESET4 | KEY_PRESSED,	
	KPRESET4_UP	= KPRESET4 | KEY_RELEASED,
	KPRESET4_XX	= KPRESET4 | KEY_BROKEN,
	KPRESET5_DN	= KPRESET5 | KEY_PRESSED,	
	KPRESET5_UP	= KPRESET5 | KEY_RELEASED,
	KPRESET5_XX	= KPRESET5 | KEY_BROKEN,
	KFORWARD_DN	= KFORWARD | KEY_PRESSED,	
	KFORWARD_UP	= KFORWARD | KEY_RELEASED,
	KFORWARD_XX	= KFORWARD | KEY_BROKEN,
	KREWIND_DN	= KREWIND | KEY_PRESSED,
	KREWIND_UP	= KREWIND | KEY_RELEASED,
	KREWIND_XX	= KREWIND | KEY_BROKEN
	
} KBD_MSG;

///
/// Filtered keyboard messages.
typedef enum {
	KEY_NOKEY,
	KEY_LOCK,
	KEY_UNLOCK,
	
	KEY_DOWN,
	KEY_HDOWN,
	KEY_RDOWN,
	
	KEY_UP,
	KEY_HUP,
	KEY_RUP,
	
	KEY_PLAY,
	KEY_PPLAY,
	KEY_HPLAY,
	
	KEY_HISI,
	KEY_HHISI,
	
	KEY_BACK,
	KEY_HBACK,
	
	KEY_SELECT,
	KEY_HSELECT,
	
	KEY_PRESET0,	///< auto resume.
	KEY_PRESET1,
	KEY_PRESET2,
	KEY_PRESET3,
	KEY_PRESET4,
	KEY_PRESET5,
	KEY_HPRESET1,
	KEY_HPRESET2,
	KEY_HPRESET3,
	KEY_HPRESET4,
	KEY_HPRESET5,
	
	KEY_FORWARD,
	KEY_HFORWARD,
	KEY_RFORWARD,
	
	KEY_REWIND,
	KEY_HREWIND,
	KEY_RREWIND	
} KBD_FILTEREDMSG;

///
/// Individual key structure.
typedef struct {
		unsigned int 	counter;	///< time stamp counter;
		KEY_STATE 		state;		///< bit-mapped states.
} st_KEY;

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/
void  	KBD_init(void);
void   	KBD_main(void);
BOOL  	KBD_isKeyDown(KEY_ID);
void 	KBD_msgFilter(st_MSG *);

extern int KBD__readLockKey(void);

/*---------------------------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

#endif /* KEYBOARD__H */ 

/*****************************************************************************
           Digital Innovations, INC. Confidential Proprietary
 *****************************************************************************/

