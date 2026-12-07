/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages hard disk sector reading task.
///
/// <B>REVISION</B>
/// @li 10/08/2003 M.GAO	<br>
///     Initial creation.
/// @li 02/17/2004 M.GAO	<br>
///		Priority-ceiling support on disk access.
/// @li 03/05/2004 M.GAO	<br>
///		Added delayed HDD power control.
/// @li 04/23/2004 M.GAO	<br>
///		Added code to retry before reporting error.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "hdd.h"
#include "hdd_assert.h"
#include "../DCACHE/dcache.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

// bobris: HDD_FAST_POLLS and HDD_MAX_MULTI are in hdd.h (shared with writes).

extern void HDD__readData255(unsigned short * pBuf);	// HDD__readData.asm

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(HDD_readSec, ".hdd_code")
///
/// Function reads back the specified logical sector with disk I/O lock wrapper.
///
/// @param sec
///				logical hard disk sector.
///	@param pBuf
///				sector data buffer pointer.
/// @param swap
///				byte swap cotrol.
///
/// @return
///				TRUE if successfully read, otherwise FALSE.
///
BOOL HDD_readSec(unsigned long sec, unsigned short * pBuf, BOOL swap )
{
	BOOL ret;
	int  pri;
	
	HDD_lock(&pri, 0);
	// bobris: sector cache (unswapped reads only, which is what FAT uses).
	if( (!swap) && DCACHE_read(DCACHE_HDD, sec, pBuf) ) ret = TRUE;
	else
	{
		ret = HDD__rdSec(sec, pBuf, swap);
		if( ret && (!swap) ) DCACHE_fill(DCACHE_HDD, sec, pBuf);
	}
	HDD_unlock(pri, 0);
	
	return ret;
}

#pragma CODE_SECTION(HDD__waitDrq, ".hdd_code")
///
/// bobris: wait until the drive is not busy and requests data. Polls
/// quickly first, then in 100 us steps (same 5 s limit as before).
///
/// @return
///				TRUE if data is ready, FALSE on timeout or drive error.
///
BOOL HDD__waitDrq( void )
{
	unsigned long	delay = 50000;
	unsigned short	spin  = HDD_FAST_POLLS;
	int 			status;

	while(delay)
	{
		status = HDD__readReg( HDD_REG__STATUS );
		if( !(status & HDD_MASK__STATUS_BIT_BSY) )
		{
			if(status & HDD_MASK__STATUS_BIT_DRQ) return TRUE;
			if(status & HDD_MASK__STATUS_BIT_ERR) return FALSE;
		}
		if(spin) spin--;
		else
		{
			SYS_delayMicrosecond(100);
			delay--;
		}
	}
	return FALSE;
}

#pragma CODE_SECTION(HDD_readSecs, ".hdd_code")
///
/// bobris: read several consecutive sectors with one READ SECTORS command
/// (FAT_fread uses this for whole-sector runs). Not cached. Falls back to
/// the original one-sector-at-a-time read on any problem.
///
/// @param sec
///				first logical hard disk sector.
/// @param count
///				number of sectors.
///	@param pBuf
///				data buffer, count*256 words.
///
/// @return
///				TRUE if all sectors were read.
///
BOOL HDD_readSecs(unsigned long sec, unsigned short count, unsigned short * pBuf)
{
	BOOL			ret = TRUE;
	int 			pri;
	unsigned short	done = 0;

	HDD_lock(&pri, 0);

	// The byte-swapping backpack keeps the original path.
	if( (SYS_bkpkType() != BKPK_HDD20) && (count > 1) )
	{
		Hdd.flag &= ~HF_HDDPOWEROFF_PENDING;
		if(Hdd.flag&HF_HDDPOWEROFF)   HDD_setPowerMode(HDD_POWERON, 0);
		else if(Hdd.flag&HF_HDDSLEPT) HDD_setPowerMode(HDD_SOFTRESET, 0);

		while( (done < count) && (HDD__waitReady() == TRUE) )
		{
			unsigned short n = count - done;
			unsigned short ii;
			if(n > HDD_MAX_MULTI) n = HDD_MAX_MULTI;

			HDD__writeReg( HDD_REG__SEC_COUNT, n );
			HDD__writeLBA( sec + done );
			HDD__writeReg( HDD_REG__COMMAND, HDD_CMD__READ_SEC_RETRY );

			for(ii = 0; ii < n; ii++)
			{
				unsigned short * p = pBuf + (unsigned long)(done + ii) * 256;
				if(HDD__waitDrq() == FALSE) break;
				*p = HDD__readReg( HDD_REG__DATA );	// selects the data register
				HDD__readData255(p + 1);
			}
			done += ii;
			if(ii < n)
			{
				// Drive error or timeout mid-command: reset it the same way
				// HDD__waitReady does, then finish sector by sector below.
				HDD__writeReg(HDD_REG__DEVICE_CTRL, 0x0E );
				SYS_delayMicrosecond(5000);
				HDD__writeReg(HDD_REG__DEVICE_CTRL, 0x0A );
				break;
			}
		}
	}

	// Remaining sectors (or everything, for the swapping backpack / one sector).
	for( ; done < count; done++ )
	{
		if(HDD__rdSec(sec + done, pBuf + (unsigned long)done * 256, FALSE) == FALSE) ret = FALSE;
	}

	HDD_unlock(pri, 0);
	return ret;
}


#pragma CODE_SECTION(HDD__readSecsUsb, ".usb_code")	// only used in USB mode (overlay)
///
/// bobris: USB storage reads. Like HDD_readSecs, but unlocked and uncached
/// (as HDD__rdSec, which the USB code used) and with HDD__rdSec's swap
/// argument: up to HDD_MAX_MULTI sectors per READ SECTORS command. The
/// byte-swapping backpack, single sectors and anything after an error take
/// the original sector-by-sector path.
///
BOOL HDD__readSecsUsb(unsigned long sec, unsigned short count, unsigned short * pBuf, BOOL swap)
{
	BOOL			ret = TRUE;
	unsigned short	done = 0;

	if( (SYS_bkpkType() != BKPK_HDD20) && (count > 1) )
	{
		Hdd.flag &= ~HF_HDDPOWEROFF_PENDING;
		if(Hdd.flag&HF_HDDPOWEROFF)   HDD_setPowerMode(HDD_POWERON, 0);
		else if(Hdd.flag&HF_HDDSLEPT) HDD_setPowerMode(HDD_SOFTRESET, 0);

		while( (done < count) && (HDD__waitReady() == TRUE) )
		{
			unsigned short n = count - done;
			unsigned short ii, k;
			if(n > HDD_MAX_MULTI) n = HDD_MAX_MULTI;

			HDD__writeReg( HDD_REG__SEC_COUNT, n );
			HDD__writeLBA( sec + done );
			HDD__writeReg( HDD_REG__COMMAND, HDD_CMD__READ_SEC_RETRY );

			for(ii = 0; ii < n; ii++)
			{
				unsigned short * p = pBuf + (unsigned long)(done + ii) * 256;
				if(HDD__waitDrq() == FALSE) break;
				*p = HDD__readReg( HDD_REG__DATA );	// selects the data register
				HDD__readData255(p + 1);
				if(swap)
					for(k = 0; k < 256; k++)
					{
						unsigned short v = p[k];
						p[k] = (v >> 8) | (v << 8);
					}
			}
			done += ii;
			if(ii < n)
			{
				HDD__writeReg(HDD_REG__DEVICE_CTRL, 0x0E );
				SYS_delayMicrosecond(5000);
				HDD__writeReg(HDD_REG__DEVICE_CTRL, 0x0A );
				break;
			}
		}
	}

	for( ; done < count; done++ )
	{
		if(HDD__rdSec(sec + done, pBuf + (unsigned long)done * 256, swap) == FALSE) ret = FALSE;
	}
	return ret;
}


#pragma CODE_SECTION(HDD__rdSec, ".hdd_code")
///
/// Function reads back the specified logical sector, specified by the FAT file
/// system layer.
///
/// @param sec
///				logical hard disk sector.
///	@param pBuf
///				sector data buffer pointer.
/// @param swap
///				byte swap cotrol.
///
/// @return
///				TRUE if successfully read, otherwise FALSE.
///
BOOL HDD__rdSec(unsigned long sec, unsigned short * pBuf, BOOL swap )
{
	int 			ii;
	unsigned short 	temp;
	int 			status;
	BOOL			ret = FALSE;
	
	// Original design that data store in media are big endian. New disign will store
	// the data to media using PC formate-little endian. The parameter is legacy from
	// original design, to comply with new design, the swap should be treated in opposite way.
	if(SYS_bkpkType() == BKPK_HDD20 )	swap = !swap;
	
	Hdd.flag &= ~HF_HDDPOWEROFF_PENDING;
	if(Hdd.flag&HF_HDDPOWEROFF)   HDD_setPowerMode(HDD_POWERON, 0);
	else if(Hdd.flag&HF_HDDSLEPT) HDD_setPowerMode(HDD_SOFTRESET, 0);

	if(HDD__waitReady() == TRUE)
	{
		unsigned long delay;
		unsigned short retry = 3;
		
		while(1)
		{
			HDD__writeReg( HDD_REG__SEC_COUNT, 1 );
			
			/* Parse Sec LBA and write them into corresponding registers */
			HDD__writeLBA( sec );
			/* send 'Read Sectors' command */
			HDD__writeReg( HDD_REG__COMMAND, HDD_CMD__READ_SEC_RETRY );
			
			// bobris: poll quickly before sleeping (HDD__waitDrq).
			if(HDD__waitDrq() == TRUE) break;
			else if (0 == retry) return FALSE;
			else 
			{
				HDD__waitReady();
				retry--;		
			}
		}
			
		// start reading one sector data to hdd
		if ( swap ) 
		{
			temp = HDD__readReg( HDD_REG__DATA );
			*(pBuf++) = (( temp >> 8 )&0x00ff) | (temp << 8);
		}
		else 
		{
			*(pBuf++) = HDD__readReg( HDD_REG__DATA );
		}
		
	
		if ( swap ) 
		{			
			for ( ii = 2; ii <=256; ii++ ) 
			{
				temp = HDD_CS0;
				*(pBuf++) = (( temp >> 8 )&0x00ff) | (temp << 8);
			}
		}
		else 
		{
			// bobris: assembly loop with the same bus spacing.
			HDD__readData255(pBuf);
		}
		
		ret = TRUE;
	}
	
	return ret;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
