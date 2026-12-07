/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// Hard disk module C header file.
///
/// <B>REVISION</B>
/// @li 10/08/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/13/2004 M.GAO	<br>
///		Added HDD_POWER_OFF macro definition.
/// @li 02/17/2004 M.GAO	<br>
///		Priority-ceiling support on disk access.
/// @li 03/05/2004 M.GAO	<br>
///		Added delayed HDD power control.
/// @li 05/11/2004 M.GAO	<br>
///		Increased HDD cluster size to support HDD bigger than 80GB.
///
#ifndef HDD__H
#define HDD__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"
#include "../message/message.h"
#include "../generic/generic.h"
#include "../system/sys_cpld.h"


/*-- SHARED DEFINITIONS -----------------------------------------------------*/
#define HDD_SEC_PER_CLUSTER                 32


/***********************************************
 * Redundant data byte definition. 
 */
#define HDD__MAX_ADDR_OFFSET				10
#define HDD_SECTOR_STATUS_BYTE				(4)
#define HDD_BLOCK_STATUS_BYTE				(5)
/***********************************************
 * HD Registers Address
 */
#define HDD_CS0					port8000
#define HDD_CS1					port8001
#define HDD_REGSEL				port800e
#define HDD_ID					port800f
#define	CHIP_SEL0				0x10
#define CHIP_SEL1				0x08

#define HDD_REG__ALT_STATUS		6|CHIP_SEL1			 // Alternat Status Register
#define HDD_REG__DEVICE_CTRL	6|CHIP_SEL1
#define HDD_REG__DEVICE_ADDR	7|CHIP_SEL1
#define HDD_REG__DATA			0|CHIP_SEL0
#define HDD_REG__ERROR			1|CHIP_SEL0
#define HDD_REG__FEATURE		1|CHIP_SEL0
#define HDD_REG__SEC_COUNT		2|CHIP_SEL0
#define HDD_REG__SEC_NUMBER		3|CHIP_SEL0
#define HDD_REG__CYLINDER_LOW	4|CHIP_SEL0
#define HDD_REG__CYLINDER_HIGH	5|CHIP_SEL0
#define HDD_REG__DEVICE_HEAD	6|CHIP_SEL0
#define HDD_REG__STATUS			7|CHIP_SEL0
#define HDD_REG__COMMAND		7|CHIP_SEL0


/***********************************************
 * HD Command Sets
 */
#define HDD_CMD__CHECK_POWER_MODE		0xE5
#define HDD_CMD__FLUSH					0xE7
#define HDD_CMD__FORMAT_UNIT			0xF7
#define HDD_CMD__IDLE					0xE3
#define HDD_CMD__IDENTIFY_DEVICE		0xEC
#define HDD_CMD__IDLE_IMMEDIATE			0xE1
#define HDD_CMD__INIT_DEVICE			0x91
#define HDD_CMD__NOP					0x00
#define HDD_CMD__READ_BUF				0xE4
#define HDD_CMD__READ_NATIVE_MAX_ADDR	0xF8
#define HDD_CMD__READ_SEC_RETRY			0x20
#define HDD_CMD__READ_SEC_NO_RETRY		0x21
#define HDD_CMD__RECALIBRATE			0x10
#define HDD_CMD__SECURITY_ERASE_PREPARE 0xF3
#define HDD_CMD__SEEK					0x70
#define HDD_CMD__SET_FEATURE			0xEF
#define HDD_CMD__SET_MAX_ADDR			0xF9
#define HDD_CMD__SLEEP					0xE6
#define HDD_CMD__STANDBY				0xE2
#define HDD_CMD__STANDBY_IMMEDIATE		0xE0
#define HDD_CMD__WRITE_BUF				0xE8
#define HDD_CMD__WRITE_SEC_RETRY		0x30
#define HDD_CMD__WRITE_SEC_NO_RETRY		0x31


/***********************************************
 * HD Register Mask Words
 */
#define HDD_MASK__STATUS_BIT_ERR		0x01
#define HDD_MASK__STATUS_BIT_IDX		0x02
#define HDD_MASK__STATUS_BIT_CORR		0x04
#define HDD_MASK__STATUS_BIT_DRQ		0x08
#define HDD_MASK__STATUS_BIT_DSC		0x10
#define HDD_MASK__STATUS_BIT_DF			0x20
#define HDD_MASK__STATUS_BIT_RDY		0x40
#define HDD_MASK__STATUS_BIT_BSY		0x80
		   
#define HDD_MASK__ERROR_BIT_ABT			0x04

#define HDD_MASK__INTERRUPT_BIT			0x02	/* To be changed */

#ifdef USB20_SUPPORT
/*********************************************
* HDD_REGSEL (BP cpld) masks, for USB2.0 support
*/
#define HDD_MASK_ACTIVE					0x8
#define HDD_MASK_RESET					0x10
#define HDD_MASK_POWER					0x20
#define BP_MASK_GNTOUT					0x40
#define BP_MASK_VBUS					0x800
#define BP_MASK_BRIDGE_ACTIV			0x4000
#define BP_MASK_N_DASP					0x8000

// clear gntout to gain control of the ATA bus from USB2.0 controller.
#define USB20_ATABUS_DSP()			{	HDD_REGSEL &=  ~BP_MASK_GNTOUT;	\
										HDD_REGSEL |= HDD_MASK_ACTIVE;}

// set gntout to give control of the ATA bus to the USB 2.0 controller.
#define USB20_ATABUS_CONTROLLER()	{	HDD_REGSEL &= ~HDD_MASK_ACTIVE;	\
										HDD_REGSEL |= BP_MASK_GNTOUT;}

#define USB20_isTrafficPresent()	( !(HDD_REGSEL & BP_MASK_N_DASP) )
#endif

///
/// HDD power mode enumeration.
typedef enum 
{	
	HDD_IDLE,
	HDD_IDLE_IMMEDIATE,
	HDD_NOT_IDLE,
	HDD_STANDBY,
	HDD_STANDBY_IMMEDIATE,
	HDD_SLEEP,
	HDD_SOFTRESET,
	HDD_POWERON,
	HDD_POWEROFF
} HDD_POWERMODE;

///
/// HDD globals structure.  
typedef struct 
{
	ULONG 	nativeMaxAddr;
	USHORT	flag;
} st_HDD;
// HDD flag bit definition.
#define HF_HDDSLEPT	           0x0001
#define HF_HDDPOWEROFF         0x0002
#define HF_HDDPOWEROFF_PENDING 0x0004

#define HDD_POWER_OFF() {HDD_REGSEL = 0;GPIOSR &= (0xF7);}
#define DISCONNECT_HDD_POWER() {Hdd.flag |= HF_HDDPOWEROFF_PENDING; 		\
								TMR_create(TMR_HDDPOWEROFF, 50, THDDPOWEROFF, 0, NO_RELOAD);}

/*-- GLOBAL DATA OBJECT REFERENCE -------------------------------------------*/
extern st_HDD Hdd;
extern LCK_Obj 			LCK_hdd;
//#define HDD_lock()	LCK_pend(&LCK_hdd, SYS_FOREVER)
//#define HDD_unlock()	LCK_post(&LCK_hdd)
#define HDD_lock(pPri, bCeiling)	{LCK_pend(&LCK_hdd, SYS_FOREVER); 	\
									if(bCeiling){*(pPri) = TSK_setpri(TSK_self(), MEDIA_CEILING_PRIORITY);}}
#define HDD_unlock(pri, bCeiling)	{LCK_post(&LCK_hdd);				\
									if(bCeiling){TSK_setpri(TSK_self(), pri);}}


/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/
BOOL 			HDD_flush(void);
unsigned long 	HDD_format(void);
unsigned long 	HDD_mount(void);
BOOL 			HDD_readSec(unsigned long, unsigned short *, BOOL);
BOOL 			HDD_readSecs(unsigned long, unsigned short, unsigned short *);	// bobris
BOOL 			HDD_writeSecs(unsigned long, unsigned short, unsigned short *);	// bobris
BOOL 			HDD__waitDrq(void);		// bobris: quick poll for BSY=0, DRQ=1
// bobris: status reads before falling back to 100 us sleeps, and the most
// sectors one multi-sector command transfers.
#define HDD_FAST_POLLS		200
#define HDD_MAX_MULTI		32
#define			HDD_setPowerMode(m, t) HDD__setPowerMode(m,t)
#define 		HDD_shutdown() HDD__shutdown()
BOOL 			HDD_unmount(void);
BOOL 			HDD_writeSec(unsigned long, unsigned short *, BOOL);

BOOL 			HDD__rdSec(unsigned long, unsigned short *, BOOL);
BOOL 			HDD__wrSec(unsigned long, unsigned short *, BOOL);
BOOL 			HDD__readSecsUsb(unsigned long, unsigned short, unsigned short *, BOOL);	// bobris
BOOL 			HDD__writeSecsUsb(unsigned long, unsigned short, unsigned short *, BOOL);	// bobris

BOOL 			HDD__flush(void);
ULONG 			HDD__format(BOOL);
short 			HDD__readReg(unsigned short);
BOOL 			HDD__regBitTest( unsigned short, unsigned char);
void 			HDD__writeReg(unsigned short, short);
BOOL 			HDD__waitReady(void);
void 			HDD__writeLBA(ULONG);
void 			HDD__setPowerMode(HDD_POWERMODE mode, unsigned short);

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* HDD__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
