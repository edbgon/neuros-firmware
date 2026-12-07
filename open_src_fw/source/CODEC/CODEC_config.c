/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to set up Codec operation mode.
///
/// <B>REVISION</B>
/// @li 11/03/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/13/2004 M.GAO	<br>
/// 	BSCR affects external memory access speed, it needs
///		to be restored when MyFi is done.
/// @li 02/13/2004 M.GAO	<br>
///		Added linkIt style MyFi hidden feature support.
/// @li 02/26/2004 M.GAO	<br>
///		Reset Codec interface before switching mode.
/// @li 03/05/2004 M.GAO	<br>
///		Changed default FM recording gain to 12dB to match that of tuner.
/// @li 05/31/2004 M.GAO	<br>
///		Added mixer support.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../system/sys_main.h"
#include "codec.h"
#include "codec_assert.h"
#include "../fmxmit/xmit_inc.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
#define VOLUME_OFFSET 64

static void CODEC_setActiveState(COP_MODE);
static void CPLD_CODECClk(int);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(CODEC_config, ".sram0_resident")
///
/// Function initializes the codec given the inputs. This function 
///	will set up the corresponding DMA engines and initialize McBSP. 
///	DAC and ADC of the Codec will also be set to given state determined 
///	by eMode.
///
/// @param eMode
///			New Codec operation mode.
///
void CODEC_config( COP_MODE 	eMode) 
{ 
	if(Pcm.codecMode != eMode)
	{
		/* Halt DMA3 and CODEC_McBSP */
		CODEC_haltPcm(); 
		Pcm.codecMode = eMode;
		Pcm.getFunc = Pcm.newGetFunc;
		Pcm.putFunc = Pcm.newPutFunc; 
		
		CODEC_power(eMode);

		if( (eMode != COP_MIC_RECORD) )
		{ 	
		 	/* Reset the pipe object, initialize to zero frames. */
			PIPE_reset(&Pcm.pipe);	
	  	   	GEN_zeroOut((UINT16 *)Pcm.pipe.WrFrame.Frame, PCM_PIPE_FRAMELEN);
	  	    
	  	   	PIPE_writeNext(&Pcm.pipe);	
	  	   	GEN_zeroOut((UINT16 *)Pcm.pipe.WrFrame.Frame, PCM_PIPE_FRAMELEN);
	  	    
	  	   	PIPE_writeNext(&Pcm.pipe);	  	   
	  	  	Pcm.flag |= HAVE_NEXT_BLOCK;	
	  	}

		/* Initialize the pcm globals */							
		Pcm.flag &= ~(UPPER_HALF_BUF|STARTED_NEXT_BLOCK);
		Pcm.flag |= IS_MUTED;

		/* DMA3/DMA4 has higher priority, Interrupt source selected. */
		DMPREC |= 0x1840; 
	
		/* Set the FREE bit so that transfers not stop with emulator */
		//DMPREC |= 0x8000;	


		/* Setup DMA3 to connect to McBSP transmitter to send out audio data. */  
	  	
	  	/* point to DMSRC3 register */
	  	DMSBAR = DMSRC3_SUBADDR;     			
	  	
	  	/* DMSRC3 = Transmit buffer pong address */
	  	DMSBAI = (int)Pcm.pipe.RdFrame.Frame;	
	  	
	  	/* DMDST3 = CODEC_McBSP data transmit register */
	  	DMSBAI = MCBSP_DXR1_ADDR(CODEC_McBSP); 
  	
	  	/* DMCTR3 = Transmit buffer size (2 words in sample--left/right) 
	  	** 2 words per frame, 64 frames per block. 
	  	*/
	  	DMSBAI = 1;                     		
	
	  	/* Modification of CODEC_McBSP definition will cause changes here. */
	  	/* DMSFC3 = McBSP0 transmit sync event	frames = # of samples */
	  	DMSBAI = 0x2000+(PCM_CHANNEL_BUFLEN-1);
                                  			

	  	/* DMMCR3 = Auto-init, 
	  	** interrupt at block complete, 
	  	** DMA interrupt enabled, 
	  	** decrement mode (auto-init)
		*/
	  	DMSBAI = 0xc541;              			
	  	
	  	DMSBAR = DMIDX0_SUBADDR;  	
	  	
	  	
	  	/* DMIDX0 = step to next sample in frame */
	  	DMSBAN = PCM_CHANNEL_BUFLEN; 			
	  	
	  	DMSBAR = DMFRI0_SUBADDR;
	  	
	  	/* DMFRI0 = step to next frame */
	  	DMSBAN = (unsigned short)(1 - PCM_CHANNEL_BUFLEN);		
	  	
	  	
	  	DMSBAR = DMGSA_SUBADDR;
	  	
	  	/* DMGSA = Transmit buffer pong address */
	  	DMSBAI = (int)Pcm.pipe.RdFrame.NextFrame;
  	

	  	/* DMGDA = McBSP0 data transmit register */
	  	DMSBAI = MCBSP_DXR1_ADDR(CODEC_McBSP); 	
	
	  	/* DMGCR = Transmit buffer size (2 words in sample--left/right) */
	  	DMSBAI = 1;                     		
	  	
	  	
	  	/* DMGFR = McBSP0 transmit sync event frames = # of samples */
	  	DMSBAI = 0x2000+(PCM_CHANNEL_BUFLEN-1);
						
		
		/* Setup DMA4 to connect to McBSP receiver to receive audio data. */   
		DMSBAR = DMSRC4_SUBADDR;
		
		/* DMA source:	CODEC_McBSP receiver address */
		DMSBAI = MCBSP_DRR1_ADDR(CODEC_McBSP); 
			
		/* DMA destination: BUF_input, which MUST be a circular buffer.*/
		DMSBAI = (int)BUF_output;  	   		
	
		/* DMCTR4 = Transmit buffer size (2 words in sample--left/right) */	
		DMSBAI = 4*PCM_CHANNEL_BUFLEN;			


	  	/* Modification of CODEC_McBSP definition will cause changes here. */
		/* DMSFC4 = McBSP0 receiver sync event */  		
		DMSBAI = 0x1000;                   		
	
	  	
	  	/* DMMCR4 = No Auto-init 
		**	DMA in ABU mode
		**	DMA interrupt occurs at half-buffer filled
		**	DMA index address autoincrement step: one word
		**	DMA in single word mode    
		**	DMA postincrement wiht index offset, similiar with DMA3.
		*/
	  	DMSBAI = 0x7045;      
	
		
		/* clear the DMA3/4 interrupt here to prevent malfunction. */
		IFR |= 0x1800;	

		/* Unmute Codec & start DMA3/4. */ 
		CODEC_setActiveState(eMode); 		

		/* Initialize CODEC_McBSP. */ 
		McBSP_init(CODEC_McBSP,                                   	/* port number */
	
			/* Digital Loop back, just for testing. */
		 	//FIELD_VAL(DLB,     1,          1                  )|   /* spcr1 */
	
	    	FIELD_VAL(RINTM,	 RINTM_SZ,	INTM_RDY           )|   /* spcr1 */
	    	FIELD_VAL(RJUST,     RJUST_SZ,   RXJUST_RJSE        )|   /* spcr1 */
	    	FIELD_VAL(CLKSTP,    CLKSTP_SZ,  0                  )|   /* spcr1 */
	    	FIELD_VAL(RRST,      1,          1                  ),   /* spcr1 - receiver is enabled */
	
	    	FIELD_VAL(FREE,      1,          1                  )|   /* spcr2 - free running mode is enabled */
	    	FIELD_VAL(SOFT,      1,          1                  )|   /* spcr2 - don't care. */
	    	FIELD_VAL(XINTM,     XINTM_SZ,   INTM_RDY           )|   /* spcr2 */
	    	FIELD_VAL(XRST,      1,          1                  )|   /* spcr2 - transmittor is enabled */
	    	FIELD_VAL(GRST,      1,          1                  )|   /* spcr2 */
	    	FIELD_VAL(FRST,      1,          0                  ),   /* spcr2 - Frame sync is provided by Codec */
	
	    	FIELD_VAL(RWDLEN1,   RWDLEN1_SZ, WORD_LENGTH_16     )|   /* rcr1 - 16 bits per word */
	    	FIELD_VAL(RFRLEN1,   RFRLEN1_SZ, 1                  ),   /* rcr1 - 2 words per frame */
	
	    	FIELD_VAL(RDATDLY,   RDATDLY_SZ, DATA_DELAY0        )|   /* rcr2 - N/A */
	    	FIELD_VAL(RFIG,      1,          FRAME_IGNORE       )|   /* rcr2 - N/A */
	    	FIELD_VAL(RCOMPAND,  RCOMPAND_SZ,NO_COMPAND_MSB_1ST )|   /* rcr2 - N/A */
	    	FIELD_VAL(RWDLEN2,   RWDLEN2_SZ, WORD_LENGTH_16     )|   /* rcr2 - N/A */
	    	FIELD_VAL(RFRLEN2,   RFRLEN2_SZ, 0                  )|   /* rcr2 - N/A */
	    	FIELD_VAL(RPHASE,    1,          SINGLE_PHASE       ),   /* rcr2 - N/A */
	
	    	FIELD_VAL(XWDLEN1,   XWDLEN1_SZ, WORD_LENGTH_16     )|   /* xcr1 - 16-bit words in the first phase */
	    	FIELD_VAL(XFRLEN1,   XFRLEN1_SZ, 1                  ),   /* xcr1 - 2 words in the first phase */
	
	    	FIELD_VAL(XDATDLY,   XDATDLY_SZ, DATA_DELAY0        )|   /* xcr2 - delay data clocks from frame sync. */
	    	FIELD_VAL(XFIG,      1,          FRAME_IGNORE       )|   /* xcr2 - ignore extraneous frame syncs */
	    	FIELD_VAL(XCOMPAND,  XCOMPAND_SZ,NO_COMPAND_MSB_1ST )|   /* xcr2 - MSB align data (no companding) */
	    	FIELD_VAL(XWDLEN2,   XWDLEN2_SZ, WORD_LENGTH_16     )|   /* xcr2 - N/A */
	    	FIELD_VAL(XFRLEN2,   XFRLEN2_SZ, 0                  )|   /* xcr2 - N/A */
	    	FIELD_VAL(XPHASE,    1,          SINGLE_PHASE       ),   /* xcr2 - single phase frame */
	
			0,																			/* srgr1 - N/A */
			0,																			/* srgr2 - N/A */
	
	    	FIELD_VAL(RMCM,      1,          0                  ),   /* mcr1 - all 128 RX channels are enabled */
	    	FIELD_VAL(XMCM,      XMCM_SZ,    0                  ),   /* mcr2 - all 128 TX channels are enabled */
	    	0,                                                       /* rcera - N/A */
	    	0,                                                       /* rcerb - N/A */
	    	0,                                                       /* xcera - N/A */
	    	0,                                                       /* xcerb - N/A */
	
	    	FIELD_VAL(CLKRP,     1,          CLKR_POL_FALLING   )|   /* pcr - N/A */
	    	FIELD_VAL(CLKXP,     1,          CLKX_POL_FALLING   )|   /* pcr - transmit data sampled on falling edge of CLKX */
	    	FIELD_VAL(FSRP,      1,          FSYNC_POL_HIGH     )|   /* pcr - N/A */
	    	FIELD_VAL(FSXP,      1,          FSYNC_POL_HIGH     )|   /* pcr - frame sync pulse (FSX) is active high */
	    	FIELD_VAL(CLKRM,     1,          CLK_MODE_EXT       )|   /* pcr - CLKR is an input pin */
	    	FIELD_VAL(CLKXM,     1,          CLK_MODE_EXT       )|   /* pcr - CLKX is an intput pin */
	    	FIELD_VAL(FSRM,      1,          FSYNC_MODE_EXT     )|   /* pcr - FSR is an input pin */
	    	FIELD_VAL(FSXM,      1,          FSYNC_MODE_EXT     )    /* pcr - FSX is an input */
	
	  	);
	  	
		// Wait till codec interface stablized before bringing up volume. We'll 
		// lose 50ms music here.
		//if( eMode & (COP_MUSIC|COP_TUNER|COP_ILINK|COP_LINE_RECORD|COP_FM_RECORD|COP_AUTOSCAN|COP_TUNER_MIC) )
		//{
		//    SYS_delayMicrosecond(50000);
	    //    CODEC_hpVolume(sysParam.volume);
	    //}
	}
	else 
	{
		SWI_disable();
		Pcm.getFunc = Pcm.newGetFunc;
		Pcm.putFunc = Pcm.newPutFunc;
		SWI_enable();
	}	
} 


#pragma CODE_SECTION(CODEC_hpVolume, ".sram0_resident")
///
/// Function controls headphone volume.
///
/// @param volume
///			New headphone volume.
///
void CODEC_hpVolume(int volume)
{
	/* Simultaneously update left/right channel???. */
	if(volume) volume += VOLUME_OFFSET;
	
	CODEC__spiWrite(AIC23REG_LHDPHONE | 0x100 | volume);
	//CODEC__spiWrite(AIC23REG_RHDPHONE | 0x100 | volume);	
}


#pragma CODE_SECTION(CODEC_gain, ".sram0_resident")
///
/// Function controls channel gain.
///
void CODEC_gain(void)
{
	int i;
	
	if(Pcm.codecMode & COP_MIC_RECORD)
	{
		if(sysParam.micGain == MAX_MIC_GAIN)
			CODEC__spiWrite(AIC23REG_APATH | 0x005); // +20dB
		else 
			CODEC__spiWrite(AIC23REG_APATH | 0x004); // +0dB
	}
	else
	{		
		i = 0x1f - ((MAX_LINE_GAIN - sysParam.gain)*2)/3;
		CODEC__spiWrite(AIC23REG_LLNVOL | 0x100 + i); 
	}
}


#pragma CODE_SECTION(CODEC_setHandle, ".sram0_resident")
///
/// Function sets up the PCM get/put handle.
///
/// @param getHdl
///			PCM get handle.
/// @param putHdl
///			PCM put handle.
/// @param decode
///			PCM decoder handle.
/// @param encode
///			PCM encoder handle.
///
void CODEC_setHandle(	PFPCMGET getHdl, 
						PFPCMPUT putHdl,
						PFPCMDEC decode, 
						PFPCMENC encode)
{
	if(getHdl) 	Pcm.newGetFunc = getHdl;
	else		Pcm.newGetFunc = CODEC__defaultPcmGet;
	if(putHdl) 	Pcm.newPutFunc = putHdl;
	else		Pcm.newPutFunc = CODEC__defaultPcmPut;
	if(decode)	Pcm.decode = decode;
	if(encode) 	Pcm.encode = encode;
}


#pragma CODE_SECTION(CODEC_power, ".sram0_resident")
///
/// Function controls the power ON/OFF of the codec DAC and ADC. 
///
/// @param eMode
///			New Codec operation mode.
///
void CODEC_power(COP_MODE eMode)
{
	// Shut down DMA before Codec to prevent "pops".
	CODEC_setActiveState(COP_POWERDOWN);
	
	if(eMode & COP_POWERDOWN)
	{
		// Turn off DSP clock out, disable codec clock.
		CPLD_CODECClk(2);
	}
	
	else if( eMode & (COP_ILINK|COP_FMXMIT) )
	{
		/* Choose to use internal clock. */
		CPLD_CODECClk(1);
	}
	
	// Always use external clock else, thus to disable clock out pin and 
	// conserve power.
	else
	{
		/* Choose to use external clock. */
		CPLD_CODECClk(0);
	}

	switch(eMode)
	{
        //case COP_POWERDOWN:
			// Do NOT power down codec, thus to prevent power up pop.
		//	break;

		case COP_MIC_RECORD:
			//CODEC__spiWrite(AIC23REG_RESET);
			CODEC__spiWrite(AIC23REG_PWRDOWN | 0x069);
			CODEC__spiWrite(AIC23REG_APATH | 0x004);
			CODEC__spiWrite(AIC23REG_DPATH | 0x000);
			CODEC__spiWrite(AIC23REG_SRC | 0x23);
			CODEC__spiWrite(AIC23REG_DAUDIOI | 0x63);
			CODEC__spiWrite(AIC23REG_DIACTV | 0x01);

			//SYS_delayMicrosecond(200000);
			break; 

		case COP_TUNER_MIC:
			//CODEC__spiWrite(AIC23REG_RESET);
			CODEC__spiWrite(AIC23REG_PWRDOWN | 0x060);
			CODEC__spiWrite(AIC23REG_APATH | 0x0015);
			CODEC__spiWrite(AIC23REG_DPATH | 0x0001);
			CODEC__spiWrite(AIC23REG_SRC | 0x23);
			CODEC__spiWrite(AIC23REG_DAUDIOI | 0x63);
			CODEC__spiWrite(AIC23REG_DIACTV | 0x01);
	   		break;			

		case COP_AUTOSCAN:
			//CODEC__spiWrite(AIC23REG_RESET);
			CODEC__spiWrite(AIC23REG_PWRDOWN | 0x062);
			CODEC__spiWrite(AIC23REG_APATH | 0x012);
			CODEC__spiWrite(AIC23REG_DPATH | 0x000);
			CODEC__spiWrite(AIC23REG_SRC | 0x23);
			CODEC__spiWrite(AIC23REG_DAUDIOI | 0x63);
			CODEC__spiWrite(AIC23REG_LLNVOL | 0x11f);			
			// 0dB headphone output.
			CODEC__spiWrite(AIC23REG_LHDPHONE | 0x100 | 0x079);
			CODEC__spiWrite(AIC23REG_DIACTV | 0x01);
			break;
			
		case COP_TUNER:		
			//CODEC__spiWrite(AIC23REG_RESET);
			CODEC__spiWrite(AIC23REG_PWRDOWN | 0x062);
			CODEC__spiWrite(AIC23REG_APATH | 0x012);
			CODEC__spiWrite(AIC23REG_DPATH | 0x000);
			CODEC__spiWrite(AIC23REG_SRC | 0x23);
			CODEC__spiWrite(AIC23REG_DAUDIOI | 0x63);
			CODEC__spiWrite(AIC23REG_LLNVOL | 0x11f);			
			CODEC__spiWrite(AIC23REG_DIACTV | 0x01);
			break;
			
		case COP_LINE_RECORD:
			//CODEC__spiWrite(AIC23REG_RESET);
			CODEC__spiWrite(AIC23REG_PWRDOWN | 0x062);
			CODEC__spiWrite(AIC23REG_APATH | 0x012);
			CODEC__spiWrite(AIC23REG_DPATH | 0x000);
			CODEC__spiWrite(AIC23REG_SRC | 0x23);
			CODEC__spiWrite(AIC23REG_DAUDIOI | 0x63);
			CODEC__spiWrite(AIC23REG_LLNVOL | 0x117);			
			CODEC__spiWrite(AIC23REG_RLNVOL | 0x117);			
			// 0dB headphone output.
			CODEC__spiWrite(AIC23REG_LHDPHONE | 0x100 | 0x079);
			CODEC__spiWrite(AIC23REG_DIACTV | 0x01);
			break;
			
		case COP_FM_RECORD:
			//CODEC__spiWrite(AIC23REG_RESET);
			CODEC__spiWrite(AIC23REG_PWRDOWN | 0x062);
			CODEC__spiWrite(AIC23REG_APATH | 0x012);
			CODEC__spiWrite(AIC23REG_DPATH | 0x000);
			CODEC__spiWrite(AIC23REG_SRC | 0x23);
			CODEC__spiWrite(AIC23REG_DAUDIOI | 0x63);
			CODEC__spiWrite(AIC23REG_LLNVOL | 0x11f);			
			CODEC__spiWrite(AIC23REG_RLNVOL | 0x11f);			
			CODEC__spiWrite(AIC23REG_DIACTV | 0x01);
			break; 
			
		case COP_MUSIC:  
			//CODEC__spiWrite(AIC23REG_RESET);
			#ifdef MIXER_SUPPORT
			CODEC__spiWrite(AIC23REG_PWRDOWN | 0x061);
			CODEC__spiWrite(AIC23REG_APATH | 0x015);
			CODEC__spiWrite(AIC23REG_DPATH | 0x000);
			CODEC__spiWrite(AIC23REG_SRC | 0x23);
			CODEC__spiWrite(AIC23REG_DAUDIOI | 0x63);
			CODEC__spiWrite(AIC23REG_DIACTV | 0x01);
			#else
			CODEC__spiWrite(AIC23REG_PWRDOWN | 0x067);
			CODEC__spiWrite(AIC23REG_APATH | 0x012);
			CODEC__spiWrite(AIC23REG_DPATH | 0x000);
			CODEC__spiWrite(AIC23REG_SRC | 0x23);
			CODEC__spiWrite(AIC23REG_DAUDIOI | 0x63);
			CODEC__spiWrite(AIC23REG_DIACTV | 0x01);
			#endif
			break;
		
		case COP_ILINK:
			CODEC__spiWrite(AIC23REG_RESET);
			CODEC__spiWrite(AIC23REG_PWRDOWN | 0x062);
			CODEC__spiWrite(AIC23REG_APATH | 0x012);
			CODEC__spiWrite(AIC23REG_DPATH | 0x001);
			CODEC__spiWrite(AIC23REG_SRC | 0x3f);
			CODEC__spiWrite(AIC23REG_DAUDIOI | 0x43);
			CODEC__spiWrite(AIC23REG_LLNVOL | 0x17);			
			CODEC__spiWrite(AIC23REG_RLNVOL | 0x17);		
			CODEC__spiWrite(AIC23REG_DIACTV | 0x01);
			break;
					
		case COP_FMXMIT:
			#ifdef MIXER_SUPPORT
			CODEC__spiWrite(AIC23REG_RESET);
			CODEC__spiWrite(AIC23REG_PWRDOWN | 0x061);
			CODEC__spiWrite(AIC23REG_APATH | 0x014);
			CODEC__spiWrite(AIC23REG_DPATH | 0x001);
			CODEC__spiWrite(AIC23REG_SRC | 0x3f);
			CODEC__spiWrite(AIC23REG_DAUDIOI | 0x43);
			CODEC__spiWrite(AIC23REG_LLNVOL | 0x17);			
			CODEC__spiWrite(AIC23REG_RLNVOL | 0x17);		
			CODEC__spiWrite(AIC23REG_LHDPHONE | 0x100);			
			CODEC__spiWrite(AIC23REG_RHDPHONE | 0x100);		
			CODEC__spiWrite(AIC23REG_DIACTV | 0x01);
			#else
			CODEC__spiWrite(AIC23REG_RESET);
			CODEC__spiWrite(AIC23REG_PWRDOWN | 0x062);
			CODEC__spiWrite(AIC23REG_APATH | 0x012);
			CODEC__spiWrite(AIC23REG_DPATH | 0x001);
			CODEC__spiWrite(AIC23REG_SRC | 0x3f);
			CODEC__spiWrite(AIC23REG_DAUDIOI | 0x43);
			CODEC__spiWrite(AIC23REG_LLNVOL | 0x17);			
			CODEC__spiWrite(AIC23REG_RLNVOL | 0x17);		
			CODEC__spiWrite(AIC23REG_LHDPHONE | 0x100);			
			CODEC__spiWrite(AIC23REG_RHDPHONE | 0x100);		
			CODEC__spiWrite(AIC23REG_DIACTV | 0x01);
			#endif
			break;
	}	
}


#pragma CODE_SECTION(CODEC_setActiveState, ".sram0_resident")
// Function sets up the interrupt bit mask to determine which interrupt will 
// bring up the PCM function. This function will enable corresponding 
// DMA channel as well. 				
static void CODEC_setActiveState(COP_MODE eMode)
{
	/* Let's always start from CODEC_PWDN state. */
	IMR &= ~DMA4_INT;		/* Disable DMA4 interrupt*/
	IMR &= ~DMA3_INT;   	/* Disbale DMA3 interrupt*/
	DMPREC &= ~0x0018; 		/* DMA3,DMA4 disabled */

	if(eMode&COP_MIC_RECORD)
	{
		IMR |= DMA4_INT;	/* Enable DMA4 interrupt */
 		DMPREC |= 0x0010;   /* DMA4 enable */  
	}
	else if(eMode &(COP_MUSIC|COP_FMXMIT) )
	{
		IMR |= DMA3_INT;    /* enable DMA3 interrupt */   
 		DMPREC &= ~0x0010;  /* DMA4 disabled */
 		DMPREC |= 0x0008;   /* DMA3 enable */
	}
	else if(eMode &(COP_TUNER|COP_LINE_RECORD|COP_FM_RECORD|COP_ILINK|COP_AUTOSCAN) )
	{
		IMR |= DMA3_INT;	/* Enable DMA3 interrupt  */
		/* To sync the Pipe operation */
		IMR |= DMA4_INT;	/* enabale DMA4 interrupt */
 		DMPREC |= 0x0018;  	/* DMA3 enable, DMA4 enable */
	}
}


#pragma CODE_SECTION(CODEC_haltPcm, ".sram0_resident")
// Function halts PCM hardware.
void CODEC_haltPcm(void)
{
	DMPREC &= ~0x0008;                    /* DMA3 disabled */ 
	DMPREC &= ~0x0010;                    /* DMA4 disabled */ 

	IMR &= ~DMA4_INT;		/* Disable DMA4 interrupt*/
	IMR &= ~DMA3_INT;   	/* Disbale DMA3 interrupt*/

	McBSP_txReset(CODEC_McBSP);
	McBSP_rxReset(CODEC_McBSP);  
	Pcm.codecMode = COP_PCMHALTED;
}


#pragma CODE_SECTION(CPLD_CODECClk, ".sram0_resident")
// Function control Codec clock source.
static void CPLD_CODECClk(int Source )
{
	int i;
	
	if (Source == 1)
	{
		CODEC_CLKSRC = 0x0;		// set to CLKOUT as the source for the clock, /2
	}
	
	else if(Source == 0)
	{
		i = CODEC_CLKSRC;		// reset pin, select 12MHz clock as the clock source for CODEC
	}
	else
	{
		// This must be the power down mode.
		// set to CLKOUT as the source for the clock
		CODEC_CLKSRC = 0x0;		
	}
	
	if( Source == 1)
	{
		SYS_CLOCKOUTNEEDED();
	}
	else
	{
		SYS_CLOCKOUTNOTNEEDED();
	}
}

#pragma CODE_SECTION(CODEC_mute, ".sram0_resident")
///
/// Function mute the codec interface.
///
void CODEC_mute(void)
{
	StereoMod.Mute = 1;
	if( Pcm.codecMode &(COP_MIC_RECORD|COP_LINE_RECORD|COP_FM_RECORD) )
	{
		CODEC__spiWrite(AIC23REG_APATH | 0x004); 		
		CODEC__spiWrite(AIC23REG_LLNVOL | 0x100); 
	}
	else CODEC_hpVolume(0);
}

#pragma CODE_SECTION(CODEC_unmute, ".sram0_resident")
///
/// Function unmute the codec interface.
///
void CODEC_unmute(void)
{
	StereoMod.Mute = 0;
	
	if( Pcm.codecMode &(COP_MIC_RECORD|COP_LINE_RECORD|COP_FM_RECORD) )
		CODEC_gain();
	else CODEC_hpVolume(sysParam.volume);	
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
