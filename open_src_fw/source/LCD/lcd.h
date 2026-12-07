/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// LCD module C header file.
///
/// <B>REVISION</B>
/// @li 09/26/2003 M.GAO	<br>
///     Initial creation.
///
#ifndef LCD__H
#define LCD__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"
#include "../message/message.h"
#include "../generic/generic.h"
#include "../font/font.h"

/*-- SHARED DEFINITIONS -----------------------------------------------------*/

///
/// Define to directly use external data space to support overlapped menu.
#define LCD_USEXDATA
///
/// Define to automatically dim out background when pop-up is active.
#define LCD_GRAYSCALED_OVLP

#define LCD_XMAX	127
#define LCD_YMAX	127

///
/// Maximum number of lines that can be displayed at one time.
#define MAX_LINE_NUM 			16	

#define LCD_MIRROR_BUF_SZ		1024		// LCD mirror buffer size.
#define LCD_STR_DATABUF_SZ		256			// LCD string data buffer size.
#define LCD_CHAR_FONT_BUF_SZ	48			// LCD character font buffer, size TBD.


// LCD contrast control. MAX_CONTRAST controls the UI value bar, while
//	MAX_CONTRAST + OFFSET <= 63, the max Alpha value.
#define MAX_CONTRAST 	45			
#define LCD_CONTRAST_OFFSET 15

// LCD commands.
#define LCD_CMD__RESET							(0xE2)

#define LCD_CMD__SETPD_DUTY_RATIO				(0x48)
#define LCD_CMD__DISPLAY						(0xAE)
#define LCD_CMD__ENTIRE_DISPLAY					(0xA4)
#define LCD_CMD__REVERSE_DISPLAY				(0xA6)

#define LCD_CMD__ADC							(0xA0) 
#define LCD_CMD__SHL							(0xC0)
#define LCD_CMD__COM0							(0x44)
#define LCD_CMD__INITIAL_DISPLAY_LINE			(0x40)

#define LCD_CMD__OSCILLATOR						(0xAB)
#define LCD_CMD__DC_DC							(0x64) 
#define LCD_CMD__REGULATOR_RESISTOR				(0x20)
#define LCD_CMD__VOLUME_REGISTER				(0x81)

#define LCD_CMD__BIAS							(0x50)
#define LCD_CMD__FRC_PWM_MODE					(0x90)
#define LCD_CMD__GRAYSCALE_MODE					(0x88)
#define LCD_CMD__POWER_CONTROL					(0x28)

#define LCD_CMD__POWER_SAVE_SET					(0xA8)
#define LCD_CMD__POWER_SAVE_RELEASE				(0xE1)

#define LCD_CMD__SET_PAGE_ADR					(0xB0)
#define LCD_CMD__SET_COLUMN_ADR_MSB				(0x10)
#define LCD_CMD__SET_COLUMN_ADR_LSB				(0x00)

#define LCD_CMD__NOP							(0xE3)

#define DISPLAY_ON				1
#define DISPLAY_OFF				0

#define ENTIRE_DISPLAY_ON		1
#define ENTIRE_DISPLAY_OFF		0

#define ADC_NORMAL_DSP			0
#define ADC_REVERSE_DSP			1


#define SHL_NORMAL				0
#define SHL_REVERSE				8


#define DC_DC_3					0
#define DC_DC_4					1
#define DC_DC_5					2
#define DC_DC_6					3

#define REGULATOR_RESISTOR23 	0

#define BIAS_5					0
#define BIAS_6					1
#define BIAS_7					2
#define BIAS_8					3
#define BIAS_9					4
#define BIAS_10					5
#define BIAS_11					6
#define BIAS_12					7


#define FRC_3					4
#define FRC_4					0
#define PWM_9					0
#define PWM_12					2
#define PWM_15					3


#define GRAY_SCALE_MODE_0 		0
#define GRAY_SCALE_MODE_1		1
#define GRAY_SCALE_MODE_2		2
#define GRAY_SCALE_MODE_3		3
#define GRAY_SCALE_MODE_4		4
#define GRAY_SCALE_MODE_5		5
#define GRAY_SCALE_MODE_6		6
#define GRAY_SCALE_MODE_7		7


#define POWER_CONTROL_ALL_OFF 	0
#define POWER_CONTROL_ALL_ON 	7

#define POWER_SAVE_NORMAL		0
#define POWER_SAVE_SLEEP		1
	
///
/// LCD Pen Shape Enumeration.
typedef enum {
	PEN_RECT,	///< Rectangle-shaped pen.	
	PEN_invalidShape
} LCD_PEN_SHAPE;

///
/// LCD power enumeration.
typedef enum {
	LCD_POWER_ON,	
	LCD_POWER_OFF
} LCD_ONOFF;

///
/// LCD Clear Pattern Enumeration.
typedef enum {
	CLR_00,	///< Clear all.
	CLR_01, ///< Gray scale 1.
	CLR_02, ///< Gray scale 2.
	CLR_03, ///< Gray scale 3.
	CLR_invalidPattern
} LCD_CLR_PATTERN;


///
/// LCD Scroll Mode Enumeration.
typedef enum {
	SC_CIRV,	///< Scroll circularly in vertical direction.
	SC_CIRH,	///< Scroll circularly in horizontal direction.
	SC_VERT,	///< Scroll vertically.
	SC_HORZ		///< Scroll horizontally.
} LCD_SCMODE;


///
/// LCD Cursor Structure Definition.
typedef struct {
	short x;
	short y;
} st_POINT;

#define st_SIZE		st_POINT
#define st_CURSOR	st_POINT

///
/// LCD Rectangle Structure Defintion.	
typedef struct {
	st_POINT ul;
	st_POINT br;
} st_RECT;


///
/// LCD Pen Structure Definition.
typedef struct {
	st_SIZE			sz;		///< Pen size.
	unsigned char	shp;	///< Pen shape.	
	unsigned char	clr;	///< Pen clor.
} st_PEN;


///
/// LCD Brush Structure Definition
typedef struct {
	unsigned char	clr;	///< Brush color.
} st_BRUSH;

// LCD 'txtattr' Text Field Structure and Field Attribute Bits Definition.
#define TXT_ATTR_FNTGRAY	0x0003	// Font gray scale mask.  
					#define FGRAY_0	0		
					#define FGRAY_1	0x1
					#define FGRAY_2	0x2
					#define FGRAY_3	0x3

#define TXT_ATTR_BGDGRAY	0x000C	// Background gray scale mask.  
					#define BGRAY_0	0		
					#define BGRAY_1	0x4
					#define BGRAY_2	0x8
					#define BGRAY_3	0xC

#define	TXT_ATTR_HALIGN	0x0030	// Horizontal alignment flag mask.  
					#define ALIGN_HCUR		0	// Use current alignment.  
					#define	ALIGN_LEFT		0x10// Align left.  
					#define ALIGN_RIGHT		0x20// Align right.  
					#define ALIGN_HCENT		0x30// Align center.  

#define	TXT_ATTR_VALIGN	0x00C0	// Vertical alignment flag mask.  
					#define ALIGN_VCUR		0	// Use current alignment.  
					#define	ALIGN_TOP		0x40// Align top.  
					#define ALIGN_BOTTOM	0x80// Align bottom.  
					#define ALIGN_VCENT		0xC0// Align center.  

#define TXT_ATTR_WRAP	0x0300	// Wrap flag mask.  
					#define WRAP_CUR	0		// Use current wrap control.  
					#define WRAP_OFF	0x100	// Wrap tured off.  
					#define WRAP_CHAR	0x200	// Wrap on character.  
					#define WRAP_WORD	0x300	// Wrap on word.  

#define TXT_ATTR_PARTDSP	0x0400	// Partially display character if not fit. 
									// This happens as specified in the following if
									// necessary,
									//	1) If wrap is off,
									//		Right edge if ALIGN_LEFT/ALIGN_HCENT
									//		Left edge if ALIGN_RIGHT
									//		Top edge if ALIGN_BOTTOM
									//		Bottom edge if ALIGN_TOP/ALIGN_VCENT
									//	2) if wrap is on,
									//		Top edge if ALIGN_BOTTOM
									//		Bottom edge if ALIGN_TOP/ALIGN_VCENT

// LCD 'attr' field attributes definition. 
#define FLD_ATTR_TXTFLD	0x8000	// If set, field is in text mode.
#define FLD_ATTR_CURSOR	0x4000	// If clear, reset LCD cursor postion per to field's 
								// attribute, otherwise use LCD cursor as it was
								// and field attribute will default to top
								// aligned in vertical direction. 
#define FLD_ATTR_TXTFONT 0x00FF	// Text font mask if field in text mode.

///
/// LCD field structure definition.
typedef struct {	
	st_RECT			rc;		///< Field rectangle.
	unsigned short	txtattr;///< Text field attributes.
	unsigned short	attr;	///< Field attributes.
	unsigned long	dptr;	///< Display data pointer.
} st_FIELD;


///
/// LCD Field Print Information Structure Definition.
typedef struct {
	/// 
	/// Cursor position after last printed character that does 
	/// not get truncated, points to the upper left corner.
	st_CURSOR 		cs;		
	
	///
	/// Total printed characters, only count those that are not 
	/// truncated. 
	unsigned short	num;	
} st_LCDINFO;

///
/// LCD line info structure.
typedef struct {	
	st_POINT		ul;		///< Upper left corner of line start.
	unsigned short 	chNum;	///< Number of characters in line.
	unsigned short  moreCh;	///< More character in line.
	unsigned short *pC;		///< Line character buffer.
} st_LINEINFO;

///
/// LCD line fifo structure definition.
typedef struct {
	unsigned short	Yoffset;///< Y offset of each line.
	st_LINEINFO		lninfo[MAX_LINE_NUM];///< Line controls/
} st_LINEFIFO;

///
/// LCD Global Data Structure Definition.
typedef struct {	
	st_FONT			font;	///< Active font.
	st_CURSOR		cs;		///< Active cursor.
	st_RECT			frame;	///< Active display frame.
	st_PEN 			pen;	///< Active pen.
	st_BRUSH		brush;	///< Active brush.
	LCD_FONT		fontID; ///< Active font ID.
	unsigned short	lnsp;	///< Line space.
	unsigned short	chsp;	///< Character space.

	// Charcter bitmap buffer controls.
	unsigned short*	pChbuf;		///< Global character bitmap buffer.
	unsigned long	chAddr;		///< current character bitmap address.	
} st_LCD;


/*-- GLOBAL DATA OBJECT REFERENCE -------------------------------------------*/
extern st_LCD 			Lcd;
extern unsigned short	LCD_mbuf[];
extern unsigned short	LCD_chBuf[];
extern unsigned short 	LCD_dbuf[];
extern st_LINEFIFO		LCD_lnfifo;
extern const short 		_sbit_mask[];
extern const short 		_ebit_mask[];

#ifdef LCD_GRAYSCALED_OVLP
extern BOOL 	lcdOvlped;
extern st_RECT 	lcdOvlpRc;
#define LCD_OVLPENABLE(p) 	{ if( 	(DP_VOLUME == (p)->pattern)||	\
									(DP_XIMTXT == (p)->pattern)||	\
									(DP_VOLUME == (p)->pattern)||	\
									(DP_MYFIGAIN == (p)->pattern)||	\
									(DP_MYFICHANNEL == (p)->pattern)||	\
									(DP_MSGBOX == (p)->pattern) )	\
									{st_RECT rect = {{0,0},{127,113}};\
									 lcdOvlped = TRUE;				\
									 lcdOvlpRc = (p)->rect;			\
									 LCD_update(&rect);}}
#define LCD_OVLPDISABLE(p) 	{ if( 	(DP_VOLUME == (p)->pattern)||	\
									(DP_XIMTXT == (p)->pattern)||	\
									(DP_VOLUME == (p)->pattern)||	\
									(DP_MYFIGAIN == (p)->pattern)||	\
									(DP_MYFICHANNEL == (p)->pattern)||	\
									(DP_MSGBOX == (p)->pattern) )	\
									{lcdOvlped = FALSE;}}
#define LCD_NOTOVLPED()		{lcdOvlped = FALSE;}
#else
#define LCD_OVLPENABLE()	;
#define LCD_OVLPDISABLE()	;
#define LCD_NOTOVLPED()		;
#endif

//extern LCK_Obj 			LCK_lcd;
//#define LCD_lock()		LCK_pend(&LCK_lcd, 20)
//#define LCD_unlock()	LCK_post(&LCK_lcd)

// Following defines the Neuros GUI level malloc() and free() pair.
#define					nalloc(x)	GUI_alloc(x)
#define 				nfree(p)	GUI_free(p)

#define 				LCD__dataLen(d) GEN_xStrLen(d)
/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/
void 			LCD_contrast(unsigned int);
void 			LCD_drawRect(const st_RECT *);
void			LCD_invRect(const st_RECT *);
#define			LCD_loadGraph(pPnt, dptr) LCD__loadGraph(pPnt, dptr)
void 			LCD_main(void);
void 			LCD_power(LCD_ONOFF, unsigned int);
unsigned short* LCD_rdRect(const st_RECT *, unsigned short *);
void			LCD_refresh(const st_RECT *);
void			LCD_refreshAll(void);
void 			LCD_scroll(const st_RECT *, const st_BRUSH *, LCD_SCMODE, short);
void			LCD_wrRect(const st_RECT *, const unsigned short *);
void			LCD_setFont(LCD_FONT);
void			LCD_setBrush(const st_BRUSH *);
void			LCD_setPen(const st_PEN *);
void 			LCD_setFrame(const st_RECT *);
void			LCD_graphSize(unsigned long, st_SIZE *);
void 			LCD_update(const st_RECT *);

#ifdef LCD_USEXDATA
void			GUI_heapinit(void);
Ptr 			GUI_alloc(unsigned int);
void 			GUI_free(Ptr);
#endif

#define 		LCD_expandRect(rc, ulX, ulY, brX, brY) {(rc)->ul.x -= (ulX);	\
														(rc)->ul.y -= (ulY);	\
														(rc)->br.x += (brX); 	\
														(rc)->br.y += (brY);}
#define 		LCD_shrinkRect(rc, ulX, ulY, brX, brY) {(rc)->ul.x += (ulX); 	\
														(rc)->ul.y += (ulY);	\
														(rc)->br.x -= (brX); 	\
														(rc)->br.y -= (brY);}

unsigned short	LCD__charWidth(unsigned short);
void			LCD__copyBmp(unsigned short *, const st_CURSOR *, const st_SIZE *);
unsigned short	LCD__copyChar(unsigned short);
unsigned short 	LCD__loadData(unsigned short *, unsigned short, unsigned long);
void 			LCD__loadGraph(const st_POINT *, unsigned long);
void			LCD__paintRect(const st_RECT *, const st_BRUSH *);
void 			LCD__wrRect( const st_RECT *, const unsigned short *);
/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* LCD__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
