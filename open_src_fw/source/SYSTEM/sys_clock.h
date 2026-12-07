/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// CPU clock module C header file.
///
/// <B>REVISION</B>
/// @li 09/24/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/25/2005 M.GAO	<br>
///		Use full clock for all mode except USB to prevent GUI slow-down.

#ifndef SYS_CLK__H
#define SYS_CLK__H

#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../ctype.h"
#include "../c54regs.h"
#include "../feature.h"

/*-- SHARED DEFINITIONS -----------------------------------------------------*/
#define SYSTEM_CLOCK		(12000000L)	/* System clock in Hz */
#define SYSTEM_TICK_SECOND 	(200)		/* System tick counts in one second. */
///
/// System clock mode enumeration definitions.
typedef enum 
{
	///
	/// FM tuner mode clock rate, 60MHz, CLK_IN * 5.
	//CLOCK_FMTUNER  = (int)0x40CF,	
	CLOCK_FMTUNER  = (int)0x90CF,
	
    ///
	/// Idle mode clock rate, 60MHz, CLK_IN * 5.
	//CLOCK_IDLE 		= (int)0x40CF,	
	CLOCK_IDLE 		= (int)0x90CF,	
	
	///
	/// General playback setup mode clock rate, 120MHz, CLK_IN * 10.
	CLOCK_PLAY		= (int)0x90CF,
	
	///
	/// MyFi playback mode clock rate, 120MHz, CLK_IN * 10.
	CLOCK_MYFI		= (int)0x90CF,

	///
	/// MP3 playback mode clock rate, 108MHz, CLK_IN * 9.
	//CLOCK_MP3PLAY	= (int)0x80CF,
	CLOCK_MP3PLAY	= (int)0x90CF,

	///
	/// WAV playback mode clock rate, 108MHz, CLK_IN * 9.
	//CLOCK_WAVPLAY	= (int)0x80CF,
	CLOCK_WAVPLAY	= (int)0x90CF,

	///
	/// WMA playback mode clock rate, 108MHz, CLK_IN * 9.
	//CLOCK_WMAPLAY	= (int)0x80CF,
	CLOCK_WMAPLAY	= (int)0x90CF,

	///
	/// OGG playback mode clock rate, 108MHz, CLK_IN * 9.
	//CLOCK_OGGPLAY	= (int)0x80CF,
	CLOCK_OGGPLAY	= (int)0x90CF,

	///
	/// MP3 encoding mode clock rate, 120MHz, CLK_IN * 10.
	CLOCK_MP3RECORD= (int)0x90CF,
	
	///
	/// Sleep mode clock rate, 3MHz, CLK_IN / 4.
	CLOCK_SLEEP		= (int)0xF000,	
	
	///
	/// System start up clock rate, 120MHz, CLK_IN * 10.
	CLOCK_STARTUP 	= (int)0x90CF,	/* 120MHz	CLK_IN * 10. */
	
	///
	/// USB mode clock rate, 84MHz, CLK_IN * 7.
	CLOCK_USB		= (int)0x60CF,	/* 84MHz	CLK_IN * 7. */
	
	
	///
	/// Invalid clock mode specifier.
	Invalid_ClockMode = (int)0xFFFF

} CLOCK_MODE;

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/
void   SYS_clockSetup(CLOCK_MODE);
UINT32 SYS_getCPUClock(void);

/*---------------------------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

#endif /* SYS_CLK__H */ 

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
