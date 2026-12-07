/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// EAR module C header file.
///
/// <B>REVISION</B>
/// @li 12/30/2003 M.GAO	<br>
///     Initial creation.
///
#ifndef EAR__H
#define EAR__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"
#include "../message/message.h"
#include "../generic/generic.h"

/*-- SHARED DEFINITIONS -----------------------------------------------------*/
///
/// Maximum EAR request length.
#define MAX_DEVICE_EAR_LENGTH 512

#define EAR_MANUFACTURE_ID		0x4449		/* "DI" */
#define EAR_SIGNATURE			0x06212002L	

#define EAR_SYNC_ID				0xFFFD

/// 
/// EAR data type definition. 
typedef unsigned short 		EAR_DATA;

///
/// EAR data pointer type definition. 
typedef unsigned short * 	PEAR_DATA;

///
///Device to PC EAR action ID enumeration definitions.
typedef enum 
{
	ADD_PC_AUDIO_2Q 		= 0x00,
	ADD_NEUROS_AUDIO_2Q		= 0x01,
	ADD_RECORDINGS			= 0x02,
	
	DELETE_PC_AUDIO 		= 0x10,
	DELETE_NEUROS_AUDIO		= 0x11,
	DELETE_ON_SYNC          = 0x12,
	
	FORMAT_ME				= 0x20,
	
	GET_AUDIO_FILE			= 0x30,

	HISI_RECOGNIZATION		= 0x40,
	HISI_DELETE_UNIDED_CLIP	= 0x41,

	REMOVE_FROM_QUEUE		= 0x50

} D2PEAR_ID;


///
/// PC to device EAR action ID enumeration definitions.
typedef enum 
{
	UPDATE_FIRMWARE = 0x00,
	
	Invalid_P2D_ID
	
} P2DEAR_ID;

///
/// EAR header structure definition. 
typedef struct 
{
	USHORT	manufactID;
	USHORT	productID;
	ULONG	DIOSversion;
	USHORT	syncCtl;
	USHORT	reserved[7];
	long	pendingDiskSpace;
	ULONG	signature;
	
} st_EARHEADER;

/*-- GLOBAL DATA OBJECT REFERENCE -------------------------------------------*/

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/
USHORT			EAR_checkSum(PEAR_DATA,USHORT,D2PEAR_ID);
void 			EAR_getClose(void);
BOOL 			EAR_getFirst(const char *,PEAR_DATA,BOOL);
BOOL 			EAR_getNext(PEAR_DATA);
BOOL			EAR_init(const char *);
BOOL			EAR_put(const char *,D2PEAR_ID,PEAR_DATA,USHORT,long);

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* EAR__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
