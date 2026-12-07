/*****************************************************************************
    ENCODER__flac.c - bobris: FLAC recording (build with REC=flac; step 6A).
    Beside the WAV recorder: the same rates, queue and tasks. Copyright (c) 2026 bobris. Same licence as the rest.
 *****************************************************************************/
#include "../../system/sys_hardware.h"
#include "../../system/sys_main.h"
#include "../../system/sys_assert.h"
#include "../../codec/codec.h"
#include "../../coder/coder.h"
#include "../../ui/ui.h"
#include "../encoder.h"
#include "FLAC_enc.h"

#define CHUNK	(WAV_SRC_BUFLEN/2)

/* the encoder's memory: the end of the WAV recorder's queue */
typedef struct {
	FLACenc	enc;
	int		pcm[2][FE_BLOCK];
	fe_u16	out[FE_MAXWORDS];
	int		fill;			/* samples in pcm */
	fe_u16	carry;			/* an odd byte, in the high half */
	int		odd, ended;
	fe_u16	lost;			/* frames that found no room in the queue */
} st_FLACREC;
extern int FakeSRAM[];
/* even, for its longs */
#define R	((st_FLACREC *)(((unsigned long)(FakeSRAM + FLAC_FSRAM_BUFLEN) + 1) & ~1UL))
/* does it fit? (an array of negative size if not) */
typedef char flacFits[(sizeof(st_FLACREC) < ENCODER_FSRAM_BUFLEN - FLAC_FSRAM_BUFLEN) ? 1 : -1];

/* frames written, kept outside R: the recorder reads it after the
   shutdown, when R's memory may already be in other use */
static unsigned long	flacFrames;
static fe_u16			flacTail;	/* samples in the last, short frame */
static fe_u16			flacMinF, flacMaxF;	/* frame sizes in bytes, for STREAMINFO */

extern unsigned long	wavrFrameIdx;
extern unsigned short	wavrChNum, fsram_wrptr, fsram_rdptr, fsram_frameNum;
extern int *			fsram_frameQ;

#pragma CODE_SECTION(ENCODER__flacfirst, ".wavr_code")
BOOL ENCODER__flacfirst(void)
{
	fe_init(&R->enc);
	flacFrames = 0;
	flacTail = 0;
	flacMinF = 0xffff; flacMaxF = 0;
	R->fill = R->odd = R->ended = 0;
	R->lost = 0;
	ASRC_setOutput(&LeftSRC, &R->pcm[0][0]);
	ASRC_setOutput(&RightSRC, &R->pcm[1][0]);
	return TRUE;
}

#pragma CODE_SECTION(flacPut, ".wavr_code")
/* one word into the queue */
static void flacPut(fe_u16 v)
{
	if(fsram_wrptr == FLAC_FSRAM_BUFLEN) fsram_wrptr = 0;
	fsram_frameQ[fsram_wrptr++] = (int)v;
	if(0 == (fsram_wrptr & (ENCODER_MEDIA_PIPE_FRAMELEN - 1))) fsram_frameNum--;
}

#pragma CODE_SECTION(flacCopy, ".wavr_code")
/* n words into the queue, a block at a time */
static void flacCopy(const fe_u16 * p, fe_u16 n)
{
	while(n)
	{
		fe_u16 m;
		if(fsram_wrptr == FLAC_FSRAM_BUFLEN) fsram_wrptr = 0;
		m = ENCODER_MEDIA_PIPE_FRAMELEN - (fsram_wrptr & (ENCODER_MEDIA_PIPE_FRAMELEN - 1));
		if(m > n) m = n;
		memcpy(fsram_frameQ + fsram_wrptr, p, m);
		p += m;
		n -= m;
		fsram_wrptr += m;
		if(0 == (fsram_wrptr & (ENCODER_MEDIA_PIPE_FRAMELEN - 1))) fsram_frameNum--;
	}
}

static void flacOut(fe_u16 n);
#pragma CODE_SECTION(flacFrame, ".wavr_code")
static void flacFrame(void)
{
	fe_u16 n;

	/* room for the largest frame and a block being filled? */
	if(fsram_frameNum < FE_MAXWORDS / ENCODER_MEDIA_PIPE_FRAMELEN + 3)
	{
		R->lost++;
		if(0==SEM_count(SEM_media)) SEM_post(SEM_media);
		return;
	}
	n = fe_frame(&R->enc, &R->pcm[0][0], (2 == wavrChNum) ? &R->pcm[1][0] : 0, R->out);
	flacFrames++;
	flacOut(n);
}

#pragma CODE_SECTION(flacOut, ".wavr_code")
/* a frame of n bytes from R->out into the queue */
static void flacOut(fe_u16 n)
{
	fe_u16 last;

	if(n < flacMinF) flacMinF = n;
	if(n > flacMaxF) flacMaxF = n;

	/* frames can have an odd number of bytes: the next one then goes one byte on */
	if(R->odd)
	{
		last = (fe_u16)(R->out[(n >> 1) - 1] << 8);
		fe_shift(R->out, (n + 1) >> 1, R->carry);
		flacCopy(R->out, (n + 1) >> 1);
		if(n & 1) R->odd = 0;
		else R->carry = last;
	}
	else
	{
		flacCopy(R->out, n >> 1);
		if(n & 1) { R->carry = R->out[n >> 1] & 0xff00; R->odd = 1; }
	}
}

/* from the queue to the media pipe, keeping `keep` blocks; TRUE: empty */
#pragma CODE_SECTION(flacDrain, ".wavr_code")
static BOOL flacDrain(unsigned short keep)
{
	PIPE_Obj * mediaPipe = &Encoder.mediaPipe;

	while(PIPE_writeFrameNum(mediaPipe))
	{
		if(fsram_frameNum >= FLAC_QFRAME - keep) return TRUE;
		if(fsram_rdptr == FLAC_FSRAM_BUFLEN) fsram_rdptr = 0;
		memcpy((USHORT *)mediaPipe->WrFrame.Frame, fsram_frameQ + fsram_rdptr, ENCODER_MEDIA_PIPE_FRAMELEN);
		fsram_rdptr += ENCODER_MEDIA_PIPE_FRAMELEN;
		fsram_frameNum++;
		PIPE_writeNext(mediaPipe);
		if(0==SEM_count(SEM_media)) SEM_post(SEM_media);
	}
	return FALSE;
}

#pragma CODE_SECTION(ENCODER__flac, ".wavr_code")
///
/// Function serves as the FLAC encoder task handle.
///
BOOL ENCODER__flac(void)
{
	ULONG		tmpUL;
	PIPE_Obj *	pipe = &Encoder.pipe;

	if(Coder.flag & F_CODER_ENCODER_SETIDLE)
	{
		/* a short frame of silence fills the last block exactly: libFLAC
		   takes anything after the last frame, even one zero byte, as an
		   error (the zeros below are only for a full queue) */
		if(!R->ended)
		{
			fe_u16 used = (fe_u16)((fsram_wrptr & (ENCODER_MEDIA_PIPE_FRAMELEN - 1)) * 2 + R->odd);
			R->ended = 1;
			if(used && fsram_frameNum >= 2)
			{
				fe_u16 pad = ENCODER_MEDIA_PIPE_FRAMELEN * 2 - used;
				if(pad < FE_TAILMIN) pad += ENCODER_MEDIA_PIPE_FRAMELEN * 2;
				flacTail = fe_tail(&R->enc, (2 == wavrChNum) ? 2 : 1, pad, R->out);
				flacOut(pad);
			}
			if(R->odd) flacPut(R->carry);
			while(fsram_wrptr & (ENCODER_MEDIA_PIPE_FRAMELEN - 1)) flacPut(0);
		}
		if(flacDrain(0))
		{
			Coder.flag |= F_CODER_ENCODER_IDLE;
			Coder.flag &= ~F_CODER_ENCODER_DATAPENDING;
			if(0==SEM_count(SEM_cache)) SEM_post(SEM_cache);
		}
		return TRUE;
	}

	while(PIPE_readFrameNum(pipe))
	{
		if(Encoder.encode.nested)
		{
			/* paused: the sound is dropped here, so that only whole frames
			   get into the file; also the first 200 ms afterwards */
			Encoder.encode.nested = 2;
			Encoder.garbage = THROW_AWAY_SAMPLES;
		}
		else if(Encoder.garbage) Encoder.garbage--;
		else
		{
			wavrFrameIdx++;
			tmpUL = wavrFrameIdx*576/44100;
			if(Audio.duration != tmpUL)
			{
				Audio.duration = tmpUL;
				mMSG_send(sysMsgQ, SYS_MSG_ID, SAUDIOTIME_UPDT, DONTCARE, 0);
			}
			ASRC_setInput(&LeftSRC, (int *)pipe->RdFrame.Frame);
			ASRC_setInput(&RightSRC, (int *)pipe->RdFrame.Frame + ENCODER_PIPE_FRAMELEN/2);
			while(ASRC_isInputBufferEmpty(&LeftSRC) == 0)
			{
				ASRC_apply(&LeftSRC);
				ASRC_apply(&RightSRC);
				if(ASRC_isOutputBufferFull(&LeftSRC))
				{
					R->fill += CHUNK;
					if(R->fill == FE_BLOCK) { flacFrame(); R->fill = 0; }
					ASRC_setOutput(&LeftSRC, &R->pcm[0][R->fill]);
					ASRC_setOutput(&RightSRC, &R->pcm[1][R->fill]);
				}
			}
		}
		PIPE_readNext(pipe);
	}

	if(flacDrain(RESERVED_SRAM_QFRAME)) Coder.flag &= ~F_CODER_ENCODER_DATAPENDING;
	else Coder.flag |= F_CODER_ENCODER_DATAPENDING;
	return TRUE;
}

#pragma CODE_SECTION(ENCODER__flacmedia, ".wavr_code")
///
/// Function serves as the FLAC encoder media access task handle.
///
USHORT ENCODER__flacmedia(void)
{
	PIPE_Obj * mediaPipe = &Encoder.mediaPipe;

	while(PIPE_readFrameNum(mediaPipe))
	{
		if(0==ENCODER_putData(mediaPipe->RdFrame.Frame, ENCODER_MEDIA_PIPE_FRAMELEN)) break;
		PIPE_readNext(mediaPipe);
	}
	if(Coder.flag & F_CODER_ENCODER_DATAPENDING)
	{
		if(0==SEM_count(SEM_coder)) SEM_post(SEM_coder);
	}
	else if((Coder.flag & F_CODER_ENCODER_SETIDLE) && !(Coder.flag & F_CODER_ENCODER_IDLE))
	{
		if(0==SEM_count(SEM_coder)) SEM_post(SEM_coder);
	}
	return 0;
}

#pragma CODE_SECTION(ENCODER__flacheader, ".sram3_resident")
/* the file's first FE_HDRWORDS words (the length is written at the end) */
void ENCODER__flacheader(USHORT * hdr)
{
	unsigned long rate = 44100;
	if(WAV_RECQUALITY_INDEX == UI_recRate(sysParam.recQuality)) rate = 8000;
	else if(WAV_RECQUALITY_INDEX + 2 == UI_recRate(sysParam.recQuality)) rate = 48000;
	fe_header((fe_u16 *)hdr, rate,
		((ES_MIC == ENCODER_getSource()) || ((!SYS_isHDDpresent()) && (WAV_RECQUALITY_INDEX+2 == UI_recRate(sysParam.recQuality)))) ? 1 : 2);
}

#pragma CODE_SECTION(ENCODER__flacsamples, ".sram3_resident")
/* samples per channel in the file */
unsigned long ENCODER__flacsamples(void)
{
	return flacFrames * FE_BLOCK + flacTail;
}

#pragma CODE_SECTION(ENCODER__flacsizes, ".sram3_resident")
/* STREAMINFO bytes 8-13 (file bytes 12-17, words 6-8): smallest and largest
   frame, 24 bits each. Players use the largest to know when a whole frame
   is in their buffer. */
void ENCODER__flacsizes(USHORT * w)
{
	unsigned short mn = (flacMinF == 0xffff) ? 0 : flacMinF, mx = flacMaxF;
	w[0] = mn >> 8;
	w[1] = (unsigned short)((mn & 0xff) << 8);
	w[2] = mx;
}
