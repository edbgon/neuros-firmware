/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides LCD task handle.
///
/// <B>REVISION</B>
/// @li 09/26/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/30/2004 M.GAO	<br>
///		Get initialization code out of critical memory.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../system/sys_main.h"
#include "../message/message.h"
#include "lcd.h"
#include "lcd_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
#define GUI_HEAP_SIZE (0x1800)

static void _init(void);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
int guiHeap[GUI_HEAP_SIZE+1];

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(LCD_main, ".saram0_3_resident")
///
/// Function serves as the LCD task handle.
/// 
void LCD_main( void )
{	
	st_MSG		msgIN;
	st_RECT 	rect;
	
	_init();
	
	while(1)
	{
		mMSG_get(lcdMsgQ, &msgIN, SYS_FOREVER);
		
		if( LCD_MSG_ID == msgIN.id )
		{
			rect.ul.x = (msgIN.d1>>8)&0x0ff;
			rect.ul.y = msgIN.d1&0x0ff;
			rect.br.x = (msgIN.d2>>8)&0x0ff;
			rect.br.y = msgIN.d2&0x0ff;
			
			LCD_assertRect(rect, LCD_MAIN);
			
			LCD_refresh(&rect);		
			
			SYS_swWdtReset();
			
			LCD_stackassert(LCD_MAIN2);
		}
	}
}


#pragma CODE_SECTION(_init, ".sram0_resident")
void _init(void)
{
	GEN_reinit(LCD_OBJ);
	LCD_setPen(NULL);
	LCD_setBrush(NULL);
	LCD_setFont(FONT_MAIN14);

	LCD_power(LCD_POWER_ON, sysParam.contrast);

	lcdMsgQ = MSG_createQ(LCD_MSG_Q_LENGTH);
}


static Int GUIheapID;
#pragma CODE_SECTION(GUI_heapinit, ".sram0_resident")
void GUI_heapinit(void)
{
	HWI_disable();
	GUIheapID = MEM_define((Ptr)guiHeap, GUI_HEAP_SIZE, NULL);
	HWI_enable();
}

#pragma CODE_SECTION(GUI_alloc, ".saram0_3_resident")
Ptr GUI_alloc(unsigned int sz)
{
	unsigned int * p;
	unsigned int s = sz+1;
	p = MEM_alloc(GUIheapID, s, 0);
	if(NULL == p) return NULL;
	*p++ = s;
	return (Ptr)p;
}
#pragma CODE_SECTION(GUI_free, ".saram0_3_resident")
void GUI_free(Ptr p)
{
	unsigned int 	s;
	unsigned int* 	ptr = (unsigned int*)p;
	if(NULL == p) return;
	ptr--;
	s = *ptr;
	MEM_free(GUIheapID, ptr, s);
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
