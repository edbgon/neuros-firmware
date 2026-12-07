/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// Operating system support module parameter C header file.
///
/// <B>REVISION</B>
/// @li 12/16/2003 M.GAO	<br>
///     Initial creation.
/// @li 03/24/2004 M.GAO	<br>
///		Added audio preset record checksum support.
///

#ifndef SYS_PARAM__H
#define SYS_PARAM__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "stdio.h"
#include "stdlib.h"
#include "../ctype.h"
#include "../c54regs.h"
#include "../feature.h"

/*-- SHARED DEFINITIONS -----------------------------------------------------*/

/* Here is the map for reserved sectors. 
 *
 * +-------------------------------------------------------------------+
 * | 256 sectors for bootloader.                                       |
 * +-------------------------------------------------------------------+
 * | 64 sectors for parameters.                                        |
 * +-------------------------------------------------------------------+
 */

#define BOOTLOADER_SEC_LEN 	256 // 256 Sectors reserved for bootloader.
#define MEDIA_RSV_SEC_LEN  	64  // 64 sectors reserved for parameters etc.

#define MEDIA_RSV_SEC_MAGIC_WORD_ADDR 255 	// sector magic word address.
#define MEDIA_RSV_SEC_MAGIC_WORD      0xFEED// sector magic word.

/* !!! PARAMETERS ARE DEFINED IN THE FOLLOWING, NOTE THAT MODIFICATION OF
   !!! DEFINITION MIGHT NEED BOOT CODE CHANGE AS WELL
   !!!
  The information stored in Nand last 64 sectors is specified below(inclusive):
  FIRST SECTOR
  word        0:  backpack type.
  word      1-2:  the address of bootloader backup code.
  word        3:  shutdown status flag.
  word     4-13:  hard disk serial number.
  word    14-61:  preset controls.
  word       62:  HDD DB status.
  word       63:  NAND DB content status.
  word	 64-163:  Alarm support paramaters.
  word	 	164:  Alarm support paramaters' checksum.
  word  180-212:  EQ parameters.
  word  213-218:  Audio preset checksums.
  ....
  word      255:  Magic word, 0x5A5A to indicate parameters are possibly valid, additional
  	              checksum algorithm might be needed for special paramters.
  SECOND SECTOR
  word    0-127:  history data.
  ....
  word      255:  Magic word, 0x5A5A to indicate parameters are possibly valid, additional
  	              checksum algorithm might be needed for special paramters.
*/
#define SP_HDS_HDDSYNCED	0x0001	// DB modification synced to HDD? 1, yes,      0, no.
#define SP_HDS_NANDSYNCED	0x0002	// DB synced into NAND?           1, yes,      0, no.

#if 0
#define SP_NDC_EMPTY		0x1234	// Empty NAND DB mark.
#define SP_NDC_CHANGED  	0x4321	// NAND DB contents have changed.
#define SP_NDC_BAKEDFROMHDD 0x5555	// NAND contents were backed up from HDD.
#else
#define SP_NDC_EMPTY			0x0001	// Empty NAND DB mark.
#define SP_NDC_CHANGED  		0x0002	// NAND DB contents have changed.
#define SP_NDC_BAKEDFROMHDD 	0x0004	// NAND contents were backed up from HDD.
#define SP_NDC_BUPPENDING		0x0008	// NAND contents backup pending.
#endif

#define NEUROS_NORMAL_SHUTDOWN 			1
#define NEUROS_UNNORMAL_SHUTDOWN 		0
// this is hardcoded number, since we know Nand is always formatted to 0xFFFF
#define NEUROS_FORMATTED_UPON_POWERUP 	0xFFFF

#define BKPK_HDD_SERIAL_LEN 			10

typedef enum 
{
	BACKPACK_TYPE				= 0,
	BTLDR_BACKUP_START_SECTOR	= 1,
	NEUROS_SHUTDOWN_STATUS		= 3,
	PREV_HDD_SERIAL_NUMBER		= 4,
	PRESET_CTL					= 14,
	PRESET_CHKSUM				= 213,
	HDD_DB_STATUS		        = 62,
	NAND_DB_CONTENTS			= 63,
	#ifdef ALARM_SUPPORT
	ALARM_CTL					= 64,
	ALARM_CKSUM					= 164,
	#endif
	EQUALIZER_STORE				= 180,
	
	// Two special parameter commands.
	READ_PARAMS	 = 253,				// Read back all parameters
	WRITE_PARAMS = 254,				// Write back all parameters.
   	
   	UNFINISHED_ACTION = 256,		// History data, 128 words.
   	
   	Invalid_param
} NEUROS_PARAM;

#define UNFINISHED_RECORDING 	0x3c3c	// Unfinished recording action ID.
#define UNFINISHED_DISKWRITING 	0xc3c3	// Unfinished disk writing action ID.

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/
BOOL 		SYS_getParams(NEUROS_PARAM,  void *);
BOOL 		SYS_setParams(NEUROS_PARAM,  void *);

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* SYS_PARAM__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

