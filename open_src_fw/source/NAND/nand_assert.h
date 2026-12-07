/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// System NAND assert support module C header file.
///
/// <B>REVISION</B>
/// @li 10/07/2003 M.GAO	<br>
///     Initial creation.
/// @li 06/10/2004 M.GAO	<br>
///		Added 256MB device support.
///

#ifndef NAND_ASSERT__H
#define NAND_ASSERT__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_assert.h"
#include "nand.h"


/*-- SHARED DEFINITIONS -----------------------------------------------------*/
//#define NAND_assert(cond,err) SYS_assert(cond,err)
#define NAND_assert(cond,err) ;


// Definitions used by asserts.	Could be used elsewhere also.
extern unsigned short gNandSize;
#define NAND_getSize()	(gNandSize)

#define NAND_Is128MB() 	(NAND_getSize() == DEVICE_128MB)
#define NAND_Is64MB() 	(NAND_getSize() == DEVICE_64MB)
#define NAND_is256MB()	(NAND_getSize() == DEVICE_256MB)

#define NAND_BLOCK_CNT			(Nand.totalBlkNum)
#define NAND_SEC_PER_BLOCK		(64)
#define NAND_PAGE_PER_BLOCK		NAND_SEC_PER_BLOCK
#define NAND_SEC_CNT			((ULONG)NAND_BLOCK_CNT * (ULONG)NAND_SEC_PER_BLOCK)
#define NAND_SEC_SIZE			(256)												// In words
#define NAND_PAGE_SIZE			(NAND_SEC_SIZE)										// In words
#define NAND_BLOCK_SIZE			(NAND_SEC_PER_BLOCK*NAND_SEC_SIZE)					// In words
#define NAND_TOTAL_SIZE			((ULONG)NAND_BLOCK_CNT * (ULONG)NAND_BLOCK_SIZE) 	// In words

#define NAND__COPYSEC			NAND_ERR|0x018
#define NAND__COPYSEC2			NAND_ERR|0x019
#define NAND__COPYSEC3			NAND_ERR|0x01A
#define NAND__COPYSEC4			NAND_ERR|0x01B
#define NAND__COPYSEC5			NAND_ERR|0x01C
#define NAND__ERASEBLOCK		NAND_ERR|0x020
#define NAND__FLUSHBLOCK		NAND_ERR|0x028
#define NAND__HISTORYSET		NAND_ERR|0x02C
#define NAND__ISBLOCKGOOD		NAND_ERR|0x030
#define NAND__ISBLOCKVALID		NAND_ERR|0x038
#define NAND__LOG2PHYSEC		NAND_ERR|0x03C
#define NAND__MARKINVALIDBLOCK	NAND_ERR|0x040
#define NAND__MARKINVALIDBLOCK2	NAND_ERR|0x041
#define NAND__READDATASEC		NAND_ERR|0x051
#define NAND__READDATASEC2		NAND_ERR|0x052
#define NAND__READRDNT			NAND_ERR|0x054
#define NAND__READRDNT2			NAND_ERR|0x055
#define NAND__READSEC			NAND_ERR|0x058
#define NAND__READSEC2			NAND_ERR|0x059
#define NAND__SWAPSEC			NAND_ERR|0x05A
#define NAND__SWAPSEC2			NAND_ERR|0x05B
#define NAND__WRITE				NAND_ERR|0x05C
#define NAND__WRITE2			NAND_ERR|0x05D
#define NAND__WRITEDATASEC		NAND_ERR|0x060
#define NAND__WRITEDATASEC2		NAND_ERR|0x061
#define NAND__WRITERDNT			NAND_ERR|0x068
#define NAND__WRITERDNT2		NAND_ERR|0x069
#define NAND__WRITESEC			NAND_ERR|0x070
#define NAND__WRITESEC2			NAND_ERR|0x071
#define NAND_MOUNT				NAND_ERR|0x080
#define NAND_MOUNT2				NAND_ERR|0x081
#define NAND_MOUNT3				NAND_ERR|0x082

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* NAND_ASSERT__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

