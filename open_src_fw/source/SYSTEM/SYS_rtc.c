/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides system RTC support.
///
/// <B>REVISION</B>
/// @li 11/20/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "sys_hardware.h"
#include "sys_main.h"
#include "rtc_inc.h" 
#include "../message/message.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
#define HIBYTE_3(x) 	((((x)>>4)&0x07))
#define HIBYTE_2(x) 	((((x)>>4)&0x03))
#define HIBYTE_1(x) 	((((x)>>4)&0x01))
#define HIBYTE(x)		((((x)>>4)&0x0f))
#define LOBYTE(x)		(((x)&0x0f))

/*-- STATIC DATA ------------------------------------------------------------*/
static int RTC_Control1 = 0;
static int RTC_Control2 = 0;

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(SYS_rtcIsr, ".saram0_3_resident")
///
/// Function serves as the real time clock isr.
///
void SYS_rtcIsr( void ) 
{   
	mMSG_send(sysMsgQ, SYS_MSG_ID, SRTC_UPDT, DONTCARE, 0);
}

#pragma CODE_SECTION(RTC_control, ".sram0_resident")
///
/// This function will set or reset a particular bit(s) in the control registers
/// of the RTC.  There are three commands.
/// RTC_INIT, RTC_SET and RTC_RESET.  RTC_INIT must first be done at system
/// startup to bring a copy of the both registers so that they can be worked on.
///
/// @param Action
///			command ID.
/// @param Reg1
///			Control register 1 value.
/// @param Reg2
///			Control register 2 value.
///
void RTC_control(int Action, int Reg1, int Reg2)
{
	switch (Action)
	{
		default:
		case RTC_INIT:
			RTC_Control1 = RTC__spi(RTC_SPIRD, CONTROL1_ADDR + RTCRD);
			RTC_Control2 = RTC__spi(RTC_SPIRD, CONTROL2_ADDR + RTCRD);
			break;
			
		case RTC_ON:
			RTC_Control1 |= Reg1;
			RTC_Control2 |= Reg2;
			RTC__spi(RTC_SPIWR, (ULONG)RTC_Control1*256 + CONTROL1_ADDR + RTCWR);
			RTC__spi(RTC_SPIWR, (ULONG)RTC_Control2*256 + CONTROL2_ADDR + RTCWR);
			break;
			
		case RTC_OFF:
			RTC_Control1 &= (0xffff ^Reg1);
			RTC_Control2 &= (0xffff ^Reg2);
			RTC__spi(RTC_SPIWR, (ULONG)RTC_Control1*256 + CONTROL1_ADDR + RTCWR);
			RTC__spi(RTC_SPIWR, (ULONG)RTC_Control2*256 + CONTROL2_ADDR + RTCWR);
			break;			
	}
}


#pragma CODE_SECTION(RTC_setTime, ".sram0_resident")
///
/// This function will fill the time registers with the contents of a time structure.
///
/// @param pTime
///			Time structure pointer.
///
void RTC_setTime(st_TIME *pTime)
{
	RTC__spi(RTC_SPIWR, (ULONG)pTime->Second*256 +SECOND_ADDR + RTCWR);
	RTC__spi(RTC_SPIWR, (ULONG)pTime->Minute*256 +MINUTE_ADDR + RTCWR);
	RTC__spi(RTC_SPIWR, (ULONG)pTime->Hour*256 +HOUR_ADDR + RTCWR);
	RTC__spi(RTC_SPIWR, (ULONG)pTime->Weekday*256 +WEEKDAY_ADDR + RTCWR);
	RTC__spi(RTC_SPIWR, (ULONG)pTime->Day*256 +DAY_ADDR + RTCWR);
	RTC__spi(RTC_SPIWR, (ULONG)pTime->Month*256 +MONTH_ADDR + RTCWR);
	RTC__spi(RTC_SPIWR, (ULONG)pTime->Year*256 +YEAR_ADDR + RTCWR);	
}


#pragma CODE_SECTION(RTC_readTime, ".sram0_resident")
///
/// This function reads the time registers and fill a time structure.
///
/// @param pTime
///			Time structure pointer.
///
void RTC_readTime(st_TIME *pTime)
{
	pTime->Second  = RTC__spi(RTC_SPIRD,SECOND_ADDR + RTCRD); 
	pTime->Minute  = RTC__spi(RTC_SPIRD,MINUTE_ADDR + RTCRD); 
	pTime->Hour    = RTC__spi(RTC_SPIRD,HOUR_ADDR + RTCRD); 
	pTime->Weekday = RTC__spi(RTC_SPIRD,WEEKDAY_ADDR + RTCRD); 
	pTime->Day     = RTC__spi(RTC_SPIRD,DAY_ADDR + RTCRD); 
	pTime->Month   = RTC__spi(RTC_SPIRD,MONTH_ADDR + RTCRD); 
	pTime->Year    = RTC__spi(RTC_SPIRD,YEAR_ADDR + RTCRD); 

	// Verify time structure.
	if( (HIBYTE_3(pTime->Second) > 5) || (LOBYTE(pTime->Second) > 9) )
		pTime->Second = 0x30;
	
	if( (HIBYTE_3(pTime->Minute) > 5) || (LOBYTE(pTime->Minute) > 9) )
		pTime->Minute = 0x30;
	
	if( (HIBYTE_2(pTime->Hour) > 2) || (LOBYTE(pTime->Hour) > 9) ||
		 ((HIBYTE_2(pTime->Hour) == 2)&&(LOBYTE(pTime->Hour) > 3) ) )
		pTime->Hour = 0x03;
	
	if( (HIBYTE_2(pTime->Day) > 3) || (LOBYTE(pTime->Day) > 9) ||
		 ((pTime->Day & 0x3F) == 0) ||
		 ((HIBYTE_2(pTime->Day) == 3)&&(LOBYTE(pTime->Day) > 1) ) )
		pTime->Day = 0x18;
	
	if( (HIBYTE_1(pTime->Month) > 1) || (LOBYTE(pTime->Month) > 9) ||
		 ((pTime->Month & 0x1F) == 0) ||
		 ((HIBYTE_1(pTime->Month) == 1)&&(LOBYTE(pTime->Month) > 2) ) )
		pTime->Month = 0x05;

	if( (HIBYTE(pTime->Year) > 9) || (LOBYTE(pTime->Year) > 9) )
		pTime->Year = 0x00;
}

#ifdef ALARM_SUPPORT
#pragma CODE_SECTION(RTC_setAlarm, ".sram0_resident")
///
/// This function sets the alarm registers.
///
/// @param pAlarm
///			Alarm structure pointer.
///
void RTC_setAlarm(st_ALARM *pAlarm)
{
	/* Set AE bit to 1 (don't care condition) */
	RTC__spi(RTC_SPIWR, (ULONG)pAlarm->Day*256 + DAY_ALARM_ADDR + RTCWR);
	RTC__spi(RTC_SPIWR, (ULONG)pAlarm->Minute*256 + MINUTE_ALARM_ADDR + RTCWR);
	RTC__spi(RTC_SPIWR, (ULONG)pAlarm->Hour*256 + HOUR_ALARM_ADDR + RTCWR);
	RTC__spi(RTC_SPIWR, (ULONG)pAlarm->Weekday*256 + WEEKDAY_ALARM_ADDR + RTCWR);
	
	// Now clear the AF and wait for an alarm.
	RTC_control(RTC_OFF, RTC_AF, 0);
}

#pragma CODE_SECTION(RTC_readAlarm, ".sram0_resident")
///
/// This function reads the alarm registers.
///
/// @param pAlarm
///			Alarm structure pointer.
///
void RTC_readAlarm(st_ALARM *pAlarm)
{
	pAlarm->Minute = RTC__spi(RTC_SPIRD, MINUTE_ALARM_ADDR + RTCRD);
	pAlarm->Hour   = RTC__spi(RTC_SPIRD, HOUR_ALARM_ADDR + RTCRD);
	pAlarm->Weekday= RTC__spi(RTC_SPIRD, WEEKDAY_ALARM_ADDR + RTCRD);
	pAlarm->Day    = RTC__spi(RTC_SPIRD, DAY_ALARM_ADDR + RTCRD);
}
#endif // ALARM_SUPPORT


#pragma CODE_SECTION(RTC_INT2BCD, ".sram0_resident")
///
/// This function takes an integer and converts it to a BCD number
///
/// @param intVal
///			Integer value.
/// @return
////		Corresponding BCD value.
int RTC_INT2BCD(int intVal)
{
	int INT2BCD_Data[ ] = {80,40,20,10};
	int i;
	int val = 0;

	for (i = 0; i < sizeof(INT2BCD_Data); i++)
	{
		val = val << 1;
		if (intVal >= INT2BCD_Data[i])
		{
			val |= 1;
			intVal = intVal % INT2BCD_Data[i];
		}
	}
	val = (val*16)+intVal;	
	return(val);
}


#pragma CODE_SECTION(RTC_BCD2INT, ".sram0_resident")
///
/// This function takes BCD number and type and converts it to an integer.
///
/// @param type
///			BCD number type, year, month, hour etc.		
/// @param intVal
///			Integer BCD value.
/// @return
////		Corresponding integer value.
///
int RTC_BCD2INT(int Type, int bcd)
{
	int val = 0;
	switch(Type)
	{
		case YEAR:
			if (bcd & 128) val += 80;
		case SECOND:
		case MINUTE:
			if (bcd & 64) val += 40;
		case HOUR:
		case DAY:
			if (bcd & 32) val += 20;
		case MONTH:
			if (bcd &16) val += 10;
			val+= (bcd & 15);		
			break;
		case WEEKDAY:
			switch (bcd)
			{
				default:
				case 1:
					val = 0;
					break;
				case 2:
					val = 1;
					break;
				case 4:
					val = 2;
					break;
				case 8:
					val = 3;
					break;
				case 16:
					val = 4;
					break;
				case 32:
					val = 5;
					break;
				case 64:
					val = 6;
					break;
			}
			break;
		default:
			val = -1;
			break;
	}
	return(val);
}


#pragma CODE_SECTION(RTC_init, ".sram0_resident")
///
/// Function initialized the RTC chip.
///
void RTC_init( void ) 
{
	/* Disable INT2. */
	IMR &= ~EXT2_INT;
	
	/* Disable frequency output on INTN. */
	RTC__spi(RTC_SPIWR, OUTPUT_FREQ_ADDR + RTCWR);
	
	// Set up source clock and timer register to generate 
	// interrupt every minute. 
	RTC__spi(RTC_SPIWR, 0xA000+CYCLE_FREQ_ADDR + RTCWR);
	RTC__spi(RTC_SPIWR, 0x1E00+INTERVAL_ADDR + RTCWR);

	/* Read back copy of RTC control registers. */
	RTC_control(RTC_INIT, 0, 0);
	
	/* Clear AIE, AF, and TF. */
#ifdef ALARM_SUPPORT
	RTC_control(RTC_OFF, RTC_TF, RTC_HOLD);	
	//RTC_control(RTC_OFF, RTC_TF+RTC_AF, RTC_HOLD);	
#else	
	RTC_control(RTC_OFF, RTC_AIE+RTC_AF+RTC_TF, RTC_HOLD);
#endif

	/* Set to enbale timer interrupt. */
	RTC_control(RTC_ON, RTC_TITP+RTC_TIE, 0);

#ifdef ALARM_SUPPORT
	RTC_control(RTC_ON, RTC_AIE, 0); // 
#endif

	/* Enable DSP interrupt 2. */
	IFR |= EXT2_INT;
	IMR |= EXT2_INT;
}

#define _RTC_DELAY 8
#pragma CODE_SECTION(RTC__spi, ".sram0_resident")
// Function writes to RTC through SPI interface.
USHORT RTC__spi(USHORT mode, ULONG lData)
{
	unsigned short i;
	unsigned short iTmp;
	unsigned short retData;

	SPI_lock(SYS_FOREVER);
		
	// clear the clock.  All data is latched in on the rising edge.
	iTmp = SPI_CLK;		 
	
	RTC_EN = 0x0;	// turn on RTC CE
	SYS_delayMicrosecond(_RTC_DELAY);				

	// regardless of whether reading or writing to RTC, the data should include
	// at least 8-bits.  The least significant nybble will contain the mode (03h for write
	// or 0ch for read).  The next four bits will be the address of the register
	// to be read or written to.  If writing, the next 8 bits will be the data for that
	// register to be written.
	for (i = 0; i < 8; i++)
	{
		iTmp = SPI_CLK;
		if (lData & 0x1) SPI_DATA = 0x0;
		else
		{
			iTmp = SPI_DATA;
		}
		SYS_delayMicrosecond(_RTC_DELAY);
		lData = lData >> 1;
		SPI_CLK = 0x0;
		SYS_delayMicrosecond(_RTC_DELAY);
	}
				
	// this is new code to add another transition on
	// the RTC_CE so that the desired read data can be written
	// and transferred into the shift register of the pSoC SPI
	// module
	iTmp = SPI_CLK;		// 7/3/03, TMJ
	i = SPI_DATA;		// make sure spi_data is high-impedance.
	switch (SYS_rtcType())
	{
		case RTC_SM8578BV:
		default:
			break;
		case RTC_PSOC:
			iTmp = RTC_EN;
			SYS_delayMicrosecond(150);
			RTC_EN = 0;
			SYS_delayMicrosecond(_RTC_DELAY);
			break;
	}
				
	if(RTC_SPIRD == mode)
	{
		retData = 0;
		for (i = 0; i < 8; i++)
		{
			iTmp = SPI_DATA;		// set SPI_DATA to input
			SPI_CLK = 0x0;
			SYS_delayMicrosecond(_RTC_DELAY);
			iTmp = (SPI_DATA)&1;
			retData >>= 1;
			if (iTmp)	retData |= 128;
			iTmp = SPI_CLK;
			SYS_delayMicrosecond(_RTC_DELAY);
		}
	}
	else
	{
		for (i = 0; i < 8; i++)
		{
			iTmp = SPI_CLK;
			if (lData & 0x1) SPI_DATA = 0x0;
			else iTmp = SPI_DATA;
			lData = lData >> 1;
			SYS_delayMicrosecond(_RTC_DELAY);
			SPI_CLK = 0x0;
			SYS_delayMicrosecond(_RTC_DELAY);
		}
	}

	// clear SPI clock 
	iTmp = SPI_CLK;			
		
	// clear the DATA line, set to input.
	iTmp = SPI_DATA;
	
	switch (SYS_rtcType())
	{
		case RTC_SM8578BV:
		default:
			iTmp = RTC_EN;			// clear RTC enable.
			break;

		case RTC_PSOC:
			iTmp = RTC_EN;
			SYS_delayMicrosecond(200);
			break;
	}
		
	SPI_unlock();
		
	return retData;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
