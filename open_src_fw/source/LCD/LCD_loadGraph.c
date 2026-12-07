/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides function to load a graph to given location.
///
/// <B>REVISION</B>
/// @li 10/04/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "lcd.h"
#include "lcd_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(LCD__loadGraph, ".lcd_code")
///
/// Function copies bitmap to the LCD mirror buffer at location specified 
/// by upper left corner coordinates. Also a boundary check will be carried
/// out per to the active LCD frame. 
///
/// pGraph data format,
/// 
/// +------+--------------------------------------------------------------+
/// | Word |                                                              |
/// |Offset|                      Description.                            |
/// +------+--------------------------------------------------------------+
/// |   0  | Size in pixels in X direction.                               |
/// +------+--------------------------------------------------------------+
/// |   1  | Size in pixels in Y direction.                               |
/// +------+--------------------------------------------------------------+
/// |   2  | Reserved.                                                    |
/// +------+--------------------------------------------------------------+
/// |   3  | Data length in words.                                        |
/// +------+--------------------------------------------------------------+     
/// |   4  | Bit map data.                                                |
/// +------+--------------------------------------------------------------+     
/// |  ... |                                                              |
/// +------+--------------------------------------------------------------+     
/// |   N  | Bit map data.                                                |
/// +------+--------------------------------------------------------------+     
///
/// @param pPnt
///         upper left point.
///	@param graph
///			graph data pointer.
///
void LCD__loadGraph( const st_POINT * pPnt, unsigned long graph )
{
	st_SIZE			sz;
	unsigned short	tmp;
	unsigned short* pD;
	
	LCD_assert(graph != 0, LCD__LOADGRAPH);
		
	GEN_readXdata(graph++, (USHORT*)&sz.x, 1);
	GEN_readXdata(graph++, (USHORT*)&sz.y, 1);
	graph++;

	GEN_readXdata(graph++, &tmp, 1);
	
	if(0 == tmp) return;
#ifndef LCD_USEXDATA
	if( (pD = (unsigned short *)malloc(tmp) ) == NULL ) 
#else
	if( (pD = (unsigned short *)nalloc(tmp) ) == NULL ) 
#endif	
	{
		SYS_die(LCD__LOADGRAPH);
	}	

	GEN_readXdata(graph, pD, tmp);
	LCD__copyBmp(pD, pPnt, &sz);
#ifndef LCD_USEXDATA
	free(pD);
#else
	nfree(pD);
#endif
}


#pragma CODE_SECTION(LCD_graphSize, ".lcd_code")
///
/// Function returns the graph size.
/// 
/// @param graf
///			Graph data pointer.
/// @param size
///			Size buffer.
///
void LCD_graphSize(unsigned long graf, st_SIZE * size)
{
	GEN_readXdata(graf++, (USHORT*)(&size->x), 1);
	GEN_readXdata(graf++, (USHORT*)(&size->y), 1);
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
