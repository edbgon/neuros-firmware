/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// Basicboot module C header file.
///
/// <B>REVISION</B>
/// @li 10/28/2003 M.GAO	<br>
///     Initial creation.
///
#ifndef BOOTMODE__H
#define BOOTMODE__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"


/*-- SHARED DEFINITIONS -----------------------------------------------------*/

/* The following are defines to communicate certain power up states from BasicBoot to Main App
 * and from Main App to BasicBoot.  If Main app wants to communicate what application to launch
 * it writes MW_LAUNCH in memory location  MAGIC_WORD_ADDR.  This causes BasicBoot to read PWR_MODE_ADDR
 * to read one of the BASIC_BOOT_MODE values.
 * 
 * On the flip side, BasicBoot writes POWER_MODE value to PWR_MODE_ADDR to communicate to Main app
 * the power up sequence.
 * 
 *
 *	0xFFFE                0xFFFF	
 *	bit31----bit16  bit15-----bit0
 *	+------------------+-------------------+
 *	| MW_LAUNCH           BASIC_BOOT_MODE  |
 *	+------------------+-------------------+
 *
 *
 */

///
/// Address to set Power Mode (HOLD_PLAY or HOLD_HISI)
#define PWR_MODE_ADDR			0xffff		
#define MAGIC_WORD_ADDR			0xfffe		
///
/// 'Magic word' to auto launch app defined by BASIC_BOOT_MODE @ PWR_MODE_ADDR
#define MW_LAUNCH				0x5555		

///
/// The following enum, if MW_LAUNCH is @ MAGIC_WORD_ADDR, basicboot reads  
/// PWR_MODE_ADDR for the following:
enum BASIC_BOOT_MODE 
{          
    BOOT_AUTOLAUNCH1,  	///< load boot_copy 1, or boot_copy 2 as needed. 
    BOOT_AUTOLAUNCH2,	///< This launches BTLDR copy 2---- THIS ENUM CAN BE DELETED @ CRC ALG. WORKS
    BOOT_MFT,        	///< load MFT code
    BOOT_MAIN,      	///< load main application, (with a power mode PWR_REBOOT)
    BOOT_HPLAY,			///< load main app, (with a power mode PWR_HPLAY)
    BOOT_HHISI,			///< load main app, (with a power mode PWR_HHISI)
	BOOT_RTC,			///< boot to RTC mode.
    BOOT_invalid      	///< invalid boot specifier, load main app, (with a power mode PWR_DEFAULT)
};

///
/// The following enum, defines modes power mode @ PWR_MODE_ADDR.  
/// Basicboot sets these values 
enum POWER_MODE
{
    PWR_HPLAY,    		/* hold play to start up */
    PWR_HHISI,        	/* hold hisi to start up */
    PWR_RTC,        	/* real time clock to start up */
    PWR_REBOOT, 		/* restart on user request */
    PWR_DEFAULT,   		/* restart on default */
	PWR_TESTING			/* restarts to main app, in test mode of basicboot */
};

enum 
{
	LOAD_MAIN_APP,
	LOAD_BOOTLOADER2,
	LOAD_BOOTLOADER1,
	LOAD_BOOTLOADERNAND,
	LOAD_MFT,
	LOAD_POWERDET,
	NO_LOAD
};

/*-- GLOBAL DATA OBJECT REFERENCE -------------------------------------------*/

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* BOOTMODE__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
