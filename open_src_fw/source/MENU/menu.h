/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// Menu module C header file.
///
/// <B>REVISION</B>
/// @li 10/27/2003 M.GAO	<br>
///     Initial creation.
/// @li 02/13/2004 M.GAO	<br>
///		Added linkIt template definition.
/// @li 02/18/2004 M.GAO	<br>
///		Added test jump mode menu action ID definitions.
/// @li 03/29/2004 M.GAO	<br>
///		Added DJ support.
/// @li 05/14/2004 M.GAO	<br>
/// 	Text scrolling support.
///
#ifndef MENU__H
#define MENU__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"
#include "../lcd/lcd.h"
#include "tmplt.h"

/*-- SHARED DEFINITIONS -----------------------------------------------------*/

///
/// Define to enable/disable all menu code.
#define _MENU_ENABLE

#define MENU_MAXMENU 			2
#define MENU_MAXITEMPERSCREEN 	6
#define MENU_MAXBLINK			1
#define MENU_MAXSBAR			1
#define MENU_MAXVBAR			6
#define MENU_MAXSETUPDATANUM 	18

#define SB_MINLENGTH		3		/* Minimum scroll bar length in pixels. */
#define SB_DEFAULTWIDTH		6		/* Default scroll bar width. */

#define INVALID_MENU_HDL		0xFFFF
#define INVALID_BLINK_HDL		0xFFFF
#define INVALID_SBAR_HDL		0xFFFF
#define INVALID_VBAR_HDL		0xFFFF

#define XIM_MAXITEMPERSCREEN 	5	/* Maximum XIM items per screen. */
#define XIM_ITEMSPACE		 	3	/* Item space in pixels. */

#define SHADOW_WIDTH 			2
#define SHADOW_HEIGHT			2
#define SHADOW_BGD_SPACE		1 	/* Space between shadow and background. */
#define SHADOW_SPACE			0	/* Space between rectangle and shadow. */


// MENU type definitions.
typedef unsigned short		HMENU;	// MENU handle.
typedef unsigned short		HSBAR;	// Scroll bar handle.
typedef unsigned short		HVBAR;	// Value bar handle. 
typedef unsigned short		HBLINK;	// BLINK handle.

///
/// MENU display pattern enumeration definition.
typedef enum 
{
	DP_AUTOSCAN,
	DP_AUTOSYNC,
	DP_CONTRAST,
	DP_DATETIME,
	DP_DBRECORDINFO,
	#ifdef DJ_SUPPORT
	DP_DJ,
	#endif
	DP_EQ,
	DP_HISI,
	DP_HISIDONE,
	DP_LINKIT,
	DP_LISTMENU,/* List text menu display. 
				** +-----------------------+
				** |        Title          |
				** +---------------------+-+
				** | Item #1             |I|
				** | Item #2             | |
				** | ...                 | |
				** | Item #N             | |
				** +---------------------+-+  
				*/
	DP_MSGBOX,
	DP_MYFICHANNEL,
	DP_MYFIGAIN,
	DP_PLAYER,
	DP_PRESETREVIEW,
	DP_PROPERTIES,
	DP_RADIO,
	DP_RECORDER,
	DP_RECORDERDONE,
	DP_SYNCLOG,
	DP_VOLUME,
	DP_XIMTXT,
	DP_BATCAL,	// bobris: Xtra Gear > Battery Cal
	DP_GTUNER,	// bobris: Tools > Guitar Tuner
	DP_SONGMAP,	// bobris: Now Playing > Song Map
	DP_METRO,	// bobris: Tools > Metronome
	DP_SPECTRUM,	// bobris: Tools > Spectrum
	DP_LYRICS,	// bobris: Now Playing > Lyrics
	DP_COVER	// bobris: Now Playing > Cover (keep last, see tmplt_table.inc)
} DISPPATTERN;

///
/// Message box ID definition.
/// NOTE: definition has to match that in tmplt_table.inc.
typedef enum
{
	MSGBX_HEADPHONEPLUG 	= 0,
	MSGBX_DBRECORDNA		= 1,
	MSGBX_SYSBUSY			= 2,
	MSGBX_SHUTDOWN			= 3,
	MSGBX_BKPKSWAPQUERY		= 4,
	MSGBX_NANDBAKWAIT		= 5,
	MSGBX_NANDRESTOREQUERY  = 6,
	MSGBX_NANDRESTOREWAIT	= 7,
	MSGBX_NONANDBAKFILE		= 8,
	MSGBX_NANDSAVEFAILED	= 9,
	MSGBX_SYSWAIT			= 10,	
	MSGBX_TIP_PRESET		= 11,
	MSGBX_CONTENTSNA		= 12,
	MSGBX_CANCELHISI		= 13,
	MSGBX_DELETEHISICLIP	= 14,
	MSGBX_DELETERECORDFILE	= 15,
	MSGBX_ADD2MYMIXDONE		= 16,
	MSGBX_REMOVERECORD		= 17,
	MSGBX_DELETERECORD		= 18,
	MSGBX_DELETEONSYNC		= 19,
	MSGBX_RESTOREDEFAULT	= 20,
	MSGBX_PLAYLIST_PRESETDONE	= 21,
	MSGBX_ARTIST_PRESETDONE		= 22,
	MSGBX_ALBUM_PRESETDONE		= 23,
	MSGBX_GENRE_PRESETDONE		= 24, 
	MSGBX_RECORDING_PRESETDONE	= 25,
	MSGBX_SONGS_PRESETDONE		= 26,
	MSGBX_PCREQUESTSENT			= 27,
	MSGBX_DISKFULL				= 28,
	MSGBX_HDDMOUNTFAILURE		= 29,
	MSGBX_BATTERYLOW			= 30,
	MSGBX_REMOVEQALL			= 31,
	MSGBX_REMOVEQRECORD			= 32,
	MSGBX_EMPTYQ				= 33,
	MSGBX_TIP_PRESETNA			= 34,
	
	MSGBX_DIAG_FORMATDISK,
	MSGBX_DIAG_FORMATWAIT,
	MSGBX_ASSERT,
	MSGBX_ASSERTHW,
	InvalidMsgbx
} MSGBX_ID;

///
/// XIM window ID definition. LSB8 bits are reserved to support DB XIM.
typedef enum
{
	XIMWIN_DB						= 0x0000,
	XIMWIN_RADIO					= 0x0100,
	XIMWIN_PLAYER					= 0x0200,
	XIMWIN_RECORDDONE				= 0x0300,
	XIMWIN_HISIDONE					= 0x0400,
	XIMWIN_PLAYER_MYFI				= 0x0500,
	XIMWIN_PLAYQ					= 0x0600,
	XIMWIN_PLAYER_MYFIQ				= 0x0700,
	XIMWIN_PLAYERQ					= 0x0800,
	XIMWIN_PLAYER_MYFI_ADD2MYMIX 	= 0x0900,
	XIMWIN_PLAYER_ADD2MYMIX			= 0x0A00	
} XIMWIN_ID;

/// 
/// Menu action ID enumeration definition.
typedef enum 
{
	MENU_2PREV	= 0,			///< Go to previous item. 
	MENU_2NEXT	= 1,			///< Go to next item.
	MENU_SELECT = 2,			///< Select current active item function.
	MENU_BACK	= 3,			///< Go back.
	MENU_CLOSE	= 4,			///< Close display.
	MENU_TPREV	= 5,			///< Go to previous but do not refresh display.
	MENU_TNEXT 	= 6,			///< Go to next but do not refresh display.
	MENU_TSELECT= 7,			///< Select current item but do not refreshing display.
	MENU_TIME_UPDT 	= 8,		///< Specially handle time stamp in DJ menu.
	MENU_FWD	   	= 9,		///< Specially handle forward button in DJ menu.
	MENU_RWD		= 10,		///< Specially handle rewind button in DJ menu.
	MENU_TXTSCROLL	= 11,		///< Scroll menu text left by one character.
	MENU_JUMPDN	= (int)0x8000,	///< Jump up, LSB 14 bits specify the step.
	MENU_JUMPUP = (int)0xC000,	///< Jump down, LSB 14 bits specify the step.
	invalid_action
} MENUACTION;

///
/// Status bar action enumeration definition.
typedef enum 
{
	STBAR_CREATE,
	STBAR_MEMORY,
	STBAR_TIME,
	STBAR_MYFI,
	STBAR_BATTERY,
	STBAR_SYSBUSY,
	STBAR_SYSIDLE,
	invalid_StatusBar_action
} STBAR_ACTION;

///
/// List text menu item icon control enumeration definition.
typedef enum 
{
	ITEM_DIR_ICON,
	ITEM_XIM_ICON,
	ITEM_NO_ICON	
} ITEMICONCTL;

///
/// Message box button enumeration. 
/// NOTE: this definition has to match that in tmplt_msgbox.inc.
typedef enum 
{
	MBX_BTN_NULL			= 0,
	MBX_BTN_OK 				= 1,
	MBX_BTN_OKCANCEL		= 2,
	MBX_BTN_YESNO			= 3,
	MBX_BTN_NEUROSCANCELPC	= 4,
	MBX_BTN_PCCANCEL		= 5
} MBX_BUTTON;

///
/// Message box returned button.
typedef enum
{
	BTN_NULL,		///< 0
	BTN_OK,			///< 1
	BTN_CANCEL,		///< 2
	BTN_YES,		///< 3
	BTN_NO,			///< 4
	BTN_PCDELETE,	///< 5
	BTN_NEUROS		///< 6
} MBX_RETBUTTON;

///
/// Scroll bar structure definition.
typedef struct 
{
	st_RECT	rect;		///< Envelope rectangle.
	UINT	range;		///< Value range.
	UINT	cur;		///< Current value.
	UINT	attr;		///< Bar attributes.
	UINT	len;		///< Bar indicator length.
	UINT	space;		///< Space between frame and bar. 
	UINT	slideLen;	///< Length left to slide.
	UINT	szScreen;	///< Screen size in steps.
	short	actVal;		///< Active sbar value in steps.
	short	initVal;	///< Initial sbar value in steps.
} st_SBAR;
// Scroll bar attribute bit definitions.
#define SB_ORIENTATION		0x0001	
#define		VERT_SBAR		0x0001
#define		HORZ_SBAR		0x0000


///
/// Value bar structure definition.
typedef struct 
{	
	st_POINT curPnt;	
	ULONG	range;
	ULONG	cur;
	UINT	width;
	UINT	len;
	UINT	origin;
	UINT	attr;
	UINT	color;
} st_VBAR;
// Value bar attribute bit definitions. 
#define VB_ORIENTATION		0x0001	
#define		VERT_VBAR		0x0001
#define		HORZ_VBAR		0x0000


///
/// BLINK registration structure definition.
typedef struct 
{
	BOOL		free;
	HMENU		menu;
	st_RECT		rect;	
	st_BRUSH	brush;
	UINT *		pData;
	BOOL		blink;
	UINT		intv;
} st_BLINK_REGIST;


///
/// Scroll bar registration structure definition.
typedef struct 
{
	BOOL		free;
	HMENU		menu;
	st_SBAR		bar;
} st_SBAR_REGIST;


///
/// Value bar registration structure definition.
typedef struct 
{
	BOOL		free;
	HMENU		menu;
	st_VBAR		bar;
} st_VBAR_REGIST;


//	Funciton pointer type definitions.
typedef 	ULONG 	( * PF_GETDPTR) (UINT, ULONG);
typedef 	void 	( * PF_CREATE) 	(HMENU);
typedef 	void 	( * PF_ACTION) 	(HMENU, MENUACTION);

///
/// List menu control structure.
typedef struct 
{			
	st_RECT			rect;		///< Item display rect.  
	UINT			itemNum;	///< Total menu item number, including titile.  
	UINT			topItem;	///< Top item number.  
	UINT			btmItem;	///< Bottom item number.  
	UINT			actvItem;	///< Selected item.  
	ITEMICONCTL 	itemicon;	///< Item icon control, either a dir or XIM.  
	UINT *			pValue;		///< Value that is going to be set via MENU.  
	UINT *			pActvItem;	///< Currently highlighted item.
	UINT			scrollCount;///< Text auto scrolling control.
	PF_GETDPTR		getDptr;	///< Function to fetch item dptr.  
	ULONG			getDptrCtl;	///< Getdptr function control parameter.  
} st_LISTMENU;

///
/// Message box control structure.
typedef struct
{
	MBX_BUTTON		button;
	UINT			value;
	UINT			timer;
}st_MSGBOX;

///
/// Volume window control structure.
typedef struct
{
	int *			pVolume;
	UINT			maxVolume;
}st_VOLUMEMENU;

///
/// Myfi gain window control structure.
typedef struct
{
	int *			pGain;
	int				maxGain;
	int				minGain;
}st_MYFIGAINMENU;

///
/// Myfi channel window control structure.
typedef struct
{
	int *			pChannel;
	UINT			maxChannel;
	UINT			minChannel;
}st_MYFICHANNELMENU;


///
/// XIM window control structure.
typedef struct 
{						
	st_RECT			rect;		///< Item display rect.  
	UINT			itemNum;	///< Total XIM item number.  
	UINT			topItem;	///< Top item number.  
	UINT			btmItem;	///< Bottom item number.  
	UINT			actvItem;	///< Selected item.  
	ULONG			dptr;		///< XIM data pointer.  
	UINT *			pValue;		///< Active XIM selected.
} st_XIMENU;

/// 
/// Playback menu control structure.
typedef struct 
{ 		
	HVBAR			vbar;
	UINT			time;
	UINT			scrollCount;
} st_PLAYMENU;

///
/// LCD contrast menu control strucure.
typedef struct
{
	HVBAR			vbar;
	int				contrast;
	int *			pContrast;
} st_CONTRAST;

#define EQBAR_MAXNUM			5
#define MAX_EQVALUE				30

///
/// EQ control menu structure.
typedef struct
{
	HVBAR	vbars[EQBAR_MAXNUM];///< all value bars.	
	int *	pEq;				///< pointer to set EQ value.		
	int	    curBarIdx;			///< current bar index.
	int     curEqIdx;			///< current EQ index.
} st_EQMENU;

///
/// DJ control menu structure.
typedef struct
{
	int *	pSpeed;				///< pointer to set DJ speed value.		
	int 	maxSpeed;			///< maximum DJ speed.
	int 	minSpeed;			///< minimum DJ speed.
	int 	normalSpeed;		///< normal DJ speed.
	int *   pActvItem;			///< actively selected item.
} st_DJMENU;

///
/// Datetime menu structure.
typedef struct
{
	int 	actvItem;		///< Actively selected item.
	int 	month;
	int		day;
	int		year;
	int		hour;
	int		minute;
	int		am;
} st_DATETIMEMENU;

///
/// Menu template structure definitions.
typedef struct
{
	/* Following items are generic to all MENUs. */
	DISPPATTERN pattern;	///< Display pattern.
	HSBAR		sbar;		///< Scroll bar handle. 
	PF_CREATE	create;		///< Menu creation handle.
	PF_ACTION	action;		///< Menu action handle.
	st_RECT		rect;		///< Memu envelope rectangle.
	///
	/// Total displayed template fields number on creation. In special case,
	/// field can be loaded and displayed at later time.
	UINT		fldNum;		
	st_FIELD	fld[32];	///< Support upto 32 items per menu.
	/*~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~*/

	union 
	{	
		st_LISTMENU 		list;
		st_MSGBOX			msgbx;
		st_VOLUMEMENU 		volume;
		st_MYFICHANNELMENU 	channel;
		st_XIMENU			xim;
		st_PLAYMENU 		play;
		st_CONTRAST			contrast;
		st_EQMENU			eq;
		st_DATETIMEMENU		datetime;
		st_MYFIGAINMENU		myfiGain;
		st_DJMENU			dj;
	} share;
	
} st_MENUTMPLT;


///
/// Menu registration structure definition.
typedef struct 
{
#ifndef LCD_USEXDATA
	ULONG			dptr;	///< Menu SRAM buffer data pointer.
#else
	USHORT *		dptr;	
#endif	
	st_MENUTMPLT	tmplt; 	///< Menu template data.
} st_MENU_REGIST;


///
/// Menu module global data structure definition.
typedef struct 
{
#ifndef LCD_USEXDATA
	ULONG		ovlpDptr;	///< active overlap SRAM data pointer.
#else
	USHORT *	ovlpDptr;
#endif	
	short		level;
} st_MENU;

/*-- GLOBAL DATA OBJECT REFERENCE -------------------------------------------*/
extern USHORT				MENU_id[];
extern st_MENU_REGIST		MENU_regist[];
extern st_BLINK_REGIST		BLINK_regist[];
extern st_SBAR_REGIST		SBAR_regist[];
extern st_VBAR_REGIST		VBAR_regist[];
extern st_MENU				Menu;
extern unsigned int			MENU_buf[];	

extern MSGBX_ID				g_curMSGBX;
#define MENU_curMsgbx()		(g_curMSGBX)
#define MENU_voidMsgbx()    {g_curMSGBX = InvalidMsgbx;}

/*-- ACCESS MACROS ----------------------------------------------------------*/
#ifdef _MENU_ENABLE
	#define	mMENU_action(x, y)					MENU_action(x, y)
	#define mMENU_create(x) 					MENU_create(x)
	#define	mMENU_init()						MENU_init()
	#define mMENU_update(x, y, z, a)			MENU_update(x, y, z, a)
	#define mMENU_getField(x, y)				MENU_getField(x, y)
	#define mMENU_getObj(x)						MENU_getObj(x)
	#define mMENU_refresh(x)					MENU_refresh(x)
	#define mMENU_statusBar(x, y)				MENU_statusBar(x, y)
	#define mMENU_vbarReposition(x, y)			MENU__vbarReposition(x, y)
	#define mMENU_sbarReposition(x, y)			MENU__sbarReposition(x, y)
#else // Menu disabled.
	#define	mMENU_action(x, y)					;
	#define mMENU_create(x) 					0
	#define	mMENU_init()						;
	#define mMENU_update(x, y, z, a)			;
	#define mMENU_getField(x, y) 				NULL
	#define mMENU_getObj(x) 					NULL
	#define mMENU_refresh(x)					;
	#define mMENU_statusBar(x, y)				;
	#define mMENU_vbarReposition(x, y)			;
	#define mMENU_sbarReposition(x, y)			;
#endif // _MENU_ENABLE.

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/
void 			MENU_action(HMENU, MENUACTION);
HMENU 			MENU_create(void *);
void 			MENU_init(void);
BOOL 			MENU_isValid(HMENU);
void			MENU_update(HMENU, USHORT, ULONG, BOOL);
st_FIELD *		MENU_getField(HMENU, USHORT);
void * 			MENU_getObj(HMENU);
void 			MENU_refresh(HMENU);
void 			MENU_statusBar(STBAR_ACTION, USHORT);

void 			MENU__nullAction(HMENU, MENUACTION);
void 			MENU__preserve(HMENU);
void 			MENU__refresh(HMENU);
void 			MENU__restore(HMENU);
HMENU 			MENU__createHdl(int);
void			MENU__createContrastMenu(HMENU);
void			MENU__createBatCalMenu(HMENU);
void			MENU__batCalAction(HMENU, MENUACTION);
void			MENU__createGTunerMenu(HMENU);
void			MENU__gtunerAction(HMENU, MENUACTION);
void 			MENU__createPlayMenu(HMENU);
void 			MENU__createShadow( st_RECT *);
int 			MENU__getIdx(HMENU);
void 			MENU__deleteHdl(HMENU);
HSBAR 			MENU__sbarInit(HMENU,st_POINT *,st_RECT *,UINT,UINT,UINT,UINT,UINT);
void 			MENU__sbarDelete(HSBAR);
void 			MENU__sbarReposition(HSBAR, short);
void			MENU__vbarDelete(HVBAR);
HVBAR			MENU__vbarInit(HMENU,st_POINT *,st_RECT*,ULONG,ULONG,UINT,UINT);
void			MENU__vbarReposition(HVBAR,ULONG);

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* MENU__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

