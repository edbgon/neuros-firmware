/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provide Codec PCM handles for normal playback and myfi.
///
/// <B>REVISION</B>
/// @li 11/03/2003 M.GAO	<br>
///     Initial creation.
/// @li 02/13/2004 M.GAO	<br>
///		LinkIt style MyFi hidden feature support.
/// @li 03/08/2004 M.GAO	<br>
///		Added MyFi MFT support.
/// @li 05/31/2004 M.GAO	<br>
///		Added mixer support.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../system/sys_hiddenfeature.h"
#include "codec.h"
#include "codec_assert.h"
#include "../audio/audio.h"
#include "../audio/audio_eq.h"
#include "../audio/audio_xfeed.h"
#include "../fmxmit/xmit_inc.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
// LinkIt mode shares these two globals with Radio.
extern int * leftChannel;
extern int * rightChannel;

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(CODEC_playPcmPut, ".decoder_code")
///
/// Function serves as the normal playback PCM data put handle.
///
/// @param pcmBuf
///			PCM data buffer.
/// @param len
///			Pending PCM data length in words.
///
void CODEC_playPcmPut(int * pcmBuf, int len)
{
	int * pData;
	int * pRight = pcmBuf+len/2;

	#ifdef DJ_SUPPORT
	// loop over speed control.
	while(1)
	#endif
	{	
		#ifdef DJ_SUPPORT
		if(AUDIO_speedIsOutputBufferFull()) break;
		#endif

		/* Setup sample rate conversion output buffer. */
		// This could be opted out in the future, to have PCM put to a buffer at fixed 
		// position.
		ASRC_setOutput(&LeftSRC, pcmBuf);				
		ASRC_setOutput(&RightSRC, pRight);       
	
		/* check for a change in sample rate and reset SRC if needed */
		if (Pcm.flag&SAMPLE_RATE_CHANGED) 
		{
			/* set sample rate */
			ASRC_setInputRate(&LeftSRC, Pcm.sampleRate);
			ASRC_setInputRate(&RightSRC, Pcm.sampleRate);
			PCM_samplerateNotChanged();
		}
            
		/* loop over sample rate converter until output buffers are filled */
		while (ASRC_isOutputBufferFull(&LeftSRC) == 0) 
		{
			/* get another input block if needed */
			if (ASRC_isInputBufferEmpty(&LeftSRC)) 
			{
				pData = Pcm.decode();
				
		 		if( NULL == pData)
		 		{
		 			// Decoder data is not ready, 
		 			// Zero sending out.
		 			GEN_zeroOut((UINT16*)pcmBuf, len);
					return;
				}
				else
				{
					ASRC_setInput(&LeftSRC, pData);
					ASRC_setInput(&RightSRC, pData + SRC_inputBufferSize());
				}
			}
	
			/* run the left and right channels */
			ASRC_apply(&LeftSRC);
			ASRC_apply(&RightSRC);
		}
		
		#ifdef DJ_SUPPORT
  		if(AUDIO_speedFIR(pcmBuf, pRight)) break;
  		#endif

	}
	
	#ifdef DJ_SUPPORT
	AUDIO_speedGetSample(pcmBuf, pRight);
	#endif
	
	AEQ_apply(0, pcmBuf, PCM_CHANNEL_BUFLEN);
	AEQ_apply(1, pRight, PCM_CHANNEL_BUFLEN);
	AXF_apply(pcmBuf, pRight, PCM_CHANNEL_BUFLEN);	// bobris: crossfeed
	
	#ifdef MIXER_SUPPORT
	{
		unsigned short ii;
		for (ii = 0; ii < PCM_CHANNEL_BUFLEN; ii++)
		{
			*pcmBuf = (*pcmBuf+*leftChannel)/2;
			*pRight = (*pRight+*rightChannel)/2;
			pcmBuf++;
			pRight++;
			leftChannel++;
			rightChannel++;
		}
	}
	#endif
}

#pragma CODE_SECTION(CODEC_myfiPcmPut, ".decoder_code")
///
/// Function serves as the MyFi playback PCM data put handle.
///
/// @param pcmBuf
///			PCM data buffer.
/// @param len
///			Pending PCM data length in words.
///
void CODEC_myfiPcmPut(int * pcmBuf, int len)
{
	int 	i;
	int * 	pData;
	int * 	pDstLeft;
	int * 	pDstRight;

	if (XMIT_CompressBuffer( &EncoderBuffer ))
	// if the input buffer has less than the required number of samples
	// and the output buffer has less than 64 samples ready to go, we need
	// to decode more MP3 and perform SRC on it.
	// For the input buffer, there are always 11 extra samples left over
	// from the previous frame for the taps of the FIR filter.
	{
		pDstLeft = EncoderBuffer.pSumInput;
		pDstRight = EncoderBuffer.pDiffInput;	 			
		
		/* Setup sample rate conversion output buffer. */
		ASRC_setOutput(&LeftSRC, pDstLeft);
		ASRC_setOutput(&RightSRC, pDstRight);       

		/* check for a change in sample rate and reset SRC if needed */
		if (Pcm.flag&SAMPLE_RATE_CHANGED) 
		{
			/* set sample rate */
			ASRC_setInputRate(&LeftSRC, Pcm.sampleRate);
			ASRC_setInputRate(&RightSRC, Pcm.sampleRate);
			PCM_samplerateNotChanged();
		}
		
		/* loop over sample rate converter until output buffers are filled */
		while (ASRC_isOutputBufferFull(&LeftSRC) == 0) 
		{
			/* get another input block if needed */
			if (ASRC_isInputBufferEmpty(&LeftSRC)) 
			{
				pData = Pcm.decode();
	
		 		if( NULL == pData)
		 		{
		 			// Decoder data is not ready, 
		 			// Zero sending out.
		 			GEN_zeroOut((UINT16*)pcmBuf, len);
					return;
				}
				else
				{
					ASRC_setInput(&LeftSRC, pData);
					ASRC_setInput(&RightSRC, pData + SRC_inputBufferSize());
				}
			}
	
			/* run the left and right channels */
			ASRC_apply(&LeftSRC);
			ASRC_apply(&RightSRC);
		}
		
		EncoderBuffer.Samples += PCM_CHANNEL_BUFLEN;					
	}

	// by the time we get here, we should have at least 26 samples (+11 previous samples)
	// available in the input buffers.
	DifSRCData.Input = EncoderBuffer.pDiffOutput;
	SumSRCData.Input = EncoderBuffer.pSumOutput;
	DifSRCData.Output = SRCBuffer.pDiffInput;
	SumSRCData.Output = SRCBuffer.pSumInput;

	while (SRCBuffer.Samples < PCM_CHANNEL_BUFLEN)
	/* If there are not enough samples after the SRC, then
	 * we need to run the SRC until there are enough samples */
	{
		/* SRC Automatically updates the input and output pointers. */
		XMIT_SRC(&SumSRCData);
		XMIT_SRC(&DifSRCData);
		SRCBuffer.Samples += XMIT_OUTPUT;
		EncoderBuffer.Samples -= XMIT_SAMPLES;
	}

	/* Update pointers */			
	EncoderBuffer.pDiffOutput = DifSRCData.Input;
	EncoderBuffer.pSumOutput = SumSRCData.Input;
	SRCBuffer.pDiffInput = DifSRCData.Output;
	SRCBuffer.pSumInput = SumSRCData.Output;
	/* Now, enough up-sampled data is in the SRC Output buffers.
 	* we can not process the data and put it in the output buffer.
 	* Then, we need to compress the SRC Output Buffers. */
	EnergyInputLeft.pInput =  StereoMod.pSum = SRCBuffer.pSumOutput;
	EnergyInputRight.pInput = StereoMod.pDiff = SRCBuffer.pDiffOutput;
			
	SRCBuffer.pSumOutput += PCM_CHANNEL_BUFLEN;			
	SRCBuffer.pDiffOutput += PCM_CHANNEL_BUFLEN;
	SRCBuffer.Samples -= PCM_CHANNEL_BUFLEN;

	pDstLeft = pcmBuf;
	pDstRight = pcmBuf + len/2;

	//' Now, let's take this data and put it into the EncoderBuffers
	//' Apply all filters (15kHz and pre-emphasis here)
	//' Also apply all summing of the left and right channels
	//' and the difference of the left and right channels.
	StereoMod.OutputRight = pDstRight;
	StereoMod.OutputLeft = pDstLeft;
	
	#ifdef MIXER_SUPPORT
	{
		int 	ii,
			   *pL,
			   *pR;
					   
		pL = StereoMod.pDiff;
		pR = StereoMod.pSum;
		for (ii = 0; ii < PCM_CHANNEL_BUFLEN; ii++)
		{
			*pL = (*pL+*leftChannel)/2;
			*pR = (*pR+*rightChannel)/2;
			pL++;
			pR++;
			leftChannel++;
			rightChannel++;
		}
	}
	#endif


	for (i = 0; i < PCM_CHANNEL_BUFLEN; i++)
	{
		// Not enought mips for this.
		//XMIT_Energy(&EnergyInputLeft);
		//XMIT_Energy(&EnergyInputRight);
		#if 0	// 11/13/02
			FIRPremphasisLeftTaps[0] = *pSrcLeft;
			FIRPremphasisRightTaps[0] = *pSrcRight;
			*pSrcLeft++ = XMIT_PreemphasisFIR(&FIRPremphasisLeft);
			*pSrcRight++ = XMIT_PreemphasisFIR(&FIRPremphasisRight);
		#endif

		CarrierGen(&Carrier);
		//XMIT_SumDiff(&StereoMod);
		XMIT_Modulator(&StereoMod);
	}
				
	XMIT_CompressBuffer(&SRCBuffer);
				
	/*remove the EQ apply for MIPs limit*/
	/* Let's apply EQ here. */
	/*
	EQ_apply(&LeftEQ, pDstLeft, pDstLeft);
	EQ_apply(&RightEQ, pDstRight, pDstRight);
	*/
}


#pragma CODE_SECTION(CODEC_linkitPcmPut, ".decoder_code")
///
/// Function serves as the linkIt mode PCM data put handle.
///
/// @param pcmBuf
///			PCM data buffer.
/// @param len
///			Pending PCM data length in words.
///
void CODEC_linkitPcmPut(int * pcmBuf, int len)
{
	int i;
	
	/*if(SYS_HF_myfiTest())
	{
		st_AUDIO_OSCILLATOR LeftTestTone;
		st_AUDIO_OSCILLATOR RightTestTone;
		
		// set up oscillators for the test tones
		// 500 Hz, 95% full-scale sine wave (to prevent clipping due to
		// rounding)
		LeftTestTone.Coeff =
		RightTestTone.Coeff = 32753;
		LeftTestTone.Tap1 =
		RightTestTone.Tap1 = 887;
		LeftTestTone.Tap2 =
		RightTestTone.Tap2 = 0;

		LeftTestTone.pOutput = leftChannel;
		RightTestTone.pOutput = rightChannel;
		AUDIO_toneGen(&LeftTestTone);
		AUDIO_toneGen(&RightTestTone);
	}*/
		
	StereoMod.pSum = leftChannel;
	StereoMod.pDiff = rightChannel;
	StereoMod.OutputLeft = (int *)pcmBuf;
	StereoMod.OutputRight = (int *)pcmBuf + 64;
	
	//if(SYS_HF_myfiTest())
	{
		FIRPremphasisLeft.pOutput = leftChannel;
		FIRPremphasisRight.pOutput = rightChannel;
	}
	
	for (i = 0; i < PCM_CHANNEL_BUFLEN; i++)
	{
		//XMIT_Energy(&EnergyInputLeft);
		//XMIT_Energy(&EnergyInputRight);

		CarrierGen(&Carrier);
		
		//if(SYS_HF_myfiTest())
		{
		 	XMIT_preemphasisFIR(&FIRPremphasisLeft);
			XMIT_preemphasisFIR(&FIRPremphasisRight);
		}
			
		XMIT_Modulator(&StereoMod);
	}
}

#pragma CODE_SECTION(CODEC_linkitPcmGet, ".decoder_code")
/// 
/// Function serves as the linkIt mode PCM data get handle.
///
/// @param pcmBuf
///			PCM data buffer.
/// @param len
///			Available PCM data length in words.
///
void CODEC_linkitPcmGet(int * pcmBuf, int len)
{
	leftChannel  = pcmBuf;
	rightChannel = pcmBuf + len/2;
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
