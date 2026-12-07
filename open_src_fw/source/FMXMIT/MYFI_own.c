/*****************************************************************************
    MYFI_own.c - bobris: control of the MyFi FM transmitter, in place of the
    closed myfi.lib (build with MYFI=own; OPEN_SOURCE_ROADMAP.md step 5). The
    signal path is in MYFI_dsp.asm.

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
 *****************************************************************************/
#include "../system/sys_hardware.h"
#include "../system/sys_main.h"
#include "../tuner/tuner.h"
#include "xmit_inc.h"
#include "myfi_coef.h"

/* all of this runs in IDATA, in the place of myfi.lib's .bss (Neuros200.cmd) */
#define ENC_LEN		113			/* 24 samples kept for the filter + a block */
#define ENC_KEEP	24
#define SRC_LEN		140
#define PRE_TAPS	61

XMITBUFFER	EncoderBuffer;
XMITBUFFER	SRCBuffer;
SRCDATA		SumSRCData;
SRCDATA		DifSRCData;
TWO_PHASE	Carrier;
MODULATOR	StereoMod;
ENERGY		EnergyInputLeft;
ENERGY		EnergyInputRight;
FIR_FILTER	FIRPremphasisLeft;
FIR_FILTER	FIRPremphasisRight;
static int	encLeft[ENC_LEN], encRight[ENC_LEN];
static int	srcLeft[SRC_LEN], srcRight[SRC_LEN];
static int	srcCoef[120];
static int	curChannel;

#pragma CODE_SECTION(_buffer, ".decoder_code")
// Function sets up an empty buffer pair; reading starts at word first.
static void _buffer(XMITBUFFER *b, int *left, int *right, int length, int first, int keep, int minimum)
{
	int i;
	b->pSumInput = b->pSumBegin = left;
	b->pDiffInput = b->pDiffBegin = right;
	b->pSumOutput = left + first;
	b->pDiffOutput = right + first;
	b->Samples = 0;
	b->Length = length;
	b->Reserved = keep;
	b->Minimum = minimum;
	for(i = 0; i < length; i++) left[i] = right[i] = 0;
}

#pragma CODE_SECTION(XMIT_SetAudioGain, ".decoder_code")
///
/// Function takes the MyFi gain (12 = full, 1 dB a step below) for the modulator.
///
void XMIT_SetAudioGain(void)
{
	int n = MAXAUDIOGAIN - sysParam.myfiGain;
	long g = 32767;
	while(n-- > 0) g = (g * GAINSTEP) >> 15;
	StereoMod.AudioGain = (int)g;
}

#pragma CODE_SECTION(XmitSetup, ".decoder_code")
///
/// Function sets the transmitter up (LOOPTHRU_ENCODING, DECODED_ENCODING),
/// switches the antenna or turns the output off.
///
int XmitSetup(int type)
{
	if(sysFlag2 & F_SYS_ENHANCEDMYFI)
	{
		MAX_CHANNEL = MAX_CHANNEL2;
		MIN_CHANNEL = MIN_CHANNEL2;
		CHANNELCOUNT = CHANNELCOUNT_2;
		StereoMod.pfModulator = XMIT_Modulator_2;
	}
	else
	{
		MAX_CHANNEL = MAX_CHANNEL1;
		MIN_CHANNEL = MIN_CHANNEL1;
		CHANNELCOUNT = CHANNELCOUNT_1;
		StereoMod.pfModulator = XMIT_Modulator_1;
	}
	XMIT_SetAudioGain();

	/* McBSP2's pins as general I/O: its transmitter and receiver off */
	*(volatile unsigned int *)0x34 = 1;
	*(volatile unsigned int *)0x35 &= ~1;
	*(volatile unsigned int *)0x34 = 0;
	*(volatile unsigned int *)0x35 &= ~1;
	*(volatile unsigned int *)0x34 = 14;
	*(volatile unsigned int *)0x35 |= 0x3600;

	switch(type)
	{
	case NO_OUTPUT:
		*(volatile unsigned int *)0x35 &= ~6;
		StereoMod.Mute = 1;
		return 0;
	case INTERNAL_ANT:
		*(volatile unsigned int *)0x35 |= 4;
		*(volatile unsigned int *)0x35 &= ~2;
		GPIOSR &= ~0x80;
		return 0;
	case EXTERNAL_ANT:
		*(volatile unsigned int *)0x35 |= 2;
		*(volatile unsigned int *)0x35 &= ~4;
		GPIOSR &= ~0x80;
		return 0;
	}

	StereoMod.Type = type;
	if(type == NO_ENCODING)
	{
		StereoMod.Mute = 1;
		GPIOSR |= 0x80;
		return 0;
	}

	Carrier.Avg = 0;
	Carrier.Sample = 0;
	Carrier.Offset = MYFI_KG;
	Carrier.Coef = MYFI_RES;
	Carrier.Tap1 = MYFI_TAP1;
	Carrier.Tap2 = MYFI_TAP2;
	Carrier.HTap = MYFI_KA;
	Carrier.HTap2 = MYFI_KB;

	StereoMod.pCarrier = &Carrier.Sample;
	StereoMod.pInPhase = &Carrier.Tap1;
	StereoMod.Mute = 0;
	StereoMod.Energy = 0;
	StereoMod.Peak = 0;
	StereoMod.MaxGain = 32767;
	StereoMod.Gain = 32767;
	StereoMod.Stereo = sysParam.myfiQuality == 1 ? 0 : 1;
	StereoMod.Count = 0;

	if(type == DECODED_ENCODING)
	{
		SumSRCData.pFIRBegin = DifSRCData.pFIRBegin = srcCoef;
		SumSRCData.pCoeff = DifSRCData.pCoeff = srcCoef;
		SumSRCData.Samples = DifSRCData.Samples = XMIT_OUTPUT * 2 - 1;
		XMIT_SRC_Init_Coeff(srcCoef, sysFlag2 & F_SYS_ENHANCEDMYFI);
		_buffer(&SRCBuffer, srcLeft, srcRight, SRC_LEN, 0, 0, 64);
		_buffer(&EncoderBuffer, encLeft, encRight, ENC_LEN, ENC_KEEP, ENC_KEEP, 26);
	}
	else
	{
		int i;
		for(i = 0; i < SRC_LEN; i++) srcLeft[i] = srcRight[i] = 0;
	}
	/* the pre-emphasis of the line input uses the same memory */
	FIRPremphasisLeft.Length = FIRPremphasisRight.Length = 0;
	FIRPremphasisLeft.Coeff = FIRPremphasisRight.Coeff = NULL;
	FIRPremphasisLeft.Delay = srcLeft + PRE_TAPS - 1;
	FIRPremphasisRight.Delay = srcRight + PRE_TAPS - 1;
	FIRPremphasisLeft.pInput = srcLeft;
	FIRPremphasisRight.pInput = srcRight;
	return 0;
}

#pragma CODE_SECTION(XMIT_CompressBuffer, ".decoder_code")
///
/// Function moves what is left in a buffer pair, with the samples kept for
/// the filter, to its start.
///
/// @return
///			TRUE when fewer samples than needed are left.
///
int XMIT_CompressBuffer( XMITBUFFER * b )
{
	int * src = b->pSumOutput - b->Reserved;
	if(src != b->pSumBegin)
	{
		int   n = b->Samples + b->Reserved;
		int * dst = b->pSumBegin;
		int * src2 = b->pDiffOutput - b->Reserved;
		int * dst2 = b->pDiffBegin;
		int   i;
		b->pSumInput = dst + n;
		b->pDiffInput = dst2 + n;
		b->pSumOutput = dst + b->Reserved;
		b->pDiffOutput = dst2 + b->Reserved;
		for(i = 0; i < n; i++)
		{
			*dst++ = *src++;
			*dst2++ = *src2++;
		}
	}
	return b->Samples < b->Minimum;
}

#pragma CODE_SECTION(_channelWrite, ".decoder_code")
// Function sends the channel number to the CPLD (bits 1..7, then bit 10).
static void _channelWrite(unsigned int data)
{
	unsigned int i, tmp;

	SPI_lock(SYS_FOREVER);
	tmp = SPI_CLK;
	for(i = 0; i < 7; i++)
	{
		tmp = CPLD_EN;
		if(data & 2) SPI_DATA = 0;
		else tmp = SPI_DATA;
		SYS_delayMicrosecond(1);
		CPLD_EN = 0;
		SYS_delayMicrosecond(1);
		data >>= 1;
	}
	if(!(data & 8)) tmp = CPLD_EN;
	tmp = SPI_CLK;
	tmp = SPI_DATA;
	SPI_unlock();
}

#pragma CODE_SECTION(XMIT_SetFreq, ".decoder_code")
///
/// Function sets the transmitter's channel (0 = the highest).
///
/// @return
///			The frequency in 100 kHz.
///
int XMIT_SetFreq(int cmd, int channel)
{
	int freq;

	switch(cmd)
	{
	case XMIT_INC:
		if(--curChannel < 0) curChannel = CHANNELCOUNT - 1;
		break;
	case XMIT_DEC:
		if(++curChannel >= CHANNELCOUNT) curChannel = 0;
		break;
	default:
		if(channel >= 0 && channel < CHANNELCOUNT) curChannel = channel;
		break;
	}
	freq = MAX_CHANNEL - 2 * curChannel;

	/* the transmitter is louder at high frequencies: less signal there */
	if(sysFlag2 & F_SYS_ENHANCEDMYFI) StereoMod.MaxGain = (int)((88869838L - 63218L * freq) / 1024);
	else StereoMod.MaxGain = (int)((106780539L - 82146L * freq) / 1000);

	_channelWrite(freq);
	return freq;
}
