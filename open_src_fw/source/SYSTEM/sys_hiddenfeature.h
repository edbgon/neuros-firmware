/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// Operating system hidden feature support module C header file.
///
/// <B>REVISION</B>
/// @li 01/29/2004 M.GAO	<br>
///     Initial creation.
/// @li 03/08/2004 M.GAO	<br>
///		Battery MFT calibration support.
///
	
#ifndef SYS_HIDDENFEATURE__H
#define SYS_HIDDENFEATURE__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "stdio.h"
#include "stdlib.h"
#include "../ctype.h"
#include "../c54regs.h"
#include "../feature.h"
#include "../db/db.h"
#include "sys_param.h"

/*-- SHARED DEFINITIONS -----------------------------------------------------*/
#define HF_BATTERY				0x0001
#define HF_SLEEPTIMER			0x0002
#define HF_LINKIT				0x0004
#define HF_BATCALIBRATION		0x0008
#define HF_MYFITEST				0x0010
#define HF_SPEED				0x0020

#define SYS_HF_speed()				(sysHFswitch &   HF_SPEED)
#define SYS_HF_speedEnable()		{sysHFswitch |=  HF_SPEED;}
#define SYS_HF_speedDisable()		{sysHFswitch &= ~HF_SPEED;}

#define SYS_HF_myfiTest()			(sysHFswitch &   HF_MYFITEST)
#define SYS_HF_myfiTestEnable()		{sysHFswitch |=  HF_MYFITEST;}
#define SYS_HF_myfiTestDisable()	{sysHFswitch &= ~HF_MYFITEST;}

#define SYS_HF_batCalibration()		(sysHFswitch &   HF_BATCALIBRATION)
#define SYS_HF_batCaliEnable()		{sysHFswitch |=  HF_BATCALIBRATION;}
#define SYS_HF_batCaliDisable()		{sysHFswitch &= ~HF_BATCALIBRATION;}

#define SYS_HF_linkit()				(sysHFswitch &   HF_LINKIT)
#define SYS_HF_linkitEnable()		{sysHFswitch |=  HF_LINKIT;}
#define SYS_HF_linkitDisable()		{sysHFswitch &= ~HF_LINKIT;}

#define SYS_HF_sleepTimer()			(sysHFswitch &   HF_SLEEPTIMER)
#define SYS_HF_sleepTimerEnable()	{sysHFswitch |=  HF_SLEEPTIMER; sysHFswitch &= ~HF_BATTERY;}
#define SYS_HF_sleepTimerDisable()	{sysHFswitch &= ~HF_SLEEPTIMER;}

#define SYS_HF_battery()			(sysHFswitch &   HF_BATTERY)
#define SYS_HF_batteryEnable()		{sysHFswitch |=  HF_BATTERY; sysHFswitch &= ~HF_SLEEPTIMER;}
#define SYS_HF_batteryDisable()		{sysHFswitch &= ~HF_BATTERY;}

/*-- GLOBAL DATA OBJECT REFERENCE -------------------------------------------*/

extern unsigned int		sysHFswitch;

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* SYS_HIDDENFEATURE__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

