/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides functions to read write FAT word.
///
/// <B>REVISION</B>
/// @li 10/08/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "fat.h"
#include "fat_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(FAT__readWord, ".fat_code")
///
/// Function reads back words from data area. It is the caller's 
/// responsibility to make sure words do not cross sector boundary.
/// 
/// @param ulPhySec
///				physical sector number.
/// @param usWordOffset
///				word offset in sector.
///	@param pWord
///				Word buffer.
/// @param wordNum
///				Number of words to read.
///	@param bByteSwap
///				TRUE if high-low byte is swapped.
///	@param pDisk
///				drive global data structure pointer.
/// @return
///				TRUE if words successuflly read, otherwise FALSE.
///
BOOL	FAT__readWord(	unsigned long 	ulPhySec, 
						unsigned short 	usWordOffset,
						unsigned short* pWord,
						unsigned short  wordNum,
						BOOL 			bByteSwap, 
						st_FATDISK * 	pDisk)
{
	unsigned short *	pBuf = (unsigned short *) &pDisk->secBuf[0];

	//FAT_assert(ulPhySec < pDisk->totalSec16_32, FAT__READWORD);
	
	FAT_lock(pDisk->lock);

   	if(ulPhySec != pDisk->curActvPhySec) 
   	{
		if(pDisk->flag&DISK_WRITE_PENDING)
		{
			pDisk->writeSec(pDisk->curActvPhySec, pDisk->secBuf, FALSE);
			pDisk->flag &= ~DISK_WRITE_PENDING;
		}

		pDisk->readSec(ulPhySec, pBuf, FALSE);
		pDisk->curActvPhySec = ulPhySec;
   	}
	
	pBuf += usWordOffset;
	if( FALSE == bByteSwap)	while(wordNum--) *pWord++ = *pBuf++;
	else
	{
		while(wordNum--)
		{
			*pWord = (*pBuf<<8) | ( ((*pBuf)>>8)&0x00ff );
			pWord++;
			pBuf++;
		}
	}
	
	FAT_unlock(pDisk->lock);
	
	return TRUE;
}

#pragma CODE_SECTION(FAT__writeWord, ".fat_code")
///
/// Function writes a word to data area. It is the caller's 
/// responsibility to make sure words do not cross sector boundary.
/// 
/// @param ulPhySec
///				physical sector number.
/// @param usWordOffset
///				word offset in sector.
///	@param pWord
///				Word buffer.
/// @param wordNum
///				Number of words to write.
///	@param pDisk
///				drive global data structure pointer.
/// @return
///				TRUE if successfully written, otherwise FALSE.
///
BOOL FAT__writeWord(	unsigned long 	ulPhySec, 
						unsigned short 	usWordOffset,
						unsigned short*	pWord,
						unsigned short	wordNum,
						st_FATDISK * 	pDisk)
{
    unsigned short * pBuf = (unsigned short *) &pDisk->secBuf[0];

	FAT_assert(ulPhySec < pDisk->totalSec16_32, FAT__WRITEWORD);
	FAT_assert(usWordOffset <= 256, FAT__WRITEWORD2 );

    FAT_lock(pDisk->lock);
    
    if(ulPhySec != pDisk->curActvPhySec) 
   	{
		if(pDisk->flag&DISK_WRITE_PENDING)
			pDisk->writeSec(pDisk->curActvPhySec, pDisk->secBuf, FALSE);

		pDisk->readSec(ulPhySec, pBuf, FALSE);
		pDisk->curActvPhySec = ulPhySec;
   	}
   	
    pBuf += usWordOffset;
    while(wordNum--) *pBuf++ = *pWord++;

	pDisk->flag |= DISK_WRITE_PENDING;

	FAT_unlock(pDisk->lock);
	
	return TRUE;
}

#pragma CODE_SECTION(FAT__readFatWord, ".fat_code")
///
/// Function reads back a word from FAT area. It is the caller's 
/// responsibility to make sure words do not cross sector boundary.
/// 
/// @param ulPhySec
///				physical sector number.
/// @param usWordOffset
///				word offset in sector.
///	@param pWord
///				Word buffer.
/// @param wordNum
///				Number of words to read.
///	@param bByteSwap
///				TRUE if high-low byte is swapped.
///	@param pDisk
///				drive global data structure pointer.
/// @return
///				TRUE if words successuflly read, otherwise FALSE.
///
BOOL	FAT__readFatWord(	unsigned long 	ulPhySec, 
							unsigned short 	usWordOffset,
							unsigned short*	pWord,
							unsigned short	wordNum,
					  		BOOL 			bByteSwap, 
					  		st_FATDISK * 	pDisk)
{
	unsigned short *	pBuf = (unsigned short *) &pDisk->fatSecBuf[0];

	FAT_assert(ulPhySec < pDisk->totalSec16_32, FAT__READFATWORD);
	
	FAT_lock(pDisk->lock2);
	
   	if(ulPhySec != pDisk->curActvFatPhySec) 
   	{
		if(pDisk->flag&DISK_FATWRITE_PENDING)
		{
			pDisk->writeSec(pDisk->curActvFatPhySec, pDisk->fatSecBuf, FALSE);
			pDisk->flag &= ~DISK_FATWRITE_PENDING;
		}

		pDisk->readSec(ulPhySec, pBuf, FALSE);
		pDisk->curActvFatPhySec = ulPhySec;
   	}

   	pBuf += usWordOffset;
	if( FALSE == bByteSwap)	while(wordNum--) *pWord++ = *pBuf++;
	else
	{
		while(wordNum--)
		{
			*pWord = (*pBuf<<8) | ( ((*pBuf)>>8)&0x00ff );
			pWord++;
			pBuf++;
		}
	}

	FAT_unlock(pDisk->lock2);
	
	return TRUE;
}

/*
#pragma CODE_SECTION(FAT__writeFatWord, ".fat_code")
///
/// Function writes a word to FAT area. It is the caller's 
/// responsibility to make sure words do not cross sector boundary.
/// 
/// @param ulPhySec
///				physical sector number.
/// @param usWordOffset
///				word offset in sector.
///	@param pWord
///				Word buffer.
/// @param wordNum
///				Number of words to write.
///	@param pDisk
///				drive global data structure pointer.
/// @return
///				TRUE if successfully written, otherwise FALSE.
///
BOOL FAT__writeFatWord(	unsigned long 	ulPhySec, 
						unsigned short	usWordOffset,
						unsigned short*	pWord,
						unsigned short	wordNum,
						st_FATDISK * 	pDisk)
{
    unsigned short * pBuf = (unsigned short *) &pDisk->fatSecBuf[0];
	
	FAT_assert(ulPhySec < pDisk->totalSec16_32, FAT__WRITEFATWORD);
	FAT_assert(usWordOffset <= 256, FAT__WRITEFATWORD2 );
	
	FAT_lock(pDisk->lock2);
	
    if(ulPhySec != pDisk->curActvFatPhySec) 
    {
		if(pDisk->flag&DISK_FATWRITE_PENDING)
			pDisk->writeSec(pDisk->curActvFatPhySec, pDisk->fatSecBuf, FALSE);
			
	 	pDisk->readSec(ulPhySec, pBuf, FALSE);
		pDisk->curActvFatPhySec = ulPhySec;
    }

	pBuf += usWordOffset;
    while(wordNum--) *pBuf++ = *pWord++;

	pDisk->flag |= DISK_FATWRITE_PENDING;
	
	FAT_unlock(pDisk->lock2);
	
	return TRUE;
}
*/


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
