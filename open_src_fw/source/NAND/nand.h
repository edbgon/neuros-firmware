/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// NAND disk module C header file.
///
/// <B>REVISION</B>
/// @li 10/07/2003 M.GAO	<br>
///     Initial creation.
/// @li 02/17/2004 M.GAO	<br>
///		Priority-ceiling support on disk access.
///
#ifndef NAND__H
#define NAND__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"
#include "../message/message.h"
#include "../generic/generic.h"
#include "../system/sys_cpld.h"


/*-- SHARED DEFINITIONS -----------------------------------------------------*/

///
/// Define to enable page size math optimization.
#define HARD_CODED_OPTIMIZATION

/// 
/// Define to add sector history management.
#define SECTOR_HISTORY_SUPPORT
 
///
/// Define to enable post-write-read support.
#define NAND_PWR_SUPPORT

///
/// Number of NAND chips on board .
#define NAND_CHIP_NUM	(1)	

///
/// Number of blocks preserved to save last good status.
#define NAND_PRESERVE_NUM			4

/*++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++*/
/*++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++*/	
#define	_N							NAND_CHIP_NUM
#define NAND_MANUFACTURE_ID			(0x4449)
#define NAND_SIGNATURE				(0x4D47)
//#define NAND_INVALID_SEC			(-2)
#define NAND_INVALID_SEC			(0xfffffffeL)

#define DEVICE_256MB				0xDA
#define DEVICE_128MB 				0x79
#define DEVICE_64MB 				0x76

// NAND commands
#define NAND_CMD__DATAIN				(0x80)
#define NAND_CMD__READ1					(0x00)
#define NAND_CMD__READ2					(0x01)
#define NAND_CMD__READ3					(0x50)
#define NAND_CMD__RESET					(0xFF)
#define NAND_CMD__AUTO_PROGRAM_TRUE		(0x10)
#define NAND_CMD__AUTO_PROGRAM_DUMMY	(0x11)
#define NAND_CMD__AUTO_PROGRAM_CACHE	(0x15)
#define NAND_CMD__AUTO_BLOCK_ERASE1		(0x60)
#define NAND_CMD__AUTO_BLOCK_ERASE2		(0xD0)
#define NAND_CMD__STATUS_READ1			(0x70)
#define NAND_CMD__STATUS_READ2			(0x71)
#define NAND_CMD__ID_READ1				(0x90)
#define NAND_CMD__ID_READ2				(0x91)

// Redundant data byte definition. 
#define NAND_BLOCK_STATUS_BYTE			(5)
#define NAND_BLOCK_STATUS_GOOD			(0xFF)
#define NAND_BLOCK_STATUS_PROBLEMATIC	(0xFE)
#define NAND_BLOCK_STATUS_BAD			(0x00)


// NAND flag bit definitions.
#define NAND_FLUSH_MAP_TABLE_PENDING	(0x0001)
#define NAND_FLUSH_SYSINFO_PENDING		(0x0002)
#define NAND_FLUSH_REPLACE_TAB_PENDING	(0x0004)
#define NAND_FLUSH_DATA_BLOCK_PENDING	(0x0008)
#define NAND_HISTORY_AVAILABLE			(0x0010)
#define NAND_READWRITE_BUSY				(0x0020)
#define NAND_FLUSH_PENDING				(0x4000)
#define NAND_READ_ONLY					(0x8000)
/**************************/
#define NAND_ERASE_NEED					(0x0100)
#define NAND_ERASEALL_NEED				(0x0200)
#define NAND_SYSINFO_CHANGE				(0x0400)
/**************************/

///
/// Nand copy block error code. 
typedef enum 
{	
	CPYERR_READ,	///< src read error.
	CPYERR_WRITE,	///< dst write error.
	CPYERR_NONE		///< no error.
} NAND_COPYERR;

///
/// NAND sectory history structure definition.
typedef struct
{
	///
	/// physical block of history sector. 
	unsigned short			phyBlk;		
	///
	/// logical block of history sector. 
	unsigned short			logBlk;		
	///
	/// sector offset of history sector. 
	unsigned short			secOffset;		
	///
	/// data swap control of history sector. 
	BOOL					swap;		
	///
	/// history sector data buffer.
	unsigned short			secBuf[256];
	unsigned short 			dummy;
	///
	/// history physical sector. 
	unsigned long			phySec;		

} st_SECT_HISTORY;

///
/// NAND flash globals structure. Note that "Page" and 
/// "Sector" are interchangeable. 
typedef struct 
{	
	/// 
	/// Physical sector of sysinfo. 
	unsigned long		sysPhySec[_N];		
	/// 
	/// Flag to indicate a recommended disk format. 
	unsigned char		fmtCtrl;		
	///
	/// Total block number. 
	unsigned short		totalBlkNum;	
	///
	/// Page size in words. 
	unsigned short		pageSz;			
	/// 
	/// Redundant words per page. 
	unsigned short		pageRednt;		
	///
	/// Block length in words. 
	unsigned short		blkSz;			
	/// 
	/// Num of pages per block. 
	unsigned short		pagePerBlk;		
	///
	/// Num of valid data blocks. 
	unsigned short		dataBlkNum[_N];
	///
	/// Max num of replacement blocks. 
	unsigned short		maxRpBlkNum[_N];

	///
	/// Current available replace blocks. 
	unsigned short		curRpBlkNum;	

	unsigned short		rpTabPhyBlk[_N];
	///
	/// physical sector offset of replacement table
	unsigned short		mapTabPhySecOffset[_N];
	
	unsigned short      rpTabBackPhyBlk[_N];
	
	BOOL                currentpipo[_N];
	/// 
	/// Data block map table. 
	unsigned long		pMapTab;
	///
	/// Replacement block map table. 
	unsigned long		pRpTab;
	///
	/// Current writing logical sector. 
	unsigned long		writingSec;	
	///
	/// Active logical sector. 
	unsigned long		actvSec;		
	///
	/// Logical end sector of active logical block. 
	unsigned long		actvBlkEndSec;	
	///
	/// Active physical sector. 
	unsigned long		actvPhySec;		
	///
	/// The native max address
	unsigned long 		nativeMaxAddr;	
	///
	/// Active logical block.
	unsigned short		actvBlk;		
	///
	/// Active replaced physical block. 
	unsigned short		actvRpPhyBlk;	
	///
	/// Active physical block. 
	unsigned short		actvPhyBlk;		
	///
	/// Sector offset in active physical block.
	unsigned short		actvSecOffset;	
	///
	/// Active chip index. 
	unsigned short		actvChip;		
	///
	/// Nand chip flags.
	unsigned short		flag;
} st_NAND;

///
/// Macro definition to wait for NAND busy/ready signal.
/// CPLD_CE1 is currently redefined as the NAND busy/ready line.
#define NAND_WAIT4READY(busy_ready) 						\
	{ 														\
		/* Currently access takes about 150ns.	*/			\
		busy_ready = CPLD_CE1;								\
		busy_ready = CPLD_CE1;								\
		/* Wait for Ready/#Busy signal goes to HIGH */		\
		do 													\
		{ 													\
			busy_ready = CPLD_CE1;							\
		}while ( (busy_ready & 0x01 ) == 0x00 );			\
	}

/*-- GLOBAL DATA OBJECT REFERENCE -------------------------------------------*/
extern st_SECT_HISTORY sectHistory;
extern st_NAND Nand;
extern LCK_Obj 			LCK_nand;
//#define NAND_lock()	LCK_pend(&LCK_nand, SYS_FOREVER)
//#define NAND_unlock()	LCK_post(&LCK_nand)
#define NAND_lock(pPri, bCeiling)	{LCK_pend(&LCK_nand, SYS_FOREVER); 	\
									if(bCeiling){*(pPri) = TSK_setpri(TSK_self(), MEDIA_CEILING_PRIORITY);}}
//#define NAND_lock(pPri, bCeiling)	{LCK_pend(&LCK_nand, SYS_FOREVER); 	\
//									if(bCeiling){						\
//										Int _p = TSK_getpri(TSK_self());\
//										if(_p < MEDIA_CEILING_PRIORITY) \
//										{*(pPri) = TSK_setpri(TSK_self(), MEDIA_CEILING_PRIORITY);}	\
//										else{*(pPri) = _p;}\
//									}}
#define NAND_unlock(pri, bCeiling)	{LCK_post(&LCK_nand);				\
									if(bCeiling){TSK_setpri(TSK_self(), pri);}}


/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/
BOOL 			NAND_flush(void);
unsigned long 	NAND_format(void);
unsigned long 	NAND_mount(void);
BOOL 			NAND_readSec(unsigned long, unsigned short *, BOOL);
BOOL 			NAND_readSecNC(unsigned long, unsigned short *);
void 			NAND_revive(unsigned short);
BOOL 			NAND_unmount(void);
BOOL 			NAND_writeSec(unsigned long, unsigned short *, BOOL);

BOOL 			NAND__rdSec(unsigned long, unsigned short *, BOOL);
BOOL 			NAND__wrSec(unsigned long, unsigned short *, BOOL);

BOOL 			NAND__checkID(void);
NAND_COPYERR 	NAND__copySec(	unsigned short, unsigned short *, unsigned short, unsigned short);
BOOL 			NAND__eraseBlock(unsigned short);
BOOL 			NAND__flush(BOOL);
void 			NAND__getLastRpInsert(void);
void 			NAND__historySet(unsigned short *, BOOL);
// Only one chip on board, get rid of function overhead. If there
// are multiple chip, this function should be rewritten.
#define 		NAND__hwBlockMap(p) {*(p) = 0;}
BOOL 			NAND__isBlockGood(unsigned short);
BOOL 			NAND__isBlockValid(unsigned short);
unsigned long 	NAND__log2phySec(unsigned long);
BOOL 			NAND__markInvalidBlock(unsigned short);
BOOL 			NAND__readDataSec(unsigned long, unsigned short *, BOOL); 
BOOL 			NAND__readRdnt(unsigned long, unsigned short*, unsigned short, unsigned short);
BOOL 			NAND__readSec(unsigned long, unsigned short *, BOOL);
BOOL 			NAND__write(unsigned long, unsigned long, unsigned short);
void 			NAND__writeDataSec(unsigned long, unsigned short *, BOOL); 
BOOL 			NAND__writeRdnt(unsigned long, unsigned short*, unsigned short, unsigned short);
BOOL 			NAND__writeSec(unsigned long, unsigned short *, BOOL);
BOOL 			NAND__wrRpHis(unsigned short, BOOL);
BOOL 			NAND__wrSysInfo(void);
BOOL			NAND__test(void);

#define			NAND_test() NAND__test()
/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* NAND__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
