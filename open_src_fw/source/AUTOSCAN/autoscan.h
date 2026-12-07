/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// Autoscan module C header file.
///
/// <B>REVISION</B>
/// @li 10/08/2002 	T. johnson <br>
///  	Initial Creation.
/// @li 12/16/2003 	M.GAO	<br>
///     Merged in 2.0 project base.
///

#ifndef AUTOSCAN__H
#define AUTOSCAN__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"
#include "string.h"
#include "math.h"

/*-- SHARED DEFINITIONS -----------------------------------------------------*/

#ifdef AUTOSCAN_OWN
// bobris: our search (AUTOSCAN_own.c).
typedef struct
{
	unsigned long Energy;	// sums over the blocks
	unsigned long Diff;
	int Frames;				// blocks
	int *pLeftInput;
	int *pRightInput;
	int Enable;
	int Last;				// last sample of the block before
} st_AUTOSCAN;
#else
///
/// Autoscan structure definition.
/// NOTE: This strucure cannot change without changing AUTOSCAN_genMetrics.asm
typedef struct
{
	unsigned long AvgZeroCrossingLPF;
	unsigned long EnergyLPF;
	unsigned long AvgZeroCrossingFBW;
	unsigned long EnergyFBW;
	int PeakLPF;
	int PeakFBW;
	int AvgZeroCrossingCount;		// counts number of frames.
	int *pLeftInput;
	int *pRightInput;
	int *pDelay_Beg;				// pointer to the beginning of the taps, where the input sample goes
	int LPFDelay;
	int FBWDelay;
	int Enable;
	int Samples;
	int FrameLPFZCR;
	int FrameFBWZCR;
} st_AUTOSCAN;

///
/// Autoscan channel data structure definition.
typedef struct autoscan_chdata
{
	unsigned long EnergyFBW;
	unsigned long EnergyLPF;
	unsigned long EnergyRatio;
	unsigned long CrossingRatio;
	unsigned int PeakLPF;
	unsigned int PeakFBW;
	unsigned int AvgZeroCrossing_LPF;
	unsigned int AvgZeroCrossing_FBW;
	unsigned int Channel;
	unsigned int Active;
	unsigned int TunerStatus;
} st_AUTOSCAN_CHDATA;
#endif

/*-- GLOBAL DATA OBJECT REFERENCE -------------------------------------------*/


/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/
extern void 	AUTOSCAN_genMetrics(st_AUTOSCAN *);
void			AUTOSCAN_init(void);
BOOL			AUTOSCAN_scan(int *);
void 			AUTOSCAN_stop(void);

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* AUTOSCAN__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

