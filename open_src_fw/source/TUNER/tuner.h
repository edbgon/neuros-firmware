/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// Tuner support module C header file.
///
/// <B>REVISION</B>
/// @li 11/26/2003 M.GAO	<br>
///     Initial creation.
///

#ifndef TUNER__H
#define TUNER__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "stdio.h"
#include "stdlib.h"
#include "../ctype.h"
#include "../c54regs.h"
#include "../fmxmit/xmit_inc.h"

/*-- SHARED DEFINITIONS -----------------------------------------------------*/

#define VCTRL_XMIT  0x80;   /* Set this bit to disable the transmitter VCO */
#define VCTRL_TUNER 0x40;	/* Set this bit to disable the tuner */

// Tuner sensitivity for search.  50uV, 100uV, 300uV, 1500uV
// These enumerations are divided by 2^16
enum 
{
	TUNER_SRCH1  = 0,			// 50uV
	TUNER_SRCH2  = 1,			// 100uV
	TUNER_SRCH3  = 2,			// 300uV
	TUNER_SRCH4  = 3,			// 1500uV
	TUNER_PORT0  = 0x8,
	TUNER_PORT1  = 0x4,
	TUNER_STEREO = 0x40,		// stereo allowed = 0, mono only
	TUNER_SEARCH = 0x80,		// search down = 0
	TUNER_START  = 0x100			// stopped = 0
};
	
typedef struct tuner_status 
{
	int Status;
} TUNER_STATUS;

/* These enumerations are for the status flag in TUNER_STATUS */
enum
{
	TUNER_STATUS_STEREO = 1,
	TUNER_STATUS_LOCKED = 2,
	TUNER_GPIO          = 4,		// when set, both GPIO pins are set high
	TUNER_STATUS_VALID  = 0x4000	// status valid
};

/* These enumerations are for the status flag in TUNER_CHANNEL */
enum
{
	TUNER_CHANNEL_STEREO = 1,
	TUNER_CHANNEL_LOCKED = 2
};

// Enumerations for tuner control.
enum
{
	TUNER_SET,			// set the specified channel
	TUNER_DEC,			// decrement the specified channel and set.
	TUNER_INC,			// increment the specified channel and set
	TUNER_DEC1,			// 2.28: decrement by 0.1 MHz and set.
	TUNER_INC1			// 2.28: increment by 0.1 MHz and set.
};

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/
void 		TUNER_control( int );
int 		TUNER_tune(int , int);
void 		TUNER_initFIR(void);
extern int 	TUNER_deemphasisFIR(FIR_FILTER *);

void 		TUNER__spiWrite(unsigned long);
int 		TUNER__spiReadStatus(void);

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* TUNER__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

