/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// Program flash support C header file. 
///
/// <B>REVISION</B>
/// @li 12/17/2003 M.GAO	<br>
///     Initial creation.

#ifndef FLASH__H
#define FLASH__H

/*----------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif


#define DEBUG_VECTOR_TABLE  	0x3fe0
#define FILE_COMPLETE 			2
#define EMPTY 					0
#define ERASE_COMPLETE 			0xffff
#define PROGRAM					1
#define ERASE					0


/*
** PROGRAMMING RETURNS
*/
typedef enum {
	 PROGRAMMING_COMPLETE,
	 FILE_OPEN_FAILED,
	 READLINE_FAILED,
	 CHECKSUM_FAILED,
	 FLASH_ERASE_FAILED,
	 LINE_PROGRAMMING_FAILED,
	 CHIP_ERASED,
	 CHIP_ERASE_FAILED
} PROGRAM_RETURNS;



/* The following are the addresses in Flash memory 00000h - 7ffff */

#define MANUFACT_ID              0x00000
#define DEVICE_ID                0x00001

#define DEVICE_AT                0x00a3           /* This is the AT49BV8192AT -- BOOT @ upper memory */
#define DEVICE_A                 0x00a0           /* This is the AT49BV8192A  -- Boot @ lower memory */

#define FLASH_A                 0x00
#define FLASH_AT                0x01
/*  The following addresses are related to ATMEL AT49BV819A Bottom Boot */
#define ASECTBOOT_ERASE      0x01000
#define ASECTPARAM1_ERASE      0x02000
#define ASECTPARAM2_ERASE      0x03000
#define ASECTMAINMEM_ERASE     0x7f000

#define ASECTBOOT_START        0x0000
#define ASECTBOOT_END          0x1fff

#define ASECTPARM1_START       0x2000
#define ASECTPARM1_END         0x2fff

#define ASECTPARM2_START       0x3000
#define ASECTPARM2_END         0x3fff

#define ASECTMAINMEM_START     0x4000
#define ASECTMAINMEM_END       0x7ffff

/*  The following addresses are related to ATMEL AT49BV819AT Top Boot */
#define ATSECTBOOT_ERASE           0x7f000
#define ATSECTPARAM1_ERASE         0x7d000
#define ATSECTPARAM2_ERASE         0x7c000
#define ATSECTMAINMEM_ERASE        0x7b000

#define ATSECTBOOT_START           0x7e000
#define ATSECTBOOT_END             0x7ffff

#define ATSECTPARM1_START          0x7d000
#define ATSECTPARM1_END            0x7dfff

#define ATSECTPARM2_START          0x7c000
#define ATSECTPARM2_END            0x7cfff

#define ATSECTMAINMEM_START        0x00000
#define ATSECTMAINMEM_END          0x7bfff


#define MAINMEM_SECTFLAG      0x01
#define PARAM1_SECTFLAG       0x02
#define PARAM2_SECTFLAG       0x04
#define BOOT_SECTFLAG         0x08

typedef struct flash_locations
{
   unsigned long ulSectStart;
   unsigned long ulSectEnd;
   unsigned long ulEraseCode;
   unsigned long ulEraseFlag;
}stFlash_Locations;



/* The following are addresses that are needed to change the flash's mode.
 * You write to the first address with a "key", then the second with a "key",
 * then the first again with the new mode. */

#define FLASH_SELECT1    0x5555
#define FLASH_SELECT2    0x2aaa

enum {
	FLASH_CHIPERASE_SEQ=0,
	FLASH_SECTORERASE_SEQ,
	FLASH_PROGRAM_SEQ,
	FLASH_LOCKOUT_SEQ,
	FLASH_IDENTRY_SEQ,
	FLASH_IDEXIT1_SEQ,
	FLASH_IDEXIT2_SEQ };

typedef struct flash_seq
{
	int Length;
	unsigned long *pAddr;
	unsigned int *pData;
} FLASH_SEQ;


/* The following are the codes to communicate to the flash */
#define CODE1               0xaa       /* "Key #1 written to flash address ROM_SELECT1
                                          and used for testing every other bit in RAM test */
#define CODE2               0x55       /* "Key #2 written to flash address ROM_SELECT2
                                          and used for testing opposite every other bit in RAM test */

#define FLASH_ID            0x90       /* This code allows the flash to tell us its model # */
#define FLASH_READ          0xf0       /* This code puts the flash in read mode(default) */
#define PROGRAM_WORD        0xa0       /* This code puts the flash in program mode */
#define FLASH_UNLOCK        0x80       /* This is the first code needed to allow the processor to
                                        * perform ALL THE FUNCTIONS BEGINNING WITH %%.  Therefore
                                        * the flash must see CODE1,CODE2,FLASH_UNLOCK,CODE1,CODE2, %%function
                                        * with a total of 6 write cycles before the flash is in
                                        * that new mode
                                        */
#define BOOT_BLOCK          0x40       /* %% This is the second code needed to allow the processor to lockout boot sector */
#define FLASH_ERASE         0x10       /* %% This is the second code needed for a chip erase  */
#define FLASH_SECTOR_ERASE  0x30       /* %% This is the second code needed for a sector erase  */


#define BOOT_SECTOR_SZE       8191           /* 8K WORDS for Boot Sector */
#define PARM1_SECTOR_SZE      4095           /* 4K WORDS for Parameter1 Sector */
#define PARM2_SECTOR_SZE      4095           /* 4K WORDS for Parameter2 Sector */
#define MAINMEM_SECTOR_SZE    507904         /* 496K WORDS for Main Memory Sector */
#define ATMEL_NUM_SECT        4              /* # Programmable sectors in 8M Atmel flash */
#define OUT_OF_BOUNDS            0xff0000
#define NEXT_BOUNDRY             0x18000     /* Next 8k memory boundry */


/* The following are constants that are needed to read the model of the flash ROM */

#define ATMEL           0x1f           /* This is the code an ATMEL chip reads */
#define TYPE_8192A      0xa0           /* Code read for 8Mbit flash part Bottom Boot */
#define TYPE_8192AT     0xa3           /* Code read for 8Mbit flash part Top Boot */



/* The following are defines associated with the checksum routines for object files in Intel MCS-86 format (-i option) */
#define MAXLINE                    256
#define BYTE_COUNT_LOC             1
#define RECORD_TYPE_LOC            4
#define ADDRESS_LOC                2
#define DATA_LOC                   5
#define LSB_ADDRESS_LOC            3
#define MSB_ADDRESS_LOC            2
#define EXT_ADD_LOC                5
#define COLON_SIZE                 1
#define BYTE_COUNT_SIZE            1
#define ADDRESS_SIZE               2
#define RECORD_TYPE_SIZE           1
#define DATA_RECORD_TYPE           0x00
#define EXT_ADD_RECORD_TYPE        0x04
#define EOF_RECORD_TYPE            0x01


/*-- FUNCTION PROTOTYPES -----------------------------------------------------*/

unsigned long 		FLASH_flash2dspAddr(unsigned long flashAddr);

/*----------------------------------------------------------------------------*/


#ifdef __cplusplus
}
#endif

/*----------------------------------------------------------------------------*/
#endif /* FLASH__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

