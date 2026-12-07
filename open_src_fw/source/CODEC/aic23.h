/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// AIC23 Codec C header file.
///
/// <B>REVISION</B>
/// @li 11/03/2003 M.GAO	<br>
///     Initial creation.
///
#ifndef AIC23__H
#define AIC23__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"

/*-- SHARED DEFINITIONS -----------------------------------------------------*/
/* AIC23 register map definitions. */
#define AIC23REG_LLNVOL		0x0000	/* Left line input channel volume control. */
#define AIC23REG_RLNVOL		0x0200	/* Right line input channel volume control. */
#define AIC23REG_LHDPHONE	0x0400	/* Left channel headphone volume control. */
#define AIC23REG_RHDPHONE	0x0600	/* Left channel headphone volume control. */
#define AIC23REG_APATH		0x0800	/* Analog audio path control. */
#define AIC23REG_DPATH		0x0A00	/* Digital audio path control. */
#define AIC23REG_PWRDOWN	0x0C00	/* Power down control. */
#define 	AIC23VAL_PWROFF	0x80
#define	AIC23VAL_CLK		0x40
#define 	AIC23VAL_OSC		0x20
#define 	AIC23VAL_OUT		0x10
#define  AIC23VAL_DAC		0x08
#define 	AIC23VAL_ADC		0x04
#define	AIC23VAL_MIC		0x02
#define 	AIC23VAL_LINE		0x01
		
#define AIC23REG_DAUDIOI	0x0E00	/* Digital audio interface format. */
#define AIC23REG_SRC			0x1000	/* Sample rate control. */
#define AIC23REG_DIACTV		0x1200	/* Digital interface activation. */
#define AIC23REG_RESET		0x1E00	/* Reset register. */

/*-- GLOBAL DATA OBJECT REFERENCE -------------------------------------------*/

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* AIC23__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
