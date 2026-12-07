/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides various HDD register read/write functions.
///
/// <B>REVISION</B>
/// @li 11/01/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "hdd.h"
#include "hdd_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

// bobris port fix: give the IDE address lines time to settle after the
// register select (ATA PIO 0 needs >= 70 ns address setup before the
// read/write strobe). Neuros's old compiler happened to leave ~6 cycles
// here; TI C54x CGT 4.2 puts the select in a branch delay slot and starts
// the data access right after it. 12 cycles = 100 ns at 120 MHz.
#define HDD_ADDR_SETUP()	{ asm(" RPT #11"); asm(" NOP"); }

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(HDD__readReg, ".hdd_code")
///
/// Function reads HDD register.
///
/// @param reg
///			Register.
/// @return
///			Register value.
short HDD__readReg( unsigned short reg )
{
	int HD_reg = 0xfff8;

	HD_reg &= HDD_REGSEL;
	HD_reg |= reg;
	HDD_REGSEL = HD_reg;
	HDD_ADDR_SETUP();
	
	if ( reg &  CHIP_SEL1 )	return(	HDD_CS1);
	else					return(	HDD_CS0);
}


#pragma CODE_SECTION(HDD__writeReg, ".hdd_code")
///
/// Function writes HDD register.
///
/// @param reg
///			Register.
/// @param val
///			Value to write.
void HDD__writeReg( unsigned short reg, short val )
{
	int HD_reg = 0xfff8;
	HD_reg &= HDD_REGSEL;
	HD_reg |= reg;
	HDD_REGSEL = HD_reg;
	HDD_ADDR_SETUP();

	
	if ( reg & CHIP_SEL1)
	{
		HDD_CS1 = val;
	}
	else
	{
		HDD_CS0 = val;
	}
}

#pragma CODE_SECTION(HDD__writeLBA, ".hdd_code")
///
/// Function reads back the specified page/sector.
/// 
/// @param Sec
///			LBA sector.
///
void HDD__writeLBA( ULONG Sec )
{
	/* Parse Sec LBA and write them into corresponding registers */
	HDD__writeReg( HDD_REG__SEC_NUMBER, (unsigned char)(Sec & 0x000000FF) );
	HDD__writeReg( HDD_REG__CYLINDER_LOW, (unsigned char)((Sec >> 8) & 0x000000FF) );
	HDD__writeReg( HDD_REG__CYLINDER_HIGH, (unsigned char)((Sec >> 16) & 0x000000FF) );
	HDD__writeReg( HDD_REG__DEVICE_HEAD, (unsigned char)(0xE0 | ((Sec >> 24) & 0x0000000F) ) );
}


#pragma CODE_SECTION(HDD__regBitTest, ".hdd_code")
///
/// Function tests bits defined by mask variable in Error register.
/// 
/// @param reg
///			HDD register.
/// @param mask
///			Bit mask.
/// @return
///			If any tested bits are 1s return TRUE. If all tested bits are 0s
/// 		return FALSE.
///
BOOL HDD__regBitTest( unsigned short reg, unsigned char mask )
{
	short temp;

	temp = HDD__readReg( reg );

	if ( (temp & mask) == 0 ) 	return ( FALSE );
	else 						return ( TRUE );
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
