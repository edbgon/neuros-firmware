/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// System real time clock support module C header file.
///
/// <B>REVISION</B>
/// @li 12/26/2003 M.GAO	<br>
///     Initial creation.
///

#ifndef RTC_INC__H
#define RTC_INC__H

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

/*-- SHARED DEFINITIONS -----------------------------------------------------*/

#define TEST_ALARM	0

/* Control Register 1 Bits*/
#define RTC_TITP 16
#define RTC_AF 8
#define RTC_TF 4
#define RTC_AIE 2
#define RTC_TIE 1

/* Control Register 2 Bits*/
#define RTC_TEST 64
#define RTC_RESET 16
#define RTC_HOLD 8

// Constants for SM8578BV RTC
#define RTCWR 0x03			// write command to RTC
#define RTCRD 0x0c			// read command from RTC

#define PSOCBATWR	0x09	// for any backpack with a pSoC for a battery charger/RTC
#define PSOCBATRD	0x06	

// Constants for pSoC charger/battery monitor reading/writing
#define BATRD 0x06
#define BATWR 0x09

typedef enum rtctype {
	RTC_SM8578BV,
	RTC_PSOC
} RTCTYPE;

// must not change this or need to change basicboot_main.c
typedef enum {
	ALARM_NOT_DETECTED,
	ALARM_DETECTED = 1
} RTC_ALARM_STATES;

// RTC SPI access mode definition.
typedef enum
{
	RTC_SPIRD,	///< Read RTC.
	RTC_SPIWR	///< Write RTC.
} RTC_SPIMODE;

/* These are the register addresses for the RTC */
enum
{
	SECOND_ADDR = 0,
	MINUTE_ADDR=0x10,
	HOUR_ADDR=0x20,
	WEEKDAY_ADDR=0x30,
	DAY_ADDR=0x40,
	MONTH_ADDR=0x50,
	YEAR_ADDR=0x60,
	MINUTE_ALARM_ADDR=0x70,
	HOUR_ALARM_ADDR=0x80,
	WEEKDAY_ALARM_ADDR=0x90,
	DAY_ALARM_ADDR=0xa0,
	OUTPUT_FREQ_ADDR=0xb0,
	CYCLE_FREQ_ADDR=0xc0,
	INTERVAL_ADDR=0xd0,
	CONTROL1_ADDR=0xe0,
	CONTROL2_ADDR=0xf0
};

enum
{
	SUNDAY = 0,
	MONDAY,
	TUESDAY,
	WEDNESDAY,
	THURSDAY,
	FRIDAY,
	SATURDAY
};

enum
{
	RTC_INIT,
	RTC_ON,
	RTC_OFF
};


enum
{
	JANUARY,
	FEBRUARY,
	MARCH,
	APRIL,
	MAY,
	JUNE,
	JULY,
	AUGUST,
	SEPTEMBER,
	OCTOBER,
	NOVEMBER,
	DECEMBER
};

enum
{
	SECOND,
	MINUTE,
	HOUR,
	WEEKDAY,
	DAY,
	MONTH,
	YEAR
};

/* This is the structure for time setting and reading from the RTC */
typedef struct time {
		int Second;
		int Minute;
		int Hour;
		int Weekday;
		int Day;
		int Month;
		int Year;
	} st_TIME;


/* This is the structure for time setting and reading from the RTC */
typedef struct alarm {
		int Minute;
		int Hour;
		int Weekday;
		int Day;
	} st_ALARM;

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/
void 		RTC_init( void );
void 		RTC_setTime(st_TIME *);
void 		RTC_readTime(st_TIME *);
int 		RTC_INT2BCD(int );
int 		RTC_BCD2INT(int, int );
void 		RTC_control(int, int, int);

void		RTC_setAlarm(st_ALARM *);
void		RTC_readAlarm(st_ALARM *);

USHORT 		RTC__spi(USHORT, ULONG);

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* RTC_INC__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

