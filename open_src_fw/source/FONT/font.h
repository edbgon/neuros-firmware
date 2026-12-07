/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// Font module C header file.
///
/// <B>REVISION</B>
/// @li 09/26/2003 M.GAO	<br>
///     Initial creation.
///

#ifndef FONT__H
#define FONT__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"

/*-- SHARED DEFINITIONS -----------------------------------------------------*/

#define MORE_DSP_CHAR	0x1F // Special character to indicate more display to come.

											
///
/// LCD Font Enumeration. 
/// DO NOT MODIFY THE ODER OF THIS DEFINITION. THIS HAS BEEN REFERENCED IN
/// USER INTERFACE CODE.
typedef enum {
 #ifdef BOOTLOADER
	FONT_MAIN14
 #else	
	FONT_BR17	= 0, 	///< Band/Artist info.
	FONT_CLOCK8	= 1,	///< System clock.
	FONT_MAIN14	= 2,	///< Main menu font.
	FONT_MODE6	= 3,	///< Playmode font.
	FONT_TITLE10= 4,	///< Music title.
	FONT_FM32	= 5,	///< FM numbers.
	FONT_USER	= 6,	///< User defined font has index >= 6
 #endif		
 	FONT_NULL = 0x7fff	///< Use current font.
} LCD_FONT;


///
/// Font Structure Definition.
typedef struct {
	unsigned long   tabAddr;///< Font table start address.
	unsigned short	tabLen;	///< Font table length.
	unsigned short	h;		///< Maximum font height.
	unsigned short	w;		///< Maximum font width.
	unsigned short	gray;	///< Font gray scale.
} st_FONT; 

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/
extern void FONT_TABLES(void);

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* FONT__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

