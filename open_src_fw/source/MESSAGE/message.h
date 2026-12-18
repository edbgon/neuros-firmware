/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// Message module C header file.
///
/// <B>REVISION</B>
/// @li 09/26/2003 M.GAO	<br>
///     Initial creation.
/// @li 03/05/2004 M.GAO	<br>
///		Added HDD power off timer message.
///

#ifndef MESSAGE__H
#define MESSAGE__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"

/*-- SHARED DEFINITIONS -----------------------------------------------------*/
#define MSG_ID				UINT16
#define MSG_DATA  			int
#define MSGQ_HDL			int

#define MSG_ISSERED			(0x8000) // is MSG serialized?
#define MSG_SERMASK			(0x7F00) // serialization ID.
#define MSG_DEFMASK			(0x00ff)

#define SYS_MSG_Q_LENGTH	(16)
#define UI_MSG_Q_LENGTH		(16)
#define LCD_MSG_Q_LENGTH	(32)

#define MSGQ_MAX_HDL		(8)
#define MSGQ_INVALID_HDL	(-1)

#define INVALID_MSG_ID	(0)
#define KBD_MSG_ID		(0x001)
#define LCD_MSG_ID		(0x002)
#define SYS_MSG_ID		(0x003)
#define TMR_MSG_ID		(0x004)

#define DONTCARE		(0xffff)

///
/// System message definition.
typedef enum 
{
	SSHUT_DOWN,			///< 0
	SUSB_PLUG,			///< 1
	SUSB_UNPLUG,		///< 2
	SUSB_START,			///< 3
	SUSB_STOP,			///< 4
	SSTATE_START,		///< 5
	SSTATE_END,			///< 6
	SMENUBROWSE,		///< 7 specific menu browse request.
	SDBBROWSE,			///< 8 specific DB menu browse request.
	SBROWSE,			///< 9 generic UI browse request.
	SENDOFMENU,			///< 10
	SMSGBOX_CREATE,		///< 11
	SMSGBOX_EXIT,		///< 12
	SCSF_NULL,			///< 13 child UI is idle.
	SSF_NULL,			///< 14 UI is idle.
	SPSF_NULL,			///< 15 parent UI is idle.
	SCREATETASK,		///< 16
	SXIM_CREATE,		///< 17
	SXIM_EXIT,			///< 18
	SSTATE_END_ACK,		///< 19
	SSTART2PLAY,		///< 20	setup play to start.
	SSTOPPLAY,			///< 21 stop play completely.
	SRESUMEPLAY,		///< 22 resume play window.
	SAUDIOCTL,			///< 23 audio interface control
	SAUDIOTIME_UPDT,	///< 24 audio time update.
	SENDOFMUSIC,		///< 25 end of track playback.
	SCURRENTAUDIOFILE,	///< 26 
	SNEXTAUDIOFILE,		///< 27
	SVOLWIN_CREATE,		///< 28 create volume window. 
	SSTARTRADIO,		///< 29 bring up FM radio.
	SSTART2RECORD,		///< 30 start to record.
	SSTART2HISI,		///< 31 start to HiSi record.
	SMEMBAR_UPDT,		///< 32 update memory bar.
	SPOWERUP,			///< 33 system power up.
	SDISKDBREADY,		///< 34 disk/DB system is ready.
	SPOWER_LOW,			///< 35 power low.
	SPOWER_PLUG,		///< 36 power plugged.
	SPOWER_UNPLUG,		///< 37 power unplugged.
	SSHUFFLECHANGED,	///< 38 shuffle mode changed.
	SREPEATCHANGED,		///< 39 repeat mode changed.
	SMIFIMODECHANGED,	///< 40 MyFi mode changed.
	SMIFIQUALITYCHANGED,///< 41 MyFi mode changed.
	SMEDIAFULL,			///< 42
	SPRESET,			///< 43 preset current audio.
	SGO2PRESET,			///< 44 bring up preset audio/radio.
	SRTC_UPDT,			///< 45 real time clock time update.
	SMYMIXCHANGED,		///< 46 Mymix contents changed.
	SMYFICHANNELWIN_CREATE, ///<47 Create myfi channel window.
	SMYFICHANNELCHANGED,///< 48 Myfi channel has been changed.
	SBATLEVEL_UPDT,		///< 49 update battery level display.
	SBATLOW_SHUTDOWN,	///< 50 auto shut down when power is low.
	SPOWERUP_SEQUENCEDONE,///< 51 Power up sequence completion notice.
	SHIDDENFEATURE,		///< 52 system hidden feature.
	SPLAYQCHANGED,		///< 53 play queue contents changed.
	SFORCEOFF,			///< 54 force system to turn off.
	SINITSTATUSBAR,		///< 55 initialize the status bar.
	
	SDIAGNOSIS,			///< 999 bring up diagnosis menu.
	SGAPLESSNEXT,		///< bobris: Ogg demux asks for the gapless successor.
	SGAPLESSTRACK,		///< bobris: decoder has switched to the next track gaplessly.
	SLOCKLIGHT,			///< bobris: lock switch moved, Lock Switch = Backlight (d2: 1 = lock position).
	xxxxxxxxxxx
} SYS_MSG;

///
/// LCD message definition.
typedef enum 
{
	LUPDATE				///< 0
} LCD_MSG;


///
/// Timer message definition.
typedef enum
{
	TSYNCDISPLAY  		= 1,
	TZEROTRAFFIC		= 2,
	TSETBUSY			= 3,			
	TSYSBUSY			= 4,
	TSYSNOTBUSY			= 5,
	TAUTOSCAN			= 6,
	TMSGBOX_CANCEL		= 7,
	TRESUMEPLAY			= 8,
	TSHUTDOWN			= 9,
	TVOLUMEWINDOW		= 10,
	TFRWD_DOUBLECLICK   = 11,
	TTUNERSEEK			= 12,
	THISI_DOUBLECLICK	= 13,
	TRECANIMATION		= 14,
	TRECVUMETER			= 15,
	TRECORDDONE			= 16,
	THISIANIMATION		= 17,
	THISIDONE			= 18,
	TMYFICHANNELWINDOW  = 19,
	TMYFISHUTDOWN		= 20,
	TBACKLIGHTOFF		= 21,
	THDDPOWEROFF		= 22,
	THFKEYSEQUENCE		= 23,
	TTXTSCROLL			= 24,
	TGTUNER				= 25	///< bobris: guitar tuner look.
	
} TIMER_MSG;

///
/// Message structure. 
typedef struct
{
    ///
    /// id is a bit mapped, 	bit15: 		serialized message flag,
    ///						 	bit14-8: 	message serialization ID,
    ///							bit7-0: 	message definition.
    MSG_ID      id;     
    MSG_DATA	d1; ///< 16bit message data1.
    MSG_DATA	d2; ///< 16bit message date2.
    
} st_MSG, *pMSG;


#define mMSG_get(q, m, t)  				MSG_get(q, m, SYS_FOREVER)
//#define mMSG_send(q, mID, mD1, mD2, t) { st_MSG m; 				\
//										 m.id = mID; 			\
//										 m.d1 = mD1; 			\
//										 m.d2 = mD2;			\
//										 MSG_send(q, &m, SYS_FOREVER);}										
#define mMSG_send(q, mID, mD1, mD2, t) MSG_send2(q, mID, mD1, mD2, t)

/*-- GLOBAL DATA OBJECT REFERENCE -------------------------------------------*/
extern MSGQ_HDL		sysMsgQ;
extern MSGQ_HDL		uiChildMsgQ;
extern MSGQ_HDL		uiMsgQ;
extern MSGQ_HDL		uiParentMsgQ;
extern MSGQ_HDL		lcdMsgQ;

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/
MSGQ_HDL MSG_createQ(int);
BOOL MSG_send(MSGQ_HDL, st_MSG*, USHORT);
void MSG_get(MSGQ_HDL, st_MSG*, USHORT);
unsigned short MSG_getSerialID(void);

BOOL MSG_send2(MSGQ_HDL, MSG_ID, MSG_DATA, MSG_DATA, USHORT);
/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* MESSAGE__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

