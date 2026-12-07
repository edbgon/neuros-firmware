/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// Pipe module C header file.
///
/// <B>REVISION</B>
/// @li 11/03/2003 M.GAO	<br>
///     Initial creation.
///
#ifndef PIPE__H
#define PIPE__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"

/*-- SHARED DEFINITIONS -----------------------------------------------------*/

typedef int (* PIPE_FRAME);

/* PIPE FRAME link list structure definition. --------------------------------*/
typedef struct 
{
	PIPE_FRAME 	 Frame;		/* pointer to current frame. */
	PIPE_FRAME   NextFrame;	/* pointer to next frame. */
} PIPE_FRAME_Struct;

/* PIPE OBJECT structure definition. -----------------------------------------*/
typedef struct 
{
	int   	wRdFrameNum; 		///< Number of read available frames.  
	int   	wWrFrameNum; 		///< Number of write available frames.  
	int   	wTotalFrameNum;		///< Number of total frames. 
	int   	wFrameLen;			///< Frame length in words.  
	int		wTemp;				///< Temp pipe variable to retrieve pipe frame length.  
	PIPE_FRAME_Struct RdFrame;	///< Current readable pipe frame.  
	PIPE_FRAME_Struct WrFrame;	///< Current writable pipe frame.  
	unsigned short flag;		///< pipe flags.	
} PIPE_Obj;
#define F_PIPE_INITED			0x0001	///< pipe initialized.
#define F_PIPE_DYNAMIC			0x0002	///< pipe memory is dynamically allocated.


#ifdef WMA_SUPPORT
/**
* Always write whole frame data to SramPP_Obj. Can read any amount of data as long as
* they are available.
*/
typedef struct 
{	
	ULONG pingAddress; // buffer's start address in sram
	ULONG pongAddress; // buffer's start address in sram
	ULONG currentReadAddress; // the address that is being read.
	BOOL isReadingPing;
	BOOL isWritingPing;
	int pingSize; // ping frame's size
	int pongSize; // pong frame's size
	
} SramPP_Obj;
#endif //WMA_SUPPORT

/*-- GLOBAL DATA OBJECT REFERENCE -------------------------------------------*/

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/

int 				PIPE_init(PIPE_Obj *, int,	int, int *,	int);
void 				PIPE_delete(PIPE_Obj *);
#define PIPE_readFrameNum(pPipe) 	(((PIPE_Obj *)pPipe)->wRdFrameNum)
#define PIPE_writeFrameNum(pPipe) 	(((PIPE_Obj *)pPipe)->wWrFrameNum)
void 				PIPE_readNext(PIPE_Obj *);
void 				PIPE_writeNext(PIPE_Obj *);
void 				PIPE_reset(PIPE_Obj *);

#ifdef WMA_SUPPORT
BOOL sramPP_init( SramPP_Obj * sramPP, int size );
void sramPP_reset( SramPP_Obj * sramPP );
void sramPP_delete( SramPP_Obj * sramPP );
BOOL sramPP_write( SramPP_Obj * sramPP, int * data, int len );
BOOL sramPP_read( SramPP_Obj * sramPP, int * data, int len );
BOOL sramPP_isWritable(SramPP_Obj * sramPP);
BOOL sramPP_isReadable(SramPP_Obj * sramPP);
#endif // WMA_SUPPORT

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* PIPE__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
