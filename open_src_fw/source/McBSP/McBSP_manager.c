/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages the McBSP interface.
///
/// <B>REVISION</B>
/// @li 11/03/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../system/sys_main.h"
#include "mcbsp.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(McBSP_init, ".sram0_resident")
///
/// Function initializes the McBSP interface.
///
void McBSP_init(
	int 			iPortNo,
  	unsigned int 	iSpcr1_ctrl,
  	unsigned int 	iSpcr2_ctrl,
   	unsigned int 	iRcr1_ctrl,
  	unsigned int 	iRcr2_ctrl,
   	unsigned int 	iXcr1_ctrl,
   	unsigned int 	iXcr2_ctrl,
   	unsigned int 	iSrgr1_ctrl,
   	unsigned int 	iSrgr2_ctrl,
   	unsigned int 	iMcr1_ctrl,
   	unsigned int 	iMcr2_ctrl,
   	unsigned int 	iRcera_ctrl,
  	unsigned int 	iRcerb_ctrl,
 	unsigned int 	iXcera_ctrl,
   	unsigned int 	iXcerb_ctrl,
   	unsigned int 	iPcr_ctrl) {
   	
	/* Define address pointer to be a Register */
	register volatile unsigned int *pPortSubAddr;
	register volatile unsigned int *pPortSubData; 
				
	/* Get the Sub-address register address. */
	pPortSubAddr = (unsigned int*)MCBSP_SPSA_ADDR(iPortNo);								
				
	/* Get the Sub-address Data register address. */
	pPortSubData = (unsigned int*)MCBSP_SPAD_ADDR(iPortNo);
      				
	// By now, it is ready to write data to corresponding registers
   	// Place port in reset - setting GRST, FRST, XRST, & RRST to 0  
	*pPortSubAddr = MCBSP_SPCR1_SUBADDR;

	*pPortSubData &= ~(MASK_BIT(RRST));

	*pPortSubAddr = MCBSP_SPCR2_SUBADDR;

	*pPortSubData &= ~(MASK_BIT(XRST)|MASK_BIT(GRST)|MASK_BIT(FRST));


 	/* Enable the sample rate generator  */
#if 0
	*pPortSubAddr = MCBSP_SRGR1_SUBADDR;

	*pPortSubData = iSrgr1_ctrl;

	*pPortSubAddr = MCBSP_SRGR2_SUBADDR;

	*pPortSubData = iSrgr2_ctrl;
#endif


	*pPortSubAddr = MCBSP_SPCR1_SUBADDR;                          

    /* Clear the RRST bit */
	*pPortSubData = ~(MASK_BIT(RRST)) & (iSpcr1_ctrl);
				  
	*pPortSubAddr = MCBSP_SPCR2_SUBADDR;
				  

	 /* Clear XRST, GRST, and FRST bits */
	*pPortSubData =~(MASK_BIT(XRST)|MASK_BIT(GRST)|MASK_BIT(FRST)) & (iSpcr2_ctrl);


	 /* Put these register operation here to achieve two CLKSRG clocks delay as well */
	*pPortSubAddr = MCBSP_PCR_SUBADDR;

	*pPortSubData = iPcr_ctrl;

	*pPortSubAddr = MCBSP_RCR1_SUBADDR;

	*pPortSubData = iRcr1_ctrl;

	*pPortSubAddr = MCBSP_RCR2_SUBADDR;

	*pPortSubData = iRcr2_ctrl;         
			  
	*pPortSubAddr = MCBSP_SPCR2_SUBADDR; 				  

	/* Enable the Sample rate generator below. */
	*pPortSubData = ~(MASK_BIT(XRST)|MASK_BIT(FRST)) & (iSpcr2_ctrl);
		   				
				
	// Wait at least 2 bit clocks, but here just make it long enough to 
	// ensure proper synchronization. ???????
	SYS_delayMicrosecond(10);				
				  
	/* Set values of remaining control registers */                   
	*pPortSubAddr = MCBSP_XCR1_SUBADDR;

	*pPortSubData = iXcr1_ctrl;

	*pPortSubAddr = MCBSP_XCR2_SUBADDR;

	*pPortSubData = iXcr2_ctrl;

	*pPortSubAddr = MCBSP_MCR1_SUBADDR;

	*pPortSubData = iMcr1_ctrl;

	*pPortSubAddr = MCBSP_MCR2_SUBADDR;

	*pPortSubData = iMcr2_ctrl;

	*pPortSubAddr = MCBSP_RCERA_SUBADDR;

	*pPortSubData = iRcera_ctrl;

	*pPortSubAddr = MCBSP_RCERB_SUBADDR;

	*pPortSubData = iRcerb_ctrl;

	*pPortSubAddr = MCBSP_XCERA_SUBADDR;

	*pPortSubData = iXcera_ctrl;

	*pPortSubAddr = MCBSP_XCERB_SUBADDR;

	*pPortSubData = iXcerb_ctrl;


	/* Enable receiver/transmitter as requested.*/
	*pPortSubAddr = MCBSP_SPCR1_SUBADDR;

	*pPortSubData = ~(MASK_BIT(RRST)) & (iSpcr1_ctrl);

	*pPortSubData |= (MASK_BIT(RRST)) & (iSpcr1_ctrl);

	*pPortSubAddr = MCBSP_SPCR2_SUBADDR;

	*pPortSubData = ~(MASK_BIT(XRST)|MASK_BIT(FRST)) & (iSpcr2_ctrl);


	/* Wait till receiver and transmitter are synced.?? */	
	SYS_delayMicrosecond(100); 

	*pPortSubData |= (MASK_BIT(XRST)) & (iSpcr2_ctrl);
	*pPortSubData |= (MASK_BIT(FRST)) & (iSpcr2_ctrl);     
}

#pragma CODE_SECTION(McBSP_txReset, ".sram0_resident")
///
///	This function will reset the transmitter of the multi-channel buffered 
///	serial port and disable it.
///
/// @param iPortNo
///			Port number.
///
void McBSP_txReset( int iPortNo ){

	/* Take the Sub-address register address and write index address of SPCR2 to it. */
	*(unsigned int*)MCBSP_SPSA_ADDR(iPortNo) = MCBSP_SPCR2_SUBADDR;
				
	/* Take the Sub-address Data register address and clear bit XRST. */
	*(unsigned int*)MCBSP_SPAD_ADDR(iPortNo) &= ~MASK_BIT(XRST);
}

#pragma CODE_SECTION(McBSP_rxReset, ".sram0_resident")
///
///	This function will reset the receiver of the multi-channel buffered serial 
///	port and disable it.
///
/// @param iPortNo
///			Port number.
///
void McBSP_rxReset( int iPortNo )
{
	/* Take the Sub-address register address and write index address of SPCR1 to it. */
	*(unsigned int*)MCBSP_SPSA_ADDR(iPortNo) =  MCBSP_SPCR1_SUBADDR;
				
	/* Take the Sub-address Data register address and clear bit RRST. */
	*(unsigned int*)MCBSP_SPAD_ADDR(iPortNo) &= ~MASK_BIT(RRST);
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
