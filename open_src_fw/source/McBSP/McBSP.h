/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// McBSP module C header file.
///
/// <B>REVISION</B>
/// @li 09/26/2003 M.GAO	<br>
///     Initial creation.
///

#ifndef McBSP__H
#define McBSP__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"


/*-- SHARED DEFINITIONS -----------------------------------------------------*/
// Multi-Channel Buffered Serial Port Control Registers & Bits.
#define MCBSP_SPCR1_SUBADDR      0x00
#define MCBSP_SPCR2_SUBADDR      0x01
#define MCBSP_RCR1_SUBADDR       0x02
#define MCBSP_RCR2_SUBADDR       0x03
#define MCBSP_XCR1_SUBADDR       0x04
#define MCBSP_XCR2_SUBADDR       0x05
#define MCBSP_SRGR1_SUBADDR      0x06
#define MCBSP_SRGR2_SUBADDR      0x07
#define MCBSP_MCR1_SUBADDR       0x08
#define MCBSP_MCR2_SUBADDR       0x09
#define MCBSP_RCERA_SUBADDR      0x0a
#define MCBSP_RCERB_SUBADDR      0x0b
#define MCBSP_XCERA_SUBADDR      0x0c
#define MCBSP_XCERB_SUBADDR      0x0d
#define MCBSP_PCR_SUBADDR        0x0e            

#define RRST           0
#define RRDY           1
#define RFULL          2
#define RSYNC_ERR      3
#define RINTM          4
#define RINTM_SZ       2
#define CLKSTP        11
#define CLKSTP_SZ      2
#define RJUST         13
#define RJUST_SZ       2
#define DLB           15

// Multi-channel Serial Port Control Register 2 Bits.
#define XRST           0
#define XRDY           1
#define XEMPTY         2
#define XSYNC_ERR      3
#define XINTM          4
#define XINTM_SZ       2
#define GRST           6
#define FRST           7
#define SOFT           8
#define FREE           9

// Multi-channel Serial Port Pin Control Reg Bits.
#define CLKRP          0
#define CLKXP          1
#define FSRP           2
#define FSXP           3
#define DR_STAT        4
#define DX_STAT        5
#define CLKS_STAT      6
#define CLKRM          8
#define CLKXM          9
#define FSRM          10
#define FSXM          11
#define RIOEN         12
#define XIOEN         13


// Multi-channel Serial Port RX & TX Ctrl Reg 1 Bits.
#define RWDLEN1        5
#define RWDLEN1_SZ     3

#define RFRLEN1        8
#define RFRLEN1_SZ     7

#define XWDLEN1        5
#define XWDLEN1_SZ     3

#define XFRLEN1        8
#define XFRLEN1_SZ     7

// Multi-channel Serial Port RX & TX Ctrl Reg 2 Bits.
#define RDATDLY        0
#define RDATDLY_SZ     2

#define RFIG           2

#define RCOMPAND       3
#define RCOMPAND_SZ    2

#define RWDLEN2        5
#define RWDLEN2_SZ     3

#define RFRLEN2        8
#define RFRLEN2_SZ     7

#define RPHASE        15

#define XDATDLY        0
#define XDATDLY_SZ     2

#define XFIG           2

#define XCOMPAND       3
#define XCOMPAND_SZ    2

#define XWDLEN2        5
#define XWDLEN2_SZ     3

#define XFRLEN2        8
#define XFRLEN2_SZ     7

#define XPHASE        15

// Multi-channel Serial Port Sample Rate Gen Reg 1 Bits.
#define CLKGDV         0
#define CLKGDV_SZ      8

#define FWID           8
#define FWID_SZ        8

// Multi-channel Serial Port Sample Rate Gen Reg 2 Bits.
#define FPER           0
#define FPER_SZ       12

#define FSGM          12

#define CLKSM         13

#define CLKSP         14

#define GSYNC         15

// Multi-channel Serial Port Multi-Chan Ctrl Reg 1 Bits.
#define RMCM           0

#define RCBLK          2
#define RCBLK_SZ       3

#define RPABLK         5
#define RPABLK_SZ      2

#define RPBBLK         7
#define RPBBLK_SZ      2

// Multi-channel Serial Port Multi-Chan Ctrl Reg 2 Bits.
#define XMCM           0
#define XMCM_SZ        2

#define XCBLK          2
#define XCBLK_SZ       3

#define XPABLK         5
#define XPABLK_SZ      2

#define XPBBLK         7
#define XPBBLK_SZ      2

// Multi-channel Serial Port Rec Enable Register A Bits.
#define RCEA0          0
#define RCEA1          1
#define RCEA2          2
#define RCEA3          3
#define RCEA4          4
#define RCEA5          5
#define RCEA6          6
#define RCEA7          7
#define RCEA8          8
#define RCEA9          9
#define RCEA10        10
#define RCEA11        11
#define RCEA12        12
#define RCEA13        13
#define RCEA14        14
#define RCEA15        15

// Multi-channel Serial Port Rec Enable Register B Bits.
#define RCEB0          0
#define RCEB1          1
#define RCEB2          2
#define RCEB3          3
#define RCEB4          4
#define RCEB5          5
#define RCEB6          6
#define RCEB7          7
#define RCEB8          8
#define RCEB9          9
#define RCEB10        10
#define RCEB11        11
#define RCEB12        12
#define RCEB13        13
#define RCEB14        14
#define RCEB15        15

// Multi-channel Serial Port TX Enable Register A Bits.
#define XCEA0          0
#define XCEA1          1
#define XCEA2          2
#define XCEA3          3
#define XCEA4          4
#define XCEA5          5
#define XCEA6          6
#define XCEA7          7
#define XCEA8          8
#define XCEA9          9
#define XCEA10        10
#define XCEA11        11
#define XCEA12        12
#define XCEA13        13
#define XCEA14        14
#define XCEA15        15

// Multi-channel Serial Port TX Enable Register B Bits.
#define XCEB0          0
#define XCEB1          1
#define XCEB2          2
#define XCEB3          3
#define XCEB4          4
#define XCEB5          5
#define XCEB6          6
#define XCEB7          7
#define XCEB8          8
#define XCEB9          9
#define XCEB10        10
#define XCEB11        11
#define XCEB12        12
#define XCEB13        13
#define XCEB14        14
#define XCEB15        15

// CONFIGURATION REGISTER BIT and BITFIELD values.
// Serial Port Control Register SPCR.

#define INTM_RDY            0x00     /* R/X INT driven by R/X RDY             */
#define INTM_BLOCK          0x01     /* R/X INT driven by new multichannel blk*/
#define INTM_FRAME          0x02     /* R/X INT driven by new frame sync      */
#define INTM_SYNCERR        0x03     /* R/X INT generated by R/X SYNCERR      */

#define DLB_ENABLE          0x01     /* Enable Digital Loopback Mode          */
#define DLB_DISABLE         0x00     /* Disable Digital Loopback Mode         */

#define RXJUST_RJZF         0x00     /* Receive Right Justify Zero Fill       */
#define RXJUST_RJSE         0x01     /* Receive Right Justify Sign Extend     */
#define RXJUST_LJZF         0x02     /* Receive Left Justify Zero Fill        */

// Pin Control Register PCR.

#define CLKR_POL_RISING     0x01     /* R Data Sampled on Rising Edge of CLKR */
#define CLKR_POL_FALLING    0x00     /* R Data Sampled on Falling Edge of CLKR*/
#define CLKX_POL_RISING     0x00     /* X Data Sent on Rising Edge of CLKX    */
#define CLKX_POL_FALLING    0x01     /* X Data Sent on Falling Edge of CLKX   */
#define FSYNC_POL_HIGH      0x00     /* Frame Sync Pulse Active High          */
#define FSYNC_POL_LOW       0x01     /* Frame Sync Pulse Active Low           */

#define CLK_MODE_EXT        0x00     /* Clock derived from external source    */
#define CLK_MODE_INT        0x01     /* Clock derived from internal source    */

#define FSYNC_MODE_EXT      0x00     /* Frame Sync derived from external src  */
#define FSYNC_MODE_INT      0x01     /* Frame Sync dervived from internal src */

// Transmit Receive Control Register XCR/RCR.

#define SINGLE_PHASE        0x00     /* Selects single phase frames           */
#define DUAL_PHASE          0x01     /* Selects dual phase frames             */

#define MAX_FRAME_LENGTH    0x7f     /* maximum number of words per frame     */

#define WORD_LENGTH_8       0x00     /* 8 bit word length (requires filling)  */
#define WORD_LENGTH_12      0x01     /* 12 bit word length       ""           */
#define WORD_LENGTH_16      0x02     /* 16 bit word length       ""           */
#define WORD_LENGTH_20      0x03     /* 20 bit word length       ""           */
#define WORD_LENGTH_24      0x04     /* 24 bit word length       ""           */
#define WORD_LENGTH_32      0x05     /* 32 bit word length (matches DRR DXR sz*/

#define MAX_WORD_LENGTH     WORD_LENGTH_32

#define NO_COMPAND_MSB_1ST  0x00     /* No Companding, Data XFER starts w/MSb */
#define NO_COMPAND_LSB_1ST  0x01     /* No Companding, Data XFER starts w/LSb */
#define COMPAND_ULAW        0x02     /* Compand ULAW, 8 bit word length only  */
#define COMPAND_ALAW        0x03     /* Compand ALAW, 8 bit word length only  */

#define FRAME_IGNORE        0x01     /* Ignore frame sync pulses after 1st    */
#define NO_FRAME_IGNORE     0x00     /* Utilize frame sync pulses             */

#define DATA_DELAY0         0x00     /* 1st bit in same clk period as fsync   */
#define DATA_DELAY1         0x01     /* 1st bit 1 clk period after fsync      */
#define DATA_DELAY2         0x02     /* 1st bit 2 clk periods after fsync     */

// Sample Rate Generator Register SRGR./

#define MAX_SRG_CLK_DIV     0xFF     /* max value to divide Sample Rate Gen Cl*/
#define MAX_FRAME_WIDTH     0xFF     /* maximum FSG width in CLKG periods     */
#define MAX_FRAME_PERIOD    0x0FFF   /* FSG period in CLKG periods            */

#define FSX_DXR_TO_XSR      0x00     /* Transmit FSX due to DXR to XSR copy   */
#define FSX_FSG             0x01     /* Transmit FSX due to FSG               */

#define CLK_MODE_CLKS       0x00     /* Clock derived from CLKS source        */
#define CLK_MODE_CPU        0x01     /* Clock derived from CPU clock source   */

#define CLKS_POL_FALLING    0x01     /* falling edge generates CLKG and FSG   */
#define CLKS_POL_RISING     0x00     /* rising edge generates CLKG and FSG    */

#define GSYNC_OFF           0x00     /* CLKG always running                   */
#define GSYNC_ON            0x01     /* CLKG and FSG synched to FSR           */

///
/// McBSP operating mode definition.
typedef enum {
	MCBSP_NOOP = 0,   	
	MCBSP_RX   = 1,
	MCBSP_TX   = 2,
	MCBSP_RxTx = 3	
} McBSP_OPTYPE;

/* Macro LENGTH_TO_BITS definition. ------------------------------------------*/
/* Description : This macro will set up the given bit(s) value.
 *               This macro only works to set up a single bit or concatenated bits.
 * Inputs :
 *   input1 - number of bit(s)
 *   Return - Bit(s) map value for given length
 */
#define LENGTH_TO_BITS(length)          (~(0xffffffff << (length)))

/* Macro MASK_FIELD definition. ----------------------------------------------*/
/* Description : This macro will set up the given bit(s) value.
 *               This macro only works to set up a single bit or concatenated bits.
 * Inputs :
 *   input1 - iBitPosition   bit(s) position
 *   input2 - iLength        number of bit(s)
 *   input3 - iVal           value of bit(s) position
 *   Return - Set up the given bit(s) value.
 *
 */
#define MASK_FIELD(bit,length)          (LENGTH_TO_BITS(length) << (bit))

/* Macro MASK_BIT definition.-------------------------------------------------*/
/* Description : This macro will generate a bit mask given the input iBitPosition.
 *               This macro only works to generate bit mask for one bit at a time.
 * Inputs :
 *   input1 - Bit position of given register.
 *   Return - A mask for given bit.
 *
 */
#define MASK_BIT(iBitPosition) (1 << (iBitPosition))

/* Macro : FIELD_VAL definition. ---------------------------------------------*/
/* Description : This macro will set up the given bit(s) value.
 *               This macro only works to set up a single bit or concatenated bits.
 * Inputs :
 *   input1 - iBitPosition   bit(s) position
 *   input2 - iLength        number of bit(s)
 *   input3 - iVal           value of bit(s) position
 *   Return - Set up the given bit(s) value.
 */
#define FIELD_VAL(bit,length,val)       (MASK_FIELD(bit,length) & (val<<bit))

    
/*
 * Macro : McBSP_SPSA_ADDR
 * Description : This macro will get address of the sub-bank address register 
 *               given the input port number
 * Note:         That any write operation to this address needs to be done through 
 *				 pointer operation.
 * Inputs :
 *   			input1 -    int iBitPosition: Bit position of given register
 *return :      sub-band address register address value
 */
#define MCBSP_SPSA_ADDR(iPort_no)    (0x38 + (((iPort_no)%2)*0x10) - ((iPort_no/2)*0x04))

/*
 * Macro : McBSP_SPAD_ADDR
 * Description : This macro will get address of the sub-bank data register 
 *				 given the input port number. 
 * Note:	 	 that any read/write to this address needs to be done through 
 *				 pointer operation.
 * Inputs :
 *   input1 -    int iPort_no   Port number
 *   return -    Sub-bank Data Register Address value
 * 
 */
#define MCBSP_SPAD_ADDR(iPort_no)    (0x39 + (((iPort_no)%2)*0x10) - ((iPort_no/2)*0x04))

/*
 * Macro : MCBSP_DXR1_ADDR
 * Description : TThis macro will get address of the data transmit register 
 *               DXR1 given the input port number. 
 * Inputs :
 *   input1 -    iPort_no: port number
 *   return -     McBSP data transmit register 1 address 
 * 
 */
#define MCBSP_DXR1_ADDR(iPortNo)    ((MCBSP_ADDR(iPortNo)) + 0x03)

/*
 * Macro : MCBSP_DRR1_ADDR
 * Description : TThis macro will get address of the data receive register 
 *               DXR1 given the input port number. 
 * Inputs :
 *   input1 -    iPort_no: port number
 *   return -     McBSP data transmit register 1 address 
 * 
 */
#define MCBSP_DRR1_ADDR(port)    ((MCBSP_ADDR(port)) + 0x01)

/*
 * Macro : MCBSP_DXR2
 * Description : TThis macro will get address of the data transmit register 
 *               DXR2 given the input port number. 
 * Inputs :
 *   input1 -    iPort_no: port number
 *   return -     McBSP data transmit register 2 address 
 * 
 */
#define MCBSP_DXR2(port)         *(volatile unsigned int *)(MCBSP_DXR2_ADDR(port))

/*
 * Macro : MCBSP_DXR1
 * Description : TThis macro will get address of the data transmit register 
 *               DXR2 given the input port number. 
 * Inputs :
 *   input1 -    iPort_no: port number
 *   return -     McBSP data transmit register 2 address 
 * 
 */
#define MCBSP_DXR1(port)         *(volatile unsigned int *)(MCBSP_DXR1_ADDR(port))

/*
 * Macro : MCBSP_DRR1
 * Description : This macro will get address of the data receive register DRR1 given the input port number.  
 * Inputs :
 *   input1 -    int iPort_no   Port number
 *   return -    McBSP data receive register 1 address
 * 
 */
#define MCBSP_DRR1(port)         *(volatile unsigned int *)(MCBSP_DRR1_ADDR(port))

/*
 * Macro : MCBSP_DRR2
 * Description : This macro will get address of the data receive register DRR2 given the input port number.  
 * Inputs :
 *   input1 -    int iPort_no   Port number
 *   return -    McBSP data receive register 2 address
 * 
 */
#define MCBSP_DRR2(port)         *(volatile unsigned int *)(MCBSP_DRR2_ADDR(port))

/*
 * Macro : MCBSP_ADDR
 * Description : This macro will get address of MCBSP  
  * Inputs :
 *   input1 -    int iPort_no   Port number
 *   return -    MCBSP address value
 * 
 */
#define MCBSP_ADDR(iPortNo)         (0x020 + ((iPortNo)*0x08))+(((iPortNo)%2)*0x18)

#define MCBSP2_DXR1              *(volatile unsigned int *)(MCBSP_DXR1_ADDR(2))


/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/
void 				McBSP_init			(	int 			iPortNo,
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
										   	unsigned int 	iPcr_ctrl	);
									
void 				McBSP_rxReset		( int iPortNo );									
void 				McBSP_txReset		( int iPortNo ); 

__inline int McBSP_readRxStatus(int port_no)
{
    volatile unsigned int status;

   *(unsigned int*)MCBSP_SPSA_ADDR(port_no) = MCBSP_SPCR1_SUBADDR;
    status= (*(unsigned int*)MCBSP_SPAD_ADDR(port_no)  & 0x0002) >> 1 ;

   return (status);   
}

__inline int McBSP_readTxStatus(int port_no)
{
    volatile unsigned int status;

   *(unsigned int*)MCBSP_SPSA_ADDR(port_no) = MCBSP_SPCR2_SUBADDR;
    status= (*(unsigned int*)MCBSP_SPAD_ADDR(port_no)  & 0x0002) >> 1 ;

    return (status);     
}  

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* McBSP__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

