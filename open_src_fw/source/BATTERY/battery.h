/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// Battery module C header file.
///
/// <B>REVISION</B>
/// @li 09/26/2003 M.GAO	<br>
///     Initial creation.
///

#ifndef BATTERY__H
#define BATTERY__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"
#include "../message/message.h"

/*-- SHARED DEFINITIONS -----------------------------------------------------*/

/* These are valid types of batteries */
enum {NIMH_2AA_1500 = 0,
	  LIION_2000 = 1};

///
/// Battery level structure definition.
/* The battery icon is three bars and an outline.  A level begins to blink if it */
/* is more than half way between levels.  Each bar is represented by a bit (b0, b1, b2) */
/* and the outline is represented by b3.  There are two warning bits represented  */
/* by b3 and b4.  b3 represents the first warning for shutdown and the UI should */
/* conserve power by restricting functionality.  b4 indicates to the */
/* UI that the device should immediately shut down to prevent catastrophic failure */
/* The upper byte indicates which icons should blink.  This is really only used */
/* by the battery functions and should be ignored by the UI as blinking is controlled */
/* by the battery functions. */
typedef struct batlevel 
{
	int Voltage;
	unsigned Level;
} st_BATLEVEL;
	
///
/// Battery data structure definition.
typedef struct battery 
{
	int Coeff0;				///< t^2 coefficient c
	int Coeff1;				///< coefficient m
	int Coeff2;				///< coefficient b, v = cT^2 + mT + b
	int CurLevel;			///< current level index.
	int CurVoltage;			///< last calculated battery voltage.
	unsigned int BatLowTime;///< counter to determine when to send a message to the UI.
	int Flags;				///< Various battery state flags.

//	int MaxVoltage;		/* This is typically the calibration voltage and is
//						 * usually the voltage of the battery at maximum charge
//						 * Described as 3.12 */
//	int Capacity;		/* current estimated capacity in terms of percentage (0 to 0.999999)  */
//	int LastMessage;	/* last message sent to UI */
//	unsigned int DeltaAvg;
} st_BATTERY;

#define BAT_CALIBRATED	0x1		// set when coefficients are accurate
#define BAT_FORCECAL	0x2		// set to force bat_calculate to calculate coefficients
#define BAT_CALIBRATING	0x4		// set if system is calibrating
#define BAT_CAL3V		0x8		// if set, calibrating 3V, else 2.0V
#define BAT_PLUGDET		0x10	// if set, the plug was detected already.
#define BAT_INITIALIZED	0x20	// if set, the bat system has been initialized
// New Flags used for the pSOC
#define BAT_CHARGING	0x40	// if set, PSOC indicates that the battery is charging
#define BAT_CHRGDONE	0x80	// if set, PSOC indicates that the battery is charged

#define BAT_LOWMSGSENT   0x100	// flag to tell low battery msg sent or not.
#define BAT_BLINKLOWBAT  0x200	// flag to control battery icon blink mode upon low power.
#define BAT_BLINKFULLBAT 0x400	// flag to control battery icon blink mode upon full
								// battery and power plugged.
#define BAT_BLINK		 0x800	// flag to control battery icon blink mode.

#define BAT_HIDDENFEATURE 		0x1000 // Entry of battery hidden feature.
#define BAT_HIDDENFEATURE_EXIT 	0x2000 // Exit of battery hidden feature.
#define BAT_SYSLOWMSGSENT		0x4000 // Only sent battery low message to system once.

/*-- GLOBAL DATA OBJECT REFERENCE -------------------------------------------*/
extern st_BATTERY BatteryData;
extern int        lowVoltage;

#define BAT_setLowThreshold(x) {lowVoltage = x;}

#define BAT_caliEnable()	{BatteryData.Flags |=  BAT_CALIBRATING;}
#define BAT_caliDisable()	{BatteryData.Flags &= ~BAT_CALIBRATING;}

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/
void 			BAT_low(void);
void 			BAT_main(void);
void 			BAT_calibrate(void);
int				BAT_correct(int);		// bobris: Battery Cal
void			BAT_calChanged(void);	// bobris: Battery Cal
unsigned long 	BAT_deltaAvg(void);

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* BATTERY__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

