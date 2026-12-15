/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// Timer module C header file.
///
/// <B>REVISION</B>
/// @li 10/27/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/26/2004 M.GAO	<br>
///		Added MYFISHUTDOWN timer definition.
/// @li 02/01/2004 M.GAO	<br>
///		Added Low battery auto off timer.
/// @li 03/05/2004 M.GAO	<br>
///		Added HDD power off timer.
///

#ifndef TIMER__H
#define TIMER__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"
#include "../message/message.h"

/*-- SHARED DEFINITIONS -----------------------------------------------------*/
// Maximum number of timers that can be allocated at the same time.
#define TMR_MAXNUM	(5) 

/* Timer flag bit definitions. */							
#define AUTO_RELOAD	(0x01)	/* Timer will be auto reloaded. */
#define NO_RELOAD	(0x00)	/* Timer will be one-shot. */


typedef UINT16 TMR_REGIST;

///
/// Timer registration ID definition 
typedef enum 
{	
	TMR_NULL 			= 0,	///< Timer not available.
	TMR_AUTOSYNC		= 1,	///< To drive autosync display.
	TMR_ZEROTRAFFIC		= 2,	///< To determine zero traffic.
	TMR_SETBUSY			= 3,	///< One shot timer to set system busy.
	TMR_SYSBUSY			= 4,	///< Repeat system busy signal.
	TMR_SYSNOTBUSY		= 5,	///< One-shot timer to clear busy signal.
	TMR_AUTOSCAN		= 6,	///< Autoscan.
	TMR_MSGBOXCANCEL	= 7,	///< Cancel message box.
	TMR_RESUMEPLAY		= 8,	///< Resume active play window.
	TMR_AUTOFF			= 9,	///< Auto off timer.
	TMR_LOWBAT_AUTOFF	= 10,	///< Low battery auto off timer.
	TMR_VOLUMEWINDOW	= 11,	///< Volume window timeout timer.
	TMR_FRWD_DOUBLECLICK = 12,	///< Forward/Rewind button double click timer.
	TMR_TUNERSEEK		= 13,	///< Tuner channel seek timer.
	TMR_HISI_DOUBLE_CLICK = 14,	///< Detect HiSi double click.
	TMR_RECORDER		= 15,	///< Drive recorder animation.
	TMR_RECORDER_VU		= 16,	///< Drive recorder level meter.
	TMR_RECORDDONE		= 17,	///< Recording done auto time out timer.
	TMR_HISI			= 18,	///< Drive HiSi animation.
	TMR_HISIDONE		= 19,	///< HiSi done auto time out timer.
	TMR_MYFICHANNELWINDOW = 20, ///< Myfi channel monitor timer.
	TMR_MYFISHUTDOWN	= 21,	///< MyFi shutdown timer.
	TMR_BACKLIGHT		= 22,	///< Backlight auto-off timer.
	TMR_HDDPOWEROFF		= 23,	///< HDD power off timer.
	TMR_HFKEYSEQUENCE	= 24,	///< Hidden feature key sequence timer.
	TMR_TXTSCROLL		= 25,	///< Text scroll timer.
	TMR_GTUNER			= 26	///< bobris: guitar tuner looks.
	
} TMR_ID;

///
/// Timer control data structure definition.
typedef struct 
{
	UINT32		Counter;
	UINT32		TimerCnst;
	UINT16		MsgD1;
	UINT16		MsgD2;
	UINT16		Flag;	
} st_TMRCTL;

///
/// Timer structure definition.
typedef struct 
{
	TMR_REGIST 	Regist[TMR_MAXNUM];
	st_TMRCTL  	Control[TMR_MAXNUM];
} st_TMR;


/*-- GLOBAL DATA OBJECT REFERENCE -------------------------------------------*/
extern st_TMR Timer;

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/
BOOL 		TMR_create(TMR_ID, UINT32, UINT16, UINT16, UINT16);                          
void 		TMR_delete(TMR_ID);
void 		TMR_reset(TMR_ID);
void 		TMR_init(void);
BOOL 		TMR_isActive(TMR_ID);
void 		TMR_main(void);	

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* TIMER__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
