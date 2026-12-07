/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// C54 register definitions header file.
///
/// <B>REVISION</B>
/// @li 09/24/2003 M.GAO	<br>
///     Initial creation.
///

#ifndef C54REGS__H
#define C54REGS__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "stdio.h"
#include "stdlib.h"

/*-- SHARED DEFINITIONS -----------------------------------------------------*/

// Global Register Address defined.
#define DMPREC_ADDR	0x0054	  /*DMA priority control register address*/
#define DMSBAR_ADDR	0x0055	  /*DMA sub-bank address reigister address*/
#define DMSBAI_ADDR	0x0056	  /*DMA auto-increment sub-bank data register address*/
#define DMSBAN_ADDR	0x0057	  /*DMA no-auto-increment sub-bank data register address*/
#define DMSRC0_SUBADDR	0	  /*DMSRC0 register sub-bank index address */
#define DMDST0_SUBADDR	1	  /*DMDST0 register sub-bank index address */
#define DMCTR0_SUBADDR	2	  /*DMACTR0 register sub-bank index address*/
#define DMSFC0_SUBADDR	3	  /*DMSFC0 register sub-bank index address */
#define DMMCR0_SUBADDR	4	  /*DMMCR0 register sub-bank index address */
#define DMSRC1_SUBADDR	5	  /*DMSRC1 register sub-bank index address */
#define DMDST1_SUBADDR	6	  /*DMDST1 register sub-bank index address */
#define DMCTR1_SUBADDR	7	  /*DMCTR1 register sub-bank index address */
#define DMSFC1_SUBADDR	8	  /*DMSFC1 register sub-bank index address */
#define DMMCR1_SUBADDR	9	  /*DMMCR1 register sub-bank index address */
#define DMSRC2_SUBADDR	10	  /*DMSRC2 register sub-bank index address */
#define DMDST2_SUBADDR	11	  /*DMDST2 register sub-bank index address */
#define DMCTR2_SUBADDR	12	  /*DMCTR2 register sub-bank index address */
#define DMSFC2_SUBADDR	13	  /*DMSFC2 register sub-bank index address */
#define DMMCR2_SUBADDR	14	  /*DMMCR2 register sub-bank index address */
#define DMSRC3_SUBADDR	15	  /*DMSRC3 register sub-bank index address */
#define DMDST3_SUBADDR	16	  /*DMDST3 register sub-bank index address */
#define DMCTR3_SUBADDR	17	  /*DMCTR3 register sub-bank index address */
#define DMSFC3_SUBADDR	18	  /*DMSFC3 register sub-bank index address */
#define DMMCR3_SUBADDR	19	  /*DMMCR3 register sub-bank index address */
#define DMSRC4_SUBADDR	20	  /*DMSRC4 register sub-bank index address */
#define DMDST4_SUBADDR	21	  /*DMDST4 register sub-bank index address */
#define DMCTR4_SUBADDR	22	  /*DMCTR4 register sub-bank index address */
#define DMSFC4_SUBADDR	23	  /*DMSFC4 register sub-bank index address */
#define DMMCR4_SUBADDR	24	  /*DMMCR4 register sub-bank index address */
#define DMSRC5_SUBADDR	25	  /*DMSRC5 register sub-bank index address */
#define DMDST5_SUBADDR	26	  /*DMDST5 register sub-bank index address */
#define DMCTR5_SUBADDR	27	  /*DMCTR5 register sub-bank index address */
#define DMSFC5_SUBADDR	28	  /*DMSFC5 register sub-bank index address */
#define DMMCR5_SUBADDR	29	  /*DMMCR5 register sub-bank index address */
#define DMSRCP_SUBADDR	30	  /*DMSRCP register sub-bank index address */
#define DMDSTP_SUBADDR	31	  /*DMDSTP register sub-bank index address */
#define DMIDX0_SUBADDR	32	  /*DMIDX0 register sub-bank index address */
#define DMIDX1_SUBADDR	33	  /*DMIDX1 register sub-bank index address */
#define DMFRI0_SUBADDR	34	  /*DMFRI0 register sub-bank index address */
#define DMFRI1_SUBADDR	35	  /*DMFRI1 register sub-bank index address */
#define DMGSA_SUBADDR	36	  /*DMGSA register sub-bank index address  */
#define DMGDA_SUBADDR	37	  /*DMGDA register sub-bank index address  */
#define DMGCR_SUBADDR	38	  /*DMGCR register sub-bank index address  */
#define DMGFR_SUBADDR	39	  /*DMGFR register sub-bank index address  */

#define IMR_ADDR  	0x0000	  /*IMR register address*/
#define IFR_ADDR    0x0001 	  /*0x0001	IFR register address*/
#define ST1_ADDR    0x0007    /* 0x0007 ST1 register address */
#define TIM_ADDR	0x0024	  /*TIM register address*/
#define PRD_ADDR	0x0025	  /*PRD register address*/
#define TCR_ADDR	0x0026	  /*TCR register address*/
#define SWWSR_ADDR	0x0028	  /*SWWSR register address*/
#define BSCR_ADDR   0x0029	  /*BSCR register address*/
#define SWCR_ADDR   0x002b	  /*SWCR register address*/
#define HPIC_ADDR   0x002c	  /*HPIC register address*/
#define GPIOCR_ADDR	0x003c	  /*GPIO Control register address */
#define GPIOSR_ADDR	0x003d	  /*GPIO Status register address */
#define CLKMD_ADDR	0x0058	  /*Clock mode register address */
#define PMST_ADDR	0x001d	  /*PMST address register */

#define SPSA2_ADDR	0x0034	  /* Serial port sub address register #2 */
#define SPSA1_ADDR	0x0048	  /* Serial port sub address register #1 */
#define SPSA0_ADDR	0x0038	  /* Serial port sub address register #0 */
#define SPCR1		0x0000	  /* serial port control register 1, sub address */
#define SPCR2		0x0001	  /* Serial port control register 2, sub address */
#define	RCR1		0x0002	  /* receive control register 1 */
#define RCR2		0x0003	  /* receive control register 2 */
#define XCR1		0x0004    /* transmit control register 1 */
#define XCR2		0x0005	  /* transmit control register 2 */
#define SRGR1		0x0006	  /* sample rate generator register 1 */
#define SRGR2		0x0007    /* sample rate generator register 2 */
#define MCR1		0x0008	  /* multichannel register 1 */
#define MCR2		0x0009	  /* multichannel register 2 */
#define RCERA		0x000a	  /* receive channel enable register partition A */
#define RCERB		0x000b	  /* receive channel enable register partition B */
#define XCERA		0x000c	  /* transmit channel enable register partition A */
#define XCERB		0x000d	  /* transmit channel enable register partition B */
#define PCR			0x000e	  /* Pin control register for serial port */
#define SPACC2_ADDR 0x0035	  /* serial port 2, sub address access point */
#define SPACC1_ADDR 0x0049	  /* serial port 1, sub address access point */
#define SPACC0_ADDR 0x0039	  /* serial port 0, sub address access point */


// Generic Global Constants.
#define DMA2_INT    0x0400	/*DMA channel 2 interrupt mask*/
#define DMA3_INT	0x0800	/*DMA channel 3 interrupt mask*/
#define DMA4_INT	0x1000	/*DMA channel 4 Interrupt mask*/
#define EXT0_INT 	0x0001	/*External interrupt 0 mask*/
#define EXT1_INT	0x0002	/*External interrupt 1 mask*/
#define EXT2_INT	0x0004	/*External interrupt 1 mask*/
#define EXT3_INT 	0x0100	/*External interrupt 3 mask*/

// Register Operation Macro.
#define DMPREC	*(volatile unsigned int *)(DMPREC_ADDR)
#define DMSBAR  *(volatile unsigned int *)(DMSBAR_ADDR)
#define DMSBAI  *(volatile unsigned int *)(DMSBAI_ADDR)
#define DMSBAN  *(volatile unsigned int *)(DMSBAN_ADDR)
#define IMR	    *(volatile unsigned int *)(IMR_ADDR)
#define IFR		*(volatile unsigned int *)(IFR_ADDR)
#define ST1		*(volatile unsigned int *)(ST1_ADDR)
#define PRD		*(volatile unsigned int *)(PRD_ADDR)
#define TIM		*(volatile unsigned int *)(TIM_ADDR)
#define TCR		*(volatile unsigned int *)(TCR_ADDR)
#define SWWSR	*(volatile unsigned int *)(SWWSR_ADDR)
#define BSCR	*(volatile unsigned int *)(BSCR_ADDR)
#define SWCR	*(volatile unsigned int *)(SWCR_ADDR)
#define HPIC	*(volatile unsigned int *)(HPIC_ADDR)
#define CLKMD	*(volatile unsigned int *)(CLKMD_ADDR)
#define PMST	*(volatile unsigned int *)(PMST_ADDR)
#define SPSA1	*(volatile unsigned int *)(SPSA1_ADDR)
#define SPSA2	*(volatile unsigned int *)(SPSA2_ADDR)
#define SPACC1	*(volatile unsigned int *)(SPACC1_ADDR)
#define SPACC2	*(volatile unsigned int *)(SPACC2_ADDR)

// General Purpose I/O.
#define GPIOCR	*(volatile unsigned int *)(GPIOCR_ADDR)
#define GPIOSR	*(volatile unsigned int *)(GPIOSR_ADDR)

extern int CPY_SWWSR;

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* C54REGS__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/


