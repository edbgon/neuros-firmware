/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides battery monitor task handle.
///
/// <B>REVISION</B>
/// @li 09/26/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/29/2004 M.GAO	<br>
///		Added battery voltage display hidden feature.
/// @li 02/01/2004 M.GAO	<br>
///		Always blink battery when it is low.
///		Set system level low battery flag.
/// @li 02/08/2004 M.GAO	<br>
///		Power plug/unplug messages can not be thrown away when message queue
///		is full.
/// @li 03/08/2004 M.GAO	<br>
///		Battery calibration code needs to access battery data.
///	@li 04/30/2004 M.GAO	<br>
///		Force to shut down if battery is too low even with the power plugged.
/// @li 05/07/2004 M.GAO	<br>
///		Adjust battery level definition to make sure battery icon blink
///		before reporting low battery.
/// @li 06/03/2004 M.GAO	<br>
///		Make low battery threshold adjustable for HDD backpack.
///
/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../system/sys_main.h"
#include "../system/rtc_inc.h"
#include "../system/sys_hiddenfeature.h"
#include "../generic/eeprom.h"
#include "../message/message.h"
#include "battery.h"
#include "battery_assert.h"


/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
#define BAT_INT	0x100	/* Interrupt bit for #INT3 */
#define BAT_AVG		10	/* number of battery monitor intervals to average over */
#define BAT_LOWTIME	10	/* sets the amount of time that the device must determine that batlow
						 * is low (without going high) in order to send a shut down event
						 * to the UI */

// The low vaotage level = 3.6V * 4096
#define LOW_VOLTAGE		0x3999
int lowVoltage;
static BOOL batTextShown = FALSE;	// bobris: voltage/percent drawn instead of the icon
int BAT_rawVoltage = 0;				// bobris: reading before the Battery Cal correction
int BAT_rawSmooth = 0;				// bobris: ~8 s average of it (Battery Cal captures this)
static long batRawSmooth = 0;		// bobris: BAT_rawSmooth * 16
int BAT_smoothVoltage = 0;			// bobris: ~8 s running average of CurVoltage, for the text display
static long batSmooth = 0;			// bobris: BAT_smoothVoltage * 16
int BAT_slowVoltage = 0;			// bobris: ~30 s running average, for the percent
static long batSlow = 0;			// bobris: BAT_slowVoltage * 64

// Changed to 3.4V. = 3.4 * 4096.
//#define LOW_VOLTAGE		0x3666
// Changed again, to 3.50V = 3.50*4096
//#define LOW_VOLTAGE 0x38CD
#define FORCE2SHUTDOWN_VOLTAGE		0x34CC
						 
static int _setBatlevel(int);
static void _batCalculate(void);
static int _readBatLow(int);
static int _USB20_readBatLow(int);
static int _USB11_readBatLow(void); 
static void _batMsg(int);

/*-- STATIC DATA ------------------------------------------------------------*/
st_BATTERY BatteryData;
static unsigned int Delta[BAT_AVG]; //array of timer deltas for which to average over.
static unsigned int *pDelta;		// pointer to delta 
static unsigned int OldTime;
static unsigned int DeltaAvg;

/*-- GLOBAL DATA ------------------------------------------------------------*/
extern UINT16 TIM_resolution;

// Battery levels for 2, NiMH batteries
// the battery voltages listed are for two, 1500 mAh NiMH batteries.
const st_BATLEVEL BatLevels[] =
{
	{0x7fff, 0}, // This is the catch all just to force a message to generate at startup.
	//   0, no bar, blink.
	//   1, no bar.
	//   2, one bar.
	//   3, two bars.
	// >=4, full
	{0x3800, 0},
	{0x2b31, 5}, 	// 2.7
	{0x29d0, 4}, 	// 2.614
	{0x2874, 4}, 	// 2.529
	{0x2714, 3}, 	// 2.443
	{0x25b4, 2}, 	//2.357
	{0x2458, 2}, 	// 2.272
	{0x22f7, 1}, 	// 2.1858
	{0x2198, 0}, 	// 2.100
	{0x0000, 0}		// end of table.
};
 
const st_BATLEVEL LiIonVoltage[] = 
{
	#if 1
	{0x7fff, 0},
	{0x4052, 5},
	{LOW_VOLTAGE + 1538, 4},
	{LOW_VOLTAGE + 1333, 4},
	{LOW_VOLTAGE + 1128, 3},
	{LOW_VOLTAGE + 923, 3},
	{LOW_VOLTAGE + 718, 2},
	{LOW_VOLTAGE + 514, 2},
	{LOW_VOLTAGE + 309, 1},
	{LOW_VOLTAGE + 125, 0},
	{0x0000, 0}
	#else
	{0x7fff, 0},
	{0x4052, 5},
	{0x4029, 4},
	{0x3d71, 4},
	{0x3bae, 3},
	{0x3a77, 3},
	{0x3a0c, 2},
	{0x39a2, 2},
	{0x3937, 1},
	{0x38cd, 0},
	{0x0000, 0}
	#endif
};

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(BAT_init, ".sram0_resident")
///
/// Function initializes the battery monitor controls.
///
void BAT_init( void )
{
	int i;
	int BatType;
	register volatile unsigned int *pPortSubAddr;
	register volatile unsigned int *pPortSubData; 
	
/* #BATLEVEL is connected to #INT3 and BFSX2 of the DSP.  #BATLOW, which
   measures the cutoff voltage for the battery set at 2.0V for the AAx2, NiMH
   battery units.  1V/battery is pretty much the lowest operational voltage
   for NiMH batteries and although the unit should be able to start up at this
   voltage, it should shut itself down.
 */
 	BAT_setLowThreshold(LOW_VOLTAGE);
 	
	BatteryData.Flags = 0;
	
	_setBatlevel(1);	// set battery level to high
	
	BatType = (SYS_isHDDpresent())? LIION_2000:NIMH_2AA_1500;

	BatteryData.CurLevel = 0;
	
	pDelta = &Delta[0];
	for (i = 0; i < BAT_AVG; i++) *pDelta++ = 0;
	pDelta = &Delta[0];
	
	// Default coefficients
	BatteryData.Coeff1 = 0x316f;		//' 3.08969*4096
	BatteryData.Coeff2 = -0x0b06;		//' -0.68906*4096
	
	/*switch (BatType)
	{
		default:
		case NIMH_2AA_1500:
			BatteryData.MaxVoltage = 0x3000;		// 3.0V
			BatteryData.Capacity = 1500;			// 1500mAh
			break;
					
		case LIION_2000:
			BatteryData.MaxVoltage = 0x432f;		// 4.2V
			BatteryData.Capacity = 2000;			// 2000mAh
			break;
	}*/
			
	BatteryData.BatLowTime = BAT_LOWTIME;

	/*
	// Read DR_STAT to determine the level of the bat_low input
	// Get the Sub-address register address.
	pPortSubAddr = (unsigned int*)MCBSP_SPSA_ADDR(1);
	// Get the Sub-address Data register address. 
	pPortSubData = (unsigned int*)MCBSP_SPAD_ADDR(1);
	*pPortSubAddr = MCBSP_SPCR1_SUBADDR;
	*pPortSubData &= ~MASK_BIT(RRST);
	*pPortSubAddr = MCBSP_PCR_SUBADDR;
	*pPortSubData |= MASK_BIT(RIOEN);
	*/

	BAT_calibrate();

	IMR |= BAT_INT;				// enable interrupt
	IFR |= BAT_INT;				// clear pending BATLEVEL interrupts

	BatteryData.Flags |= BAT_INITIALIZED;
}

#pragma CODE_SECTION(BAT_main, ".saram0_3_resident")
///
/// Function serves as battery monitor task handle. This will update the 
/// battery structure accordingly and the results can be pulled from this structure.
/// 
void BAT_main( void )
{	
   	SYS_plugSenseDet();
   	BAT_stackassert(BAT_MAIN);

	// Now, there's really not reason to calculate the average and voltage
	// more than every 0.5 seconds.  Therefore, only calculate the voltage 
	// and ultimately update the display when bat_swi.c tells us to
	// (i.e. pDelta = &BatteryData.Delta[0];		
	if (pDelta == &Delta[0])
	{
		_batCalculate();
		// bobris: smoothed voltage for Xtra Gear > Battery = Voltage/Percent.
		// Every 0.5 s: s += v - s/16 (time constant ~8 s). The raw reading
		// moves by a few hundredths with noise and load (disk, decoding),
		// which is several percent on the flat part of a Li-ion curve.
		if(0 == batSmooth) batSmooth = (long)BatteryData.CurVoltage << 4;
		else batSmooth += (long)BatteryData.CurVoltage - (batSmooth >> 4);
		BAT_smoothVoltage = (int)(batSmooth >> 4);
		if(0 == batRawSmooth) batRawSmooth = (long)BAT_rawVoltage << 4;
		else batRawSmooth += (long)BAT_rawVoltage - (batRawSmooth >> 4);
		BAT_rawSmooth = (int)(batRawSmooth >> 4);
		// Slower one (time constant ~32 s) for the percent: under normal
		// use the cell sags and recovers by ~0.15 V, which is ~40 points.
		if(0 == batSlow) batSlow = (long)BatteryData.CurVoltage << 6;
		else batSlow += (long)BatteryData.CurVoltage - (batSlow >> 6);
		BAT_slowVoltage = (int)(batSlow >> 6);
		if(SYS_HF_battery())
		{
			BatteryData.Flags |= BAT_HIDDENFEATURE;
			mMSG_send(sysMsgQ, SYS_MSG_ID, SBATLEVEL_UPDT, 0x1234, 0);
		}
		else if(!SYS_isBatteryIcon() && !SYS_isPowerPlugged())
		{
			// bobris: Xtra Gear > Battery = Voltage/Percent. While the
			// charger is plugged in the 2.23 charge animation shows instead.
			batTextShown = TRUE;
			mMSG_send(sysMsgQ, SYS_MSG_ID, SBATLEVEL_UPDT, BAT_TEXT_UPDT, 0);
		}
		else if(batTextShown)
		{
			// Back to the icon: make the level code resend it.
			batTextShown = FALSE;
			BatteryData.Flags |= BAT_HIDDENFEATURE_EXIT;
		}
		else if(BatteryData.Flags & BAT_HIDDENFEATURE)
		{
			BatteryData.Flags |= BAT_HIDDENFEATURE_EXIT;
			BatteryData.Flags &= ~BAT_HIDDENFEATURE;
		}
	}
		
	// Initiate another measurement
	OldTime = TIM;
	_setBatlevel(0);			// set battery level to input
}


#pragma CODE_SECTION(BAT_monitorIsr, ".saram0_3_resident")
///
/// Battery monitor hardware ISR.
///
void BAT_monitorIsr( void )
{
	unsigned int delta;
	unsigned int curTime;
	
	curTime = TIM;
	
	// Check for wrap around.
	if (OldTime >= curTime)
	{
		delta = OldTime - curTime;
	}
	else
	{
		// Compensate for wrap around. Timer starts at PRD, 
		// counts down to zero, then wraps
		// back to PRD.  Don't want a negative number 
		// (or a wrapped negative number).
		delta = OldTime + PRD - curTime;
	}
	
	*pDelta++ = delta;
	if(pDelta == &Delta[BAT_AVG]) pDelta = &Delta[0];
	
	// set battery level to high
	_setBatlevel(1);			
}


#pragma CODE_SECTION(BAT_low, ".saram0_3_resident")
///
/// Battery low hardware interrupt handle.
///
void BAT_low( void )
{

}

#pragma CODE_SECTION(BAT_deltaAvg, ".sram0_resident")
///
/// Return current battery average data.
///
/// @return
///			Current battery average data in terms of time resolution.
///
unsigned long BAT_deltaAvg(void)
{
	return ((UINT32)TIM_resolution*(UINT32)DeltaAvg);
}

#pragma CODE_SECTION(BAT_calibrate, ".sram0_resident")
///
/// Basic functionality for calculating the current voltage based on battery
/// chemistry and current average periods.
///
void BAT_calibrate(void)
{
	int 	Delta_3V;
	int 	Delta_2V;
	int 	AvgDelta;
	long 	lTmp;
	long 	lTmp2;
	long 	AvgDeltaSq;
	
	// this code will take the 3.0V and 2.0V times from EEPROM
	// and re-calculate the two coefficients.
	// If these times are zero, the system is assumed not to be
	// calibrated and the battery level will be fixed at full
	GEN_eepromRead(BAT_2_DISCHARGE_MSB, 2, &Delta_2V);
	GEN_eepromRead(BAT_3_DISCHARGE_MSB, 2, &Delta_3V);
		
	AvgDelta = (Delta_3V+Delta_2V+1)/2;
	AvgDeltaSq = ((long)AvgDelta * AvgDelta);	// in us * us = ps (bobris: 32-bit product, see _batCalculate)

	if( (AvgDeltaSq|AvgDelta) == 0 ) // For safety purpose.
	{
		Delta_2V = 832;
		Delta_3V = 991;
		
		AvgDelta = (Delta_3V+Delta_2V+1)/2;
		AvgDeltaSq = ((long)AvgDelta * AvgDelta);	// in us * us = ps (bobris: 32-bit product, see _batCalculate)
	}

	//  0.6400211/AvgDeltaSq, 1.30 format, only store LSW
	lTmp = 0x28f61af8l / AvgDeltaSq;	
		
	// When you multiply this coefficient by the square of the delta/4096,
	// the result needs to be rounded and shifted by 18.
	BatteryData.Coeff0 = lTmp & 0xffff;		// 422d for 1.26 and 1.06ms terms
	lTmp = 0x380d9304l / AvgDelta;			// 3.28, 3.503314
	lTmp += 0x1000;							// round up
	lTmp = lTmp >> 13;
		
	BatteryData.Coeff1 = lTmp & 0xffff;

	BatteryData.Coeff2 = 0x2400;	// since we use the average, use 2.25
		
	// for the equation a*T^2 + b*T + c, this is the b term.
	lTmp = (AvgDelta);
	lTmp *= BatteryData.Coeff1;
	lTmp += 0x4;
	lTmp = lTmp >> 3;			// 3.12 format for voltage

	BatteryData.Coeff2 -= (int)(lTmp);
	lTmp2 = (AvgDeltaSq)>>1;
	lTmp2 *= BatteryData.Coeff0;
	lTmp2 = lTmp2 >> 16;
	lTmp2 += 0x1;
	lTmp = lTmp2 >> 1;
	
	BatteryData.Coeff2 += (int)(lTmp & 0xffff);

	BatteryData.Flags |= BAT_CALIBRATED;
}


//----------------------------------------------------------------------------
#pragma CODE_SECTION(_setBatlevel, ".saram0_3_resident")
// Function sets the battery monitor pin from an output = 1, to an input.
static int _setBatlevel( int IO)
{
	// To set BFSX2 (#BATLEVEL) to an output, high:
	// #XRST=0, XIOEN=1, FSXM=1, FSXP= 1
	// to set BFSX2 to an input change FSXM=0;
	/* Define address pointer to be a Register */
	register volatile unsigned int *pPortSubAddr;
	register volatile unsigned int *pPortSubData; 
				
	/* Get the Sub-address register address. */
	pPortSubAddr = (unsigned int*)MCBSP_SPSA_ADDR(2);								
	/* Get the Sub-address Data register address. */
	pPortSubData = (unsigned int*)MCBSP_SPAD_ADDR(2);

	*pPortSubAddr = MCBSP_SPCR2_SUBADDR;
	//' Set XRST = 0
	*pPortSubData &= (~(2^XRST));
	*pPortSubAddr = MCBSP_PCR_SUBADDR;

	switch (IO)
	{
		case 1:		//' set to an output, high
			*pPortSubData |= (MASK_BIT(XIOEN)|MASK_BIT(FSXM)|MASK_BIT(FSXP));			
			return(0);
		
		default:
		case 0:		// set to an input
			*pPortSubData &= ~MASK_BIT(FSXM);
			if (*pPortSubData & MASK_BIT(FSXP)) return (1);
			else return(0);
	}
}


#pragma CODE_SECTION(BAT_correct, ".sram0_resident")
/// bobris: Battery Cal. Maps the 2.23 reading (V * 4096) to the real
/// voltage: a straight line through the two saved points, or with one point
/// a ratio through zero, or unchanged with none. The 2.23 conversion is
/// fitted for 2.0-2.5 V (two NiMH cells) and reads far too high on a
/// Li-ion hard disk backpack.
int BAT_correct(int raw)
{
	long	r1 = sysParam.calRaw1, t1 = sysParam.calTrue1;
	long	r2 = sysParam.calRaw2, t2 = sysParam.calTrue2;
	long	v;
	BOOL	p1 = (r1 > 0) && (t1 > 0);
	BOOL	p2 = (r2 > 0) && (t2 > 0);
	
	if(p1 && p2 && ((r2 - r1 >= 100) || (r1 - r2 >= 100)))
		v = t1 + ((long)raw - r1) * (t2 - t1) / (r2 - r1);
	else if(p1) v = (long)raw * t1 / r1;
	else if(p2) v = (long)raw * t2 / r2;
	else return raw;
	if(v < 0) v = 0;
	if(v > 32767) v = 32767;
	return (int)v;
}

/// bobris: restart the display averages after a calibration change.
#pragma CODE_SECTION(BAT_calChanged, ".sram0_resident")
void BAT_calChanged(void)
{
	BatteryData.CurVoltage = BAT_correct(BAT_rawVoltage);
	batSmooth = 0;
	batSlow = 0;
}

#pragma CODE_SECTION(_batCalculate, ".saram0_3_resident")
// Function calculates battery level based on the measurement.
static void _batCalculate(void)
{
	const st_BATLEVEL *	pBatLevel;
	
	if(!SYS_is20HDD())
	{ 
		unsigned int *	pDelta;
		int 			FallTime;		/* FallTime in ms */
		int 			i;
		long 			FallTimeSq;		
		UINT32 			temp;
		long 			lTmp;
		
		temp = 0L;
		pDelta = &Delta[0];
		for (i = 0; i < BAT_AVG; i++) temp+=*pDelta++;
			
		DeltaAvg = temp/BAT_AVG;
		temp = (UINT32)TIM_resolution*(UINT32)DeltaAvg;

		/* temp now has ms * 2^28 */
		// fall time is in microseconds.
		FallTime = (UINT16)(((UINT32)temp/16000L));
		// bobris: (long) cast. int * int is a 16-bit product in C; the compiler
		// Neuros used kept all 32 bits, TI CGT 4.2 does not, which made the
		// voltage jump around. Same fix for AvgDeltaSq in BAT_calibrate.
		FallTimeSq = (long)FallTime * FallTime;
		
		BatteryData.CurVoltage = BatteryData.Coeff2;

		// for the equation a*T^2 + b*T + c, this is the b term.
		lTmp = FallTime;
		lTmp *= BatteryData.Coeff1;
		lTmp += 0x4;
		lTmp = lTmp >> 3;			// 3.12 format for voltage

		BatteryData.CurVoltage += (int)(lTmp);
		lTmp = FallTimeSq>>2;
		lTmp *= BatteryData.Coeff0;
		lTmp = lTmp >> 15;
		lTmp += 0x1;
		lTmp = lTmp >> 1;

		BatteryData.CurVoltage -= (int)(lTmp & 0xffff);
	}
		
	else{
		unsigned short 	ADC_4_2V;
		unsigned short	tmp;
		long 			batVol;		
		
		ADC_4_2V = 0;
		tmp = RTC__spi(RTC_SPIRD, SPI_ADC_4_2V_H + PSOCBATRD);
		//SPI_Write(RTC, RD_PTR, &tmp, SPI_ADC_4_2V_H + PSOCBATRD);
		//tmp >>= 16; // Data in high word.
		ADC_4_2V |= ((tmp & 0xFF) << 8);
		
		tmp = RTC__spi(RTC_SPIRD, SPI_ADC_4_2V_L + PSOCBATRD);		
		//SPI_Write(RTC, RD_PTR, &tmp, SPI_ADC_4_2V_L + PSOCBATRD);
		//tmp >>= 16; // Data in high word.
		ADC_4_2V |= (tmp & 0xFF);
			
		batVol = 0;
		
		tmp = RTC__spi(RTC_SPIRD, SPI_BATVOLTAGE_H + PSOCBATRD);
		//SPI_Write(RTC, RD_PTR, &tmp, SPI_BATVOLTAGE_H + PSOCBATRD);
		//tmp >>= 16; // Data in high word.
		
		batVol |= ((tmp & 0xFF) << 8);

		tmp = RTC__spi(RTC_SPIRD, SPI_BATVOLTAGE_L + PSOCBATRD);
		//SPI_Write(RTC, RD_PTR, &tmp, SPI_BATVOLTAGE_L  + PSOCBATRD);
		//tmp >>= 16; // Data in high word.
		
		batVol |= (tmp & 0xFF);
			
		batVol = batVol * 0x4333; // multiple by 4096 * 4.2V
		batVol = batVol /(long)ADC_4_2V;
		
		BatteryData.CurVoltage = (int)batVol;
	}
	
	// bobris: Xtra Gear > Battery Cal correction.
	BAT_rawVoltage = BatteryData.CurVoltage;
	BatteryData.CurVoltage = BAT_correct(BAT_rawVoltage);
		
	// Now, let's search to see what level we're at and ultimately
	// generate a message to the UI */
	pBatLevel = (SYS_isHDDpresent())? &LiIonVoltage[0]:&BatLevels[0];
	if (BatteryData.Flags & BAT_CALIBRATED)
	{
		while ((pBatLevel->Voltage !=0) && (BatteryData.CurVoltage < pBatLevel->Voltage))
		{
			pBatLevel++;
		}
	}

	if( SYS_isPowerPlugged() && (!SYS_isBatDead()) )
	{
		if (BatteryData.Flags & BAT_PLUGDET)
		{
			static int curLevel = 0;
			// if it's not in full charge, the icons will go from outline to full icons
			// and repeat.
			if(pBatLevel->Level < 5)
			{
				curLevel++;
				curLevel &= 0x03;
				_batMsg(curLevel);
			}
			else
			{
				if(BatteryData.Flags & BAT_BLINKFULLBAT)
				{
					BatteryData.Flags &= ~BAT_BLINKFULLBAT;
					_batMsg(3);
				}
				else 
				{
					BatteryData.Flags |= BAT_BLINKFULLBAT;
					_batMsg(DONTCARE);
				}			
			}
			
			if(_readBatLow(FORCE2SHUTDOWN_VOLTAGE))
			{
				// for 2.0 backpack, battery level too low, force to shutdown.
				if(SYS_is20HDD()) SYS_batDead(); 
				BatteryData.Flags &= ~BAT_LOWMSGSENT;
				BatteryData.BatLowTime = BAT_LOWTIME;
			}
			return;
		}
		else
		{
			// Plug in is just detected.
			BatteryData.Flags |= BAT_PLUGDET;
			mMSG_send(sysMsgQ, SYS_MSG_ID, SPOWER_PLUG, DONTCARE,  SYS_FOREVER);
		}
	}
	else
	{
		if (BatteryData.Flags & BAT_PLUGDET)
		{
			BatteryData.Flags &= ~BAT_PLUGDET;
			mMSG_send(sysMsgQ, SYS_MSG_ID, SPOWER_UNPLUG, DONTCARE, SYS_FOREVER);
			// Break level to update icon.
			BatteryData.CurLevel = pBatLevel->Level+1;
		}
	}
		
	if( (BatteryData.CurLevel != pBatLevel->Level)||
		(BatteryData.Flags & BAT_HIDDENFEATURE_EXIT)||
		(pBatLevel->Level < 1) )
	{	
		BatteryData.Flags &= ~BAT_HIDDENFEATURE_EXIT;
		
		BatteryData.CurLevel = pBatLevel->Level;

		if(BatteryData.CurLevel >= 1)
		{
			_batMsg(BatteryData.CurLevel-1);
		}
		else 
		{			
			if(BatteryData.Flags & BAT_BLINK)
			{
				BatteryData.Flags &= ~BAT_BLINK;
				_batMsg(0);
			}
			else 
			{
				BatteryData.Flags |= BAT_BLINK;
				_batMsg(DONTCARE);
			}
		}			
	}
		
	//if(_readBatLow(LOW_VOLTAGE))
	if(_readBatLow(lowVoltage))
	{
		SYS_lowBattery();
		if(USB_isCableRemoved())
		{
			if( !(BatteryData.Flags&BAT_SYSLOWMSGSENT) )
			{
				BatteryData.Flags |= BAT_SYSLOWMSGSENT;
				mMSG_send(sysMsgQ, SYS_MSG_ID, SPOWER_LOW, DONTCARE, SYS_FOREVER);
			}
		}
		else
		{
			SYS_batDead(); 
			BatteryData.Flags &= ~BAT_LOWMSGSENT;
			BatteryData.BatLowTime = BAT_LOWTIME;
		}
	}
	else SYS_notLowBattery();
}


#pragma CODE_SECTION(_readBatLow, ".saram0_3_resident")
static int _readBatLow( int threshold ) 
{
	int i;
	
	// prevent device from shutting down during battery calibration
	if (!(BatteryData.Flags & BAT_CALIBRATING))
	{
		if (SYS_is20HDD())
			i = _USB20_readBatLow(threshold);
		else
			i = _USB11_readBatLow();
		
		//if ((i == 0) || (BatteryData.Flags & BAT_PLUGDET))
		if( i == 0 )
		{
			BatteryData.Flags &= ~BAT_LOWMSGSENT;
			BatteryData.BatLowTime = BAT_LOWTIME;
		}
		else
		{
			if(!(BatteryData.Flags&BAT_LOWMSGSENT))
			{
				if (BatteryData.BatLowTime-- == 0)
				{
					BatteryData.Flags |= BAT_LOWMSGSENT;
					return(1);
				}
			}
		}
	}

	return(0);
}


#pragma CODE_SECTION(_USB20_readBatLow, ".saram0_3_resident")
static int _USB20_readBatLow( int threshold )
{
	if ( BatteryData.CurVoltage > threshold )
		return (0);
	else
		return (1);
}

#pragma CODE_SECTION(_USB11_readBatLow, ".saram0_3_resident")
// old code exclusively for non-psoc backpack
static int _USB11_readBatLow( void) 
{
	register volatile unsigned int *pPortSubAddr;
	register volatile unsigned int *pPortSubData; 
	int i;

	// Read DR_STAT to determine the level of the bat_low input
	/* Get the Sub-address register address. */
	pPortSubAddr = (unsigned int*)MCBSP_SPSA_ADDR(1);
	/* Get the Sub-address Data register address. */
	pPortSubData = (unsigned int*)MCBSP_SPAD_ADDR(1);
	*pPortSubAddr = MCBSP_PCR_SUBADDR;
	i = (*pPortSubData & MASK_BIT(DR_STAT));
	
	if(i)
	{
		// bobris: a reading below 1.5 V cannot be right while the player
		// runs (the measurement is off: seen reading 0.0-0.3 V and jumping
		// on a working battery); trust the backpack's low-battery line then.
		if( BatteryData.CurVoltage < 0x1800 ) return 0;
		if( BKPK_SMALL == SYS_bkpkType())
		{
			if( BatteryData.CurVoltage > 0x2000 ) return 0;
		}	
		else
		{
			if( BatteryData.CurVoltage > 0x3800 ) return 0;
		}		
	}
	
	return 1;
	//return( i? 0: 1 );
}		

#pragma CODE_SECTION(_batMsg, ".saram0_3_resident")
static void _batMsg(int msg)
{
	if(!SYS_HF_battery() && (SYS_isBatteryIcon() || SYS_isPowerPlugged()))
	{
		mMSG_send(sysMsgQ, SYS_MSG_ID, SBATLEVEL_UPDT, msg, 0);
	}
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
