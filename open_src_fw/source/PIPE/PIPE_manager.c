/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to pipe objects.
///
/// <B>REVISION</B>
/// @li 11/03/2003 M.GAO	<br>
///     Initial creation.
/// @li 02/11/2004 M.GAO	<br>
///		Pipe frame always starts on a even word boundary.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "pipe.h"
#include "../generic/generic.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(PIPE_init, ".sram0_resident")
///
/// Function creats a pipe object and return pipe size. 
///
///	PIPE structure:
///				  
///			 Frame[0] ... Frame[FRAME_LEN-1]   Frame[FRAME_LEN]
///	     +------------------------------+-------------------+		
///   -->|          Frame buffer        |    Next Frame     |--
///  |   +------------------------------+-------------------+  | 
///	 | ________________________________________________________|
///	 ||
///	 ||  +------------------------------+-------------------+		
///  |-->|          Frame buffer        |    Next Frame     |--
///  |   +------------------------------+-------------------+  |
///  | ........................................................|
///  ||   
///  ||
///  ||  +------------------------------+-------------------+		
///  |-->|          Frame buffer        |    Next Frame     |--
///  |   +------------------------------+-------------------+  |
///  |_________________________________________________________|
///  
/// @param pPipe
///			Pipe pointer.
/// @param wFrameLen
///			Pipe frame length in words.
/// @param wTotalFrameNum
///			Pipe frame number.
///	@param pBuf
///			Pipe allocation control, if *pBuf = NULL, allocate to heap.
/// @param BufLen
///			Available buffer length in words if allocated in given buffer.
/// @return
///			Total pipe object length in words.	

int PIPE_init
	( 	
		PIPE_Obj * 	pPipe,
		int 		wFrameLen, 
		int 		wTotalFrameNum,
		int *		pBuf,
		int 		BufLen
		)
{
	PIPE_FRAME firstFrame;
	PIPE_FRAME tempFrame;
	PIPE_FRAME curFrame;	
	
	// Reset pipe controls.
	pPipe->flag 			= 0;	
	pPipe->wRdFrameNum 		= 0;	
	pPipe->wTotalFrameNum 	=	
	pPipe->wWrFrameNum 		= wTotalFrameNum;
	
	pPipe->wTemp 			= 	
	pPipe->wFrameLen 		= wFrameLen;
	
 	
 	if(pBuf == NULL)
 	/* Allocate pipe in heap. */
	{
	 	firstFrame 			=	 	
	 	curFrame 			=	 	
	 	pPipe->RdFrame.Frame= 	 	
	 	pPipe->WrFrame.Frame= (PIPE_FRAME)malloc(wFrameLen + 2);		
		
		if(firstFrame == NULL)		return 0;
	
		while(--wTotalFrameNum)
		{			
			tempFrame = (PIPE_FRAME)malloc(wFrameLen + 2); 
			if(tempFrame == NULL)	return 0;
	 		
	 		curFrame[wFrameLen] = ( int)tempFrame;	 		
	 		curFrame = tempFrame;
		}
		
		pPipe->flag |= F_PIPE_DYNAMIC;
	}
	
	else
	/* Pass buffer pointer to pipe */
	{
		/* Is buffer is big enough? */
		if( BufLen < ((wFrameLen+2) * wTotalFrameNum) ) 	return 0;
			
		firstFrame 			=	 	
	 	curFrame 			=	 	
	 	pPipe->RdFrame.Frame= 	 	
	 	pPipe->WrFrame.Frame= pBuf;		
		
		while(--wTotalFrameNum)
		{			
			tempFrame = pBuf+(wFrameLen+2)*wTotalFrameNum; 			
	 		curFrame[wFrameLen] = ( int)tempFrame;
	 		curFrame 			= tempFrame;
		}
	}	
	
	/* Setup the last frame. */
	curFrame[wFrameLen] = ( int)firstFrame;	
	
	/* Setup the first frame. */	
 	pPipe->RdFrame.NextFrame =  	
 	pPipe->WrFrame.NextFrame =(PIPE_FRAME)firstFrame[wFrameLen];
 	
 	pPipe->flag |= F_PIPE_INITED;
	return ( (wFrameLen+2) * (pPipe->wTotalFrameNum) );
}


#pragma CODE_SECTION(PIPE_readNext, ".saram0_3_resident")
///
/// Function sets up for next pipe read. 
/// @param pPipe
///			Pipe pointer.
///
void PIPE_readNext
	(	
		PIPE_Obj *pPipe
	)
{
	if(pPipe->wRdFrameNum == 0) 	return;
	
	pPipe->wRdFrameNum--;	
	pPipe->wWrFrameNum++;	
	
	pPipe->RdFrame.Frame     = pPipe->RdFrame.NextFrame;  	
	pPipe->RdFrame.NextFrame = (PIPE_FRAME)pPipe->RdFrame.Frame[pPipe->wTemp];	
}

#pragma CODE_SECTION(PIPE_writeNext, ".saram0_3_resident")
///
/// Function sets up for next write.
///
/// @param pPipe
///			Pipe pointer.
///
void PIPE_writeNext
	(	
		PIPE_Obj *pPipe
	)
{
	if(pPipe->wWrFrameNum == 0)	return;
	
	pPipe->wWrFrameNum--;	
	pPipe->wRdFrameNum++;	
	
	pPipe->WrFrame.Frame     = pPipe->WrFrame.NextFrame;  
	pPipe->WrFrame.NextFrame = (PIPE_FRAME)pPipe->WrFrame.Frame[pPipe->wTemp];
}

#pragma CODE_SECTION(PIPE_reset, ".sram0_resident")
///
/// Function resets the pipe object. 
///
/// @param pPipe
///			Pipe pointer.
///
void PIPE_reset
	(	
		PIPE_Obj * pPipe
	)
{
	pPipe->wRdFrameNum = 0;  	
	pPipe->wWrFrameNum =	
	pPipe->wTotalFrameNum;	 
	
	/* Resync the read and write frame. */
	pPipe->RdFrame.Frame =  	
 	pPipe->WrFrame.Frame;	

	pPipe->RdFrame.NextFrame =  	
 	pPipe->WrFrame.NextFrame;
}

#pragma CODE_SECTION(PIPE_delete, ".sram0_resident")
///
/// Function deletes pipe and frees pipe memory. 
///
/// @param pPipe
///			Pipe pointer.
///
void PIPE_delete
	(	
		PIPE_Obj * pPipe
	)
{
	int wTotalFrameNum = pPipe->wTotalFrameNum;
	int * nextBuffer;
	int * curBuffer;


	if ( pPipe->flag & F_PIPE_INITED )
	{
		if ( pPipe->flag & F_PIPE_DYNAMIC )
		{
			curBuffer = ( int *)pPipe->RdFrame.Frame;
		
			while(wTotalFrameNum--)
			{
				nextBuffer = ( int *)curBuffer[pPipe->wTemp];
				free(curBuffer);
				curBuffer = nextBuffer;
			}
		}
	}
	
	pPipe->flag = 0;
}


// These functions are used to cache data to SRAM.
#ifdef WMA_SUPPORT
#pragma CODE_SECTION(sramPP_init, ".wma_code")
BOOL sramPP_init( SramPP_Obj * sramPP, int size )
{
	sramPP->currentReadAddress = sramPP->pingAddress = GEN_malloc( size * 2);
	if ( sramPP->pingAddress == 0 )
		return FALSE;
	
	sramPP->pongAddress = sramPP->pingAddress + size;
	sramPP->pingSize = sramPP->pongSize = 0;
	sramPP->isReadingPing = TRUE;
	sramPP->isWritingPing = TRUE;
	
	return TRUE;
}

#pragma CODE_SECTION(sramPP_reset, ".wma_code")
void sramPP_reset( SramPP_Obj * sramPP )
{
	sramPP->currentReadAddress = sramPP->pingAddress;
	sramPP->pingSize = sramPP->pongSize = 0;
	sramPP->isReadingPing = TRUE;
	sramPP->isWritingPing = TRUE;
}

#pragma CODE_SECTION(sramPP_delete, ".wma_code")
void sramPP_delete( SramPP_Obj * sramPP )
{
	if(sramPP->pingAddress)
	{
		GEN_free( sramPP->pingAddress );
		sramPP->pingAddress = 0;
	}
}

#pragma CODE_SECTION(sramPP_write, ".wma_code")
/**
* Write len size of data to sramPP object.
* Caller must make sure the length of data is smaller than frame size.
* Return: true, if write successfully. FALSE, if no empty frame to write.
*/
BOOL sramPP_write( SramPP_Obj * sramPP, int * data, int len )
{
	if ( sramPP->isWritingPing ) 
	{
		// there is still data in ping, can't write until all data read out.
		if ( sramPP->pingSize > 0 )	return FALSE;
	
		GEN_wrSRAM( sramPP->pingAddress, (USHORT *)data, len );
		sramPP->pingSize = len;
		sramPP->isWritingPing = FALSE;
	}
	else
	{	
		if ( sramPP->pongSize > 0 )	return FALSE;
			
		GEN_wrSRAM( sramPP->pongAddress, (USHORT *)data, len );
		sramPP->pongSize = len;
		sramPP->isWritingPing = TRUE;
	}
	
	return TRUE;
}


#pragma CODE_SECTION(sramPP_read, ".wma_code")
/**
* read len size of data out to specified address. Caller must make sure the length of data
* is smaller than frame size. The function doesn't do boundary check, it simply read len size of data from
* current sramPP frame.
*
* RETURN: True, if read successfully, False, if no enough data available.
*/
BOOL sramPP_read( SramPP_Obj * sramPP, int * data, int len )
{
	if ( sramPP->isReadingPing )
	{	
		if ( sramPP->pingSize == 0 ) return FALSE;
			
		//GEN_rdSRAM( sramPP->currentReadAddress, (USHORT *)data, len );
		GEN_rdSRAMandDeinterleave( sramPP->currentReadAddress, (USHORT *)data, len );
		sramPP->pingSize -= len;
		
		//assert( sramPP->pingSize >= 0 );
		if ( sramPP->pingSize <= 0 )
		{
			sramPP->pingSize = 0;
			sramPP->isReadingPing = FALSE;
			sramPP->currentReadAddress = sramPP->pongAddress;
		}
		else sramPP->currentReadAddress += len;
	}
	else 
	{
		if ( sramPP->pongSize == 0 ) return FALSE;
			
		//GEN_rdSRAM( sramPP->currentReadAddress, (USHORT *)data, len );
		GEN_rdSRAMandDeinterleave( sramPP->currentReadAddress, (USHORT *)data, len );
		sramPP->pongSize -= len;
		
		//assert( sramPP->pongSize >= 0 );
		if ( sramPP->pongSize <= 0 )
		{
			sramPP->pongSize = 0;
			sramPP->isReadingPing = TRUE;
			sramPP->currentReadAddress = sramPP->pingAddress;
		}
		else sramPP->currentReadAddress += len;
	}
	
	return TRUE;
}

#pragma CODE_SECTION(sramPP_isWritable, ".wma_code")
BOOL sramPP_isWritable(SramPP_Obj * sramPP)
{
	if ( (sramPP->pingSize == 0) || (sramPP->pongSize == 0) )
		return TRUE;
	else
		return FALSE;
}

#pragma CODE_SECTION(sramPP_isReadable, ".wma_code")
BOOL sramPP_isReadable(SramPP_Obj * sramPP)
{
	if ( (sramPP->pingSize>0) || (sramPP->pongSize>0) )
		return TRUE;
	else
		return FALSE;
}

#endif

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
