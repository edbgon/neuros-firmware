/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// System assert support module C header file.
///
/// <B>REVISION</B>
/// @li 10/01/2003 M.GAO	<br>
///     Initial creation.
///

#ifndef SYS_ASSERT__H
#define SYS_ASSERT__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "stdio.h"
#include "stdlib.h"
#include "string.h"
#include "std.h"
#include "swi.h"
#include "tsk.h"
#include "mbx.h"
#include "lck.h"
#include "sem.h"
#include "../ctype.h"
#include "../c54regs.h"


/*-- SHARED DEFINITIONS -----------------------------------------------------*/

#define SYS_NOTASSERTED() (0 == g_ERROR)

// Assert error code mask definition.
#define USER_ERR 	0x0000
#define LCD_ERR 	0x0800
#define NAND_ERR	0x1800
#define FAT_ERR		0x2800
#define USB_ERR		0x3800
#define DB_ERR		0x4800
#define MENU_ERR	0x5800
#define UI_ERR		0x6800
#define SYS_ERR		0x7800
#define BAT_ERR		0x8800
#define KBD_ERR		0x9800
#define HDD_ERR		0xA800
#define CODEC_ERR	0xB800
#define M3U_ERR		0xC800
#define NDB_ERR		0xD800

extern TSK_Stat statbuf;
#if 0
#define SYS_stackassert(err) { 	TSK_disable();				\
	TSK_stat(TSK_self(), &statbuf);   						\
	if (statbuf.used > (statbuf.attrs.stacksize * 9/10))	\
	{	SYS_die(err); 							}			\
								TSK_enable();				}	
#else
#define SYS_stackassert(err) ;
#endif

// System moduel error code.
#define SYS_2SYNCTASK					SYS_ERR|0x010
#define SYS_2SYNCTASK2					SYS_ERR|0x011
#define SYS_AFTERSYNCTASK				SYS_ERR|0x018
#define SYS_AFTERSYNCTASK2				SYS_ERR|0x019
#define SYS_AFTERSYNCTASK3				SYS_ERR|0x01A
#define SYS_CREATE_DECODERTASK 			SYS_ERR|0x020
#define SYS_CREATE_DECODERTASK1 		SYS_ERR|0x021
#define SYS_CREATE_DECODERTASK2 		SYS_ERR|0x022
#define SYS_CREATE_DECODERTASK3 		SYS_ERR|0x023
#define SYS_CREATE_DECODERTASK4 		SYS_ERR|0x024

#define SYS_CREATE_ENCODERTASK 			SYS_ERR|0x028
#define SYS_CREATE_ENCODERTASK1 		SYS_ERR|0x029
#define SYS_CREATE_ENCODERTASK2 		SYS_ERR|0x02A
#define SYS_CREATE_ENCODERTASK3 		SYS_ERR|0x02B

#define SYS_CREATEDISKDBTASK 			SYS_ERR|0x030
#define SYS_DECODER_CONFIG				SYS_ERR|0x033
#define SYS_DECODER_CONFIG_MP3			SYS_ERR|0x034
#define SYS_DECODER_CONFIG_OGG			SYS_ERR|0x036
#define SYS_DECODER_CONFIG_WMA			SYS_ERR|0x038
#define SYS_DECODER_CONFIG_WMA2			SYS_ERR|0x039
#define SYS_DECODER_CONFIG_WAV			SYS_ERR|0x03A
#define SYS_DECODER__WAVFIRST			SYS_ERR|0x03C
#define SYS_DISKDB_CREATEVERSIONFILE	SYS_ERR|0x040
#define SYS_DISKDB_CREATEVERSIONFILE2	SYS_ERR|0x041
#define SYS_DISKDB_CREATEVERSIONFILE3	SYS_ERR|0x042
#define SYS_DISKDB_HDDSETUP				SYS_ERR|0x044
#define SYS_DISKDB_HDDSETUP2			SYS_ERR|0x045
#define SYS_ENCODER_CONFIG				SYS_ERR|0x048
#define SYS_ENCODER_CONFIG2				SYS_ERR|0x049
#define SYS_ENCODER_CONFIG3				SYS_ERR|0x04A
#define SYS_ENCODER_CONFIG4				SYS_ERR|0x04B
#define SYS_MAIN						SYS_ERR|0x050
#define SYS_SERIALNUMBER				SYS_ERR|0x058
#define SYS_SERIALNUMBER2				SYS_ERR|0x059
#define SYS_SHUTDOWNTASK				SYS_ERR|0x05C
#define SYS_SHUTDOWNTASK2				SYS_ERR|0x05D
#define SYS_STARTUPTASK 				SYS_ERR|0x060
#define SYS_STARTUPTASK2 				SYS_ERR|0x061
#define SYS_STARTUPTASK3				SYS_ERR|0x062
#define SYS_STARTUPTASK4				SYS_ERR|0x063
#define SYS_STARTUPTASK5				SYS_ERR|0x064
#define SYS_SYNCDBTASK					SYS_ERR|0x068
#define SYS_SYNCDBTASK2					SYS_ERR|0x069
#define SYS_GEN_PUSHSTACK				SYS_ERR|0x080
#define SYS_WDSLEPT						SYS_ERR|0x7ff

#define SYS_PROFILER_MAIN				SYS_ERR|0x200
#define SYS_PROFILER_MAIN2				SYS_ERR|0x201

// Global error register.		
extern int g_ERROR;

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/
void 		SYS_assert(unsigned int, unsigned int);
void 		SYS_die(unsigned int);
void 		SYS_initStack(int *, int);

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* SYS_ASSERT__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

