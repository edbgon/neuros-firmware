/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// System hardware C header file.
///
/// <B>REVISION</B>
/// @li 04/08/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/23/2004 M.GAO	<br>
///		Comment out pSoc data access commands from SPI interface.
/// @li 02/23/2004 M.GAO	<br>
///		Added SYS_serialNumber function prototype definition.
///


#ifndef SYS_HW__H
#define SYS_HW__H

#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../ctype.h"
#include "../c54regs.h"
#include "sys_cpld.h"
#include "rtc_inc.h"
#include "../McBSP/McBSP.h"

/*-- SHARED DEFINITIONS -----------------------------------------------------*/

// This enumeration provides the serial interface with access to the 
// SERIAL_DATA_STRUCT using pointers (array indexing).
enum { 
	   // These addresses will be ORed with the rd/wr command.
	   SPI_INPUTVOLTAGE			= 0x00, // 0
	   SPI_BATCURRENT_H			= 0x10,	// 1
	   SPI_BATCURRENT_L			= 0x20,	// 2
	   SPI_BATVOLTAGE_H			= 0x30,	// 3
	   SPI_BATVOLTAGE_L			= 0x40,	// 4
	   SPI_BATFLAGS				= 0x50,	// 5
	   #if 0
	   SPI_pDATA_L				= 0x60,	// 6
	   SPI_pDATA_H				= 0x70,	// 7
	   SPI_DATARDWR				= 0x80,	// 8
	   SPI_ADC_4_2V_H			= 0x90,	// 9
	   SPI_ADC_4_2V_L			= 0xa0,	// 10
	   SPI_VERSION_MAJOR		= 0xb0,	// 11
	   SPI_VERSION_MINOR		= 0xc0,	// 12
	   SPI_CHRGCURRENT_OFFSET_H	= 0xd0,	// 13
	   SPI_CHRGCURRENT_OFFSET_L	= 0xe0,	// 14
	   #else
	   SPI_ADC_4_2V_H			= 0x60,	// 6
	   SPI_ADC_4_2V_L			= 0x70,	// 7
	   SPI_VERSION_MAJOR		= 0x80,	// 8
	   SPI_VERSION_MINOR		= 0x90,	// 9
	   SPI_CHRGCURRENT_OFFSET_H	= 0xa0,	// 10
	   SPI_CHRGCURRENT_OFFSET_L	= 0xb0,	// 11	   
	   #endif

#if 0 // Following are not used.
	   SPI_LOADCURRENT_OFFSET_H,	
	   SPI_LOADCURRENT_OFFSET_L,	
	   SPI_CHARGER_STATE,			
#endif
	   SPI_invalid
};

// Flag definitions for Flags field in SERIAL_DATA_STRUCT
#define SDATAFLAGS_PLUG 			0x1
#define SDATAFLAGS_CHARGERRUNNING 	0x2
#define SDATAFLAGS_PLAYERON			0x4
#define SDATAFLAGS_CHRGCOMPLETE		0x8


/// 
/// Backpack type definition.
typedef enum {
	 BKPK_HDD10,
	 BKPK_HDD20,
	 BKPK_SMALL
} BKPK_TYPE;

///
/// Macro to return backpack ID.
#define SYS_bkpkID() (HDD_ID);

///
/// Macro to return backpack type.
#define SYS_bkpkType() 		(bkpkType)
#define SYS_isHDDpresent() 	(BKPK_SMALL != bkpkType)
#define SYS_is20HDD()   	(BKPK_HDD20 == bkpkType)
#define SYS_rtcType()    	(rtcType)

/*-- GLOBAL DATA OBJECT REFERENCE -------------------------------------------*/
extern BKPK_TYPE	bkpkType;
extern RTCTYPE		rtcType;

extern LCK_Obj 			LCK_spi;
#define SPI_lock(tick)	LCK_pend(&LCK_spi, tick)
#define SPI_unlock()	LCK_post(&LCK_spi)

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/
BOOL   	SYS_gotoDiagnosis( void );
void   	SYS_hwInit( void );
int 	SYS_serialNumber(int, unsigned short *);

/*---------------------------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

#endif /* SYS_HW__H */ 

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

