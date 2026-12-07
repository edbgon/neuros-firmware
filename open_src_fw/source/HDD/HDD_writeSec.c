/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages hard disk sector writing task.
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

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(HDD_writeSecs, ".hdd_code")
///
/// bobris: write several consecutive sectors with one WRITE SECTORS command
/// (FAT_fwrite uses this for whole-sector runs). Mirrors HDD_readSecs: the
/// byte-swapping backpack and single sectors keep the original path, and
/// after an error the drive is reset and the rest is written sector by
/// sector. The data loop stays in C here, keeping the original port spacing.
///
BOOL HDD_writeSecs(unsigned long sec, unsigned short count, unsigned short * pBuf)
{
	BOOL			ret = TRUE;
	int 			pri;
	unsigned short	done = 0;
	unsigned short	ii, k;

	HDD_lock(&pri, 0);
	for(ii = 0; ii < count; ii++) DCACHE_forget(DCACHE_HDD, sec + ii);

	if( (SYS_bkpkType() != BKPK_HDD20) && (count > 1) )
	{
		Hdd.flag &= ~HF_HDDPOWEROFF_PENDING;
		if(Hdd.flag&HF_HDDPOWEROFF)   HDD_setPowerMode(HDD_POWERON, 0);
		else if(Hdd.flag&HF_HDDSLEPT) HDD_setPowerMode(HDD_SOFTRESET, 0);

		while( (done < count) && (HDD__waitReady() == TRUE) )
		{
			unsigned short n = count - done;
			if(n > HDD_MAX_MULTI) n = HDD_MAX_MULTI;

			HDD__writeReg( HDD_REG__SEC_COUNT, n );
			HDD__writeLBA( sec + done );
			HDD__writeReg( HDD_REG__COMMAND, HDD_CMD__WRITE_SEC_RETRY );

			for(ii = 0; ii < n; ii++)
			{
				unsigned short * p = pBuf + (unsigned long)(done + ii) * 256;
				if(HDD__waitDrq() == FALSE) break;
				HDD__writeReg( HDD_REG__DATA, *p );	// selects the data register
				// 4 NOPs keep at least the spacing of the original loop below
				// (the firmware sets no ATA transfer mode; spacing is the timing).
				for(k = 1; k < 256; k++)
				{
					HDD_CS0 = p[k];
					asm(" nop"); asm(" nop"); asm(" nop"); asm(" nop");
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
		if(HDD__wrSec(sec + done, pBuf + (unsigned long)done * 256, FALSE) == FALSE) ret = FALSE;
	}

	HDD_unlock(pri, 0);
	return ret;
}

#pragma CODE_SECTION(HDD__writeSecsUsb, ".usb_code")	// only used in USB mode (overlay)
///
/// bobris: USB storage writes. Like HDD_writeSecs, but unlocked (as
/// HDD__wrSec, which the USB code calls) and with HDD__wrSec's swap
/// argument, so up to HDD_MAX_MULTI sectors from the PC go in one WRITE
/// SECTORS command instead of one command each (single sectors are very
/// slow on flash-based drives). The byte-swapping backpack, single sectors
/// and anything after an error take the original sector-by-sector path.
///
BOOL HDD__writeSecsUsb(unsigned long sec, unsigned short count, unsigned short * pBuf, BOOL swap)
{
	BOOL			ret = TRUE;
	unsigned short	done = 0;
	unsigned short	ii, k;

	if( (SYS_bkpkType() != BKPK_HDD20) && (count > 1) )
	{
		Hdd.flag &= ~HF_HDDPOWEROFF_PENDING;
		if(Hdd.flag&HF_HDDPOWEROFF)   HDD_setPowerMode(HDD_POWERON, 0);
		else if(Hdd.flag&HF_HDDSLEPT) HDD_setPowerMode(HDD_SOFTRESET, 0);

		while( (done < count) && (HDD__waitReady() == TRUE) )
		{
			unsigned short n = count - done;
			if(n > HDD_MAX_MULTI) n = HDD_MAX_MULTI;

			HDD__writeReg( HDD_REG__SEC_COUNT, n );
			HDD__writeLBA( sec + done );
			HDD__writeReg( HDD_REG__COMMAND, HDD_CMD__WRITE_SEC_RETRY );

			for(ii = 0; ii < n; ii++)
			{
				unsigned short * p = pBuf + (unsigned long)(done + ii) * 256;
				if(HDD__waitDrq() == FALSE) break;
				if(swap)
				{
					unsigned short v = p[0];
					HDD__writeReg( HDD_REG__DATA, (v >> 8) | (v << 8) );
					for(k = 1; k < 256; k++)
					{
						v = p[k];		// read once (see HDD__wrSec's swap loop)
						HDD_CS0 = (v >> 8) | (v << 8);
						asm(" nop"); asm(" nop"); asm(" nop"); asm(" nop");
					}
				}
				else
				{
					HDD__writeReg( HDD_REG__DATA, p[0] );
					for(k = 1; k < 256; k++)
					{
						HDD_CS0 = p[k];
						asm(" nop"); asm(" nop"); asm(" nop"); asm(" nop");
					}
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
		if(HDD__wrSec(sec + done, pBuf + (unsigned long)done * 256, swap) == FALSE) ret = FALSE;
	}
	return ret;
}

#pragma CODE_SECTION(HDD_writeSec, ".hdd_code")
///
/// Function writes to the logical sector with disk I/O lock wrapper.
///
/// @param sec
///				logical hard disk sector.
///	@param pBuf
///				sector data buffer pointer.
/// @param swap
///				byte swap cotrol.
///
/// @return
///				TRUE if successfully written, otherwise FALSE.
///
BOOL HDD_writeSec( unsigned long sec, unsigned short * pBuf, BOOL swap )
{
	BOOL	ret;
	int     pri;
	
	HDD_lock(&pri, 0);
	DCACHE_forget(DCACHE_HDD, sec);		// bobris: keep the sector cache coherent
	ret = HDD__wrSec(sec, pBuf, swap);
	HDD_unlock(pri, 0);
	
	return ret;
}


#pragma CODE_SECTION(HDD__wrSec, ".hdd_code")
///
/// Function writes to the logical sector, which is specified by the FAT file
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
///				TRUE if successfully written, otherwise FALSE.
///
BOOL HDD__wrSec( unsigned long sec, unsigned short * pBuf, BOOL swap )
{
	int 	ii;
	int 	status;
	BOOL	ret = FALSE;

	// Original design that data store in media are big endian. New disign will store
	// the data to media using PC formate-little endian. The parameter is legacy from
	// original design, to comply with new design, the swap should be treated in opposite way.
	if(SYS_bkpkType() == BKPK_HDD20 )	swap = !swap;

	Hdd.flag &= ~HF_HDDPOWEROFF_PENDING;
	if(Hdd.flag&HF_HDDPOWEROFF)   HDD_setPowerMode(HDD_POWERON, 0);
	else if(Hdd.flag&HF_HDDSLEPT) HDD_setPowerMode(HDD_SOFTRESET, 0);
	
	if(HDD__waitReady() == TRUE)
	{	
		unsigned short retry = 3;
		
		while(1)
		{
			HDD__writeReg( HDD_REG__SEC_COUNT, 1 );
			
			/* Parse Sec LBA and write them into corresponding registers */
			HDD__writeLBA( sec );
			
			/* send 'Write Sectors' command */
			HDD__writeReg( HDD_REG__COMMAND, HDD_CMD__WRITE_SEC_RETRY );
			
			// bobris: poll quickly before sleeping (HDD__waitDrq, also used by
			// reads); gives up early on a drive error instead of after 5 s.
			if(HDD__waitDrq() == TRUE) break;
			else if (0 == retry) return FALSE;
			else 
			{
				HDD__waitReady();
				retry--;		
			}
		}		
	
		// start writing one sector data to hdd
		if ( swap ) 
		{
			HDD__writeReg( HDD_REG__DATA, (( *pBuf >> 8 )&0x00ff) | (*pBuf << 8) );
			pBuf ++;
		}
		else
		{
			HDD__writeReg( HDD_REG__DATA, *(pBuf++) );
		}
	
		if ( swap ) 
		{	
			for ( ii = 2; ii <=256; ii++ ) 
			{
				HDD_CS0 = (( *pBuf >> 8 )&0x00ff) | ( *pBuf << 8);
				pBuf++;
			}
		}
		else 
		{
			for ( ii = 2; ii <=256; ii++ )
				HDD_CS0 = *(pBuf++);
		}
		
		ret = TRUE;
	}
	
	return ret;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
