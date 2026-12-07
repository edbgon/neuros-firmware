/********************************************************************
 *                                                                  *
 * THIS FILE IS PART OF THE OggVorbis 'TREMOR' CODEC SOURCE CODE.   *
 *                                                                  *
 * USE, DISTRIBUTION AND REPRODUCTION OF THIS LIBRARY SOURCE IS     *
 * GOVERNED BY A BSD-STYLE SOURCE LICENSE INCLUDED WITH THIS SOURCE *
 * IN 'COPYING'. PLEASE READ THESE TERMS BEFORE DISTRIBUTING.       *
 *                                                                  *
 * THE OggVorbis 'TREMOR' SOURCE CODE IS (C) COPYRIGHT 1994-2003    *
 * BY THE Xiph.Org FOUNDATION http://www.xiph.org/                  *
 *                                                                  *
 ********************************************************************/

/* glue the Ogg codec to the Neuros.  Does not currently bother with
   TI-ish interface, except for the xDAIS status struct, which is used
   by WOID.  */
   
/* Various definitions/modifications to merge into Neuros 2.0 project 
   base, all compiler controled by _NEUROS20.   -------12/05/2003. MG. 
   
   Wiped off the compiler control, the orignal file will be intact 
   anyway.  -------------------------------------------12/08/2003. MG.
   
   Added code to support DJ A/B repeat.----------------04/01/2004. MG.
   */
   
#include "../../ui/ui.h"
#include "../../iface/xdais.h"
#include "../decoder.h"
#include "../../audio/audio.h"
#include "../../message/message.h"	
#include "../../fmxmit/xmit_inc.h"

extern MODULATOR StereoMod;						

#include "../../codec/codec.h"
#include "../../coder/coder.h"
#define DECODER_struct st_DECODER
// Ogg initialization control.
static BOOL oggInited = FALSE;


#include "OGGV_ivorbiscodec.h"
#include "OGGV_codec_internal.h"
#include "OGGV_ogg.h"
#include "OGGV_misc.h"
#include "OGGV_stream.h"
#include "../gapless.h"	// bobris: gapless Ogg
#ifdef OGG_CPUMETER
/* bobris: test build (TEST=oggcpu): the elapsed-time display shows the
   decoder load instead: the time spent in OGGV_decode per second of audio,
   in percent, as seconds (0:45 = 45 %, 1:40 = 100 %), updated every second
   of audio through the normal time display path. */
#include <clk.h>
static unsigned long cpuTotal, cpuWin, cpuSamples, cpuLoad;
static void cpuShow(DECODER_struct *decode, int samples);
#endif
// bobris: the Ogg framing is OGGV_stream.c (streams large pages); os is now
// just "stream alive", og the last page header seen.
static int               os;
static oggs_page_info    og;
static ogg_uint32_t      cur_serial;
static int               have_serial;
// bobris: playback position from the decoded audio (OptiVorbis pages hold
// ~3 s each, so page granule positions alone make the clock jump).
static ogg_uint32_t      pcm_pos;	/* sample position of the next PCM sample */
static int               pcm_known;
static int               stream_transition;
static long              readahead;
static ogg_packet        op;
static vorbis_dsp_state *vd;
static vorbis_info       vi;
static int frame_space;
static int header_flag;
static ogg_uint32_t thispage_pos;
//static ogg_uint32_t sync_pos;
// Changed this to be global for GUI purpose.
// ------------------01/05/2004. MG
ogg_uint32_t sync_pos;

static ogg_uint32_t prev_gran;
static ogg_uint32_t scan_del;
static ogg_uint32_t pos_skip;

typedef struct header_milestone {
  ogg_uint32_t offset;
  ogg_int32_t  timeadj;
  ogg_int32_t  timeend;
  ogg_int16_t  timep;

  struct header_milestone *next;
  struct header_milestone *prev;
} header_milestone;

static header_milestone *milestone_ptr;

/*
extern unsigned long DECODER_read(unsigned short *pDst,
				    unsigned long strmLen);
*/
extern unsigned long DECODER__oggRead(unsigned short *pDst,
				    unsigned long strmLen);

extern int DECODER_seek(unsigned long offset);


/* limit the number of loops */
static void send_silence(DECODER_struct *decode){
  int i,num=PIPE_writeFrameNum(&decode->pipe);
  for(i=0;i<num;i++){
    GEN_zeroOut((UINT *)decode->pipe.WrFrame.Frame+
		(OGG_PIPE_FRAMELEN>>1)-frame_space, 
		frame_space);
    GEN_zeroOut((UINT *)decode->pipe.WrFrame.Frame+
		(OGG_PIPE_FRAMELEN)-frame_space, 
		frame_space);
    
    PIPE_writeNext(&decode->pipe);
    frame_space=OGG_PIPE_FRAMELEN>>1;
  }
}

static void empty_playback(DECODER_struct *decode){
  SWI_DISABLE();
  pcm_known=0;
  if(vd){
    int samples=vorbis_dsp_pcmout(vd,0,0,0);	
    vorbis_dsp_read(vd,samples);
  }
  if(os)oggs_drop_packets();
  SWI_ENABLE();
}

void eof_shutdown(DECODER_struct *decode)
{
	SWI_DISABLE();
	// EOF or error; shut down decode
	DECODER_stop();  
	os=0;         
	SWI_ENABLE();
}

static void dump_playback(DECODER_struct *decode){
  SWI_DISABLE();
  vorbis_shutdown();
  vd=0;
  pcm_known=0;
  if(vorbis_info_init(&vi))eof_shutdown(decode);
  decode->status.isValid=0;
  SWI_ENABLE();
}


/* doubles as init and shutdown; after all, we own the heap */
void OGGV_reset(DECODER_struct *decode){
  vorbis_shutdown();
  _ogg_ripcord(0);	// framing memory (heap stack 0)
  os=0;
  have_serial=0;
  pcm_known=0;
  pcm_pos=0;
  vd=0;
  milestone_ptr=0;
  header_flag=0;
  stream_transition=0;
  readahead=0;
  _ogg_bzero(&og,sizeof(og));
  cur_serial=0;
  _ogg_bzero(&op,sizeof(op));

  sync_pos=0;
  thispage_pos=0;
  prev_gran=0;
  scan_del=64*1024L;
  pos_skip=0;
}

// bobris gapless: the whole current file has been read and the next track's
// file is armed: continue reading from it. Packets already queued (the end
// of the current track) stay; the new stream is taken at its BOS page.
static void _gaplessSwitch(void)
{
	SWI_DISABLE();
	Audio.file   = Gapless.file;
	Audio.fptr   = 0;
	Audio.offset = 0;
	Gapless.state = GAP_SWITCHED;
	SWI_ENABLE();
	DECODER_cacheDepthReset(1);	// the playback cache looks the new file up
	oggs_newfile();
	sync_pos = 0;
	thispage_pos = 0;
	prev_gran = 0;
	pos_skip = 0;
	if(milestone_ptr)
	{
		// reuse the milestone for the new track (no heap growth per track)
		milestone_ptr->offset  = 0;
		milestone_ptr->timep   = 0;
		milestone_ptr->timeend = 0;
		milestone_ptr->timeadj = 0;
		milestone_ptr->next    = 0;
		milestone_ptr->prev    = 0;
	}
}

// locking required:  
//   vd) demux read, decode modify 
//   stream_transition) demux mod, decode read
void OGGV_demux(DECODER_struct *decode)
{
  	unsigned short *pDst;
  
  	// bobris gapless: no seeking while the next track is being switched in.
  	if((Gapless.state >= GAP_SWITCHED) && (Gapless.state <= GAP_HEADERS))
  		decode->flag &= ~(DEC_FFWD|DEC_FRWD);

  	if((decode->flag & (DEC_FFWD)) && !pos_skip)
  	{
    	// Bookmark support. -------------- MG. 12/10/2003.
    	if(decode->flag & DEC_MEDIASEEK)
    	{
    		decode->flag &= ~DEC_MEDIASEEK;
    		pos_skip= Audio.offset;
    	}
    	else pos_skip=sync_pos+scan_del;
    	
    	prev_gran=0;
    	decode->flag &= ~DEC_FFWD;
    	empty_playback(decode);
  	}
	
	#ifdef DJ_SUPPORT
	if( ((decode->flag & DEC_FRWD) && !pos_skip) || (decode->flag & DEC_MEDIASEEK) )
	#else
  	if((decode->flag & DEC_FRWD) && !pos_skip)
  	#endif
	{
    	ogg_uint32_t back;
    	#ifdef DJ_SUPPORT
    	unsigned long tmp_scan_del = scan_del;
    	if(decode->flag & DEC_MEDIASEEK) scan_del = sync_pos-Audio.offset;
    	#endif
    	
    	back = scan_del;
    	if(!(decode->flag & DEC_MEDIASEEK))
    	{
    		// bobris: step back from what is being heard, not from the end of
    		// the page the parser is in (with ~3 s OptiVorbis pages that is up
    		// to a page ahead), and allow for the resync landing on the next
    		// page; otherwise rewind stays on the same spot.
    		back += (ogg_uint32_t)OGGS_RING_WORDS*2 + og.size;
    		sync_pos = oggs_bytepos();
    	}
    	if(back>sync_pos)
      		sync_pos=0;
    	else
      		sync_pos-=back;
    
    	sync_pos &= ~1;
    	pos_skip=sync_pos;
    	prev_gran=0;

    	// are we about to rewind through a header?
    	SWI_DISABLE();
    	while(pos_skip<milestone_ptr->offset && milestone_ptr->prev)
    	{
      		// yes
      		milestone_ptr=milestone_ptr->prev;
      		sync_pos=milestone_ptr->offset;
      		dump_playback(decode);
    	}
    	SWI_ENABLE();

    	empty_playback(decode);
    	DECODER_seek(sync_pos>>1);
    	oggs_reset(sync_pos);
    	decode->flag &= ~DEC_FRWD;
    	
    	#ifdef DJ_SUPPORT
    	if(decode->flag & DEC_MEDIASEEK) 
    	{
    		scan_del = tmp_scan_del;
    		decode->flag &= ~DEC_MEDIASEEK;
    	}
    	#endif
  	}

  	while(os)
  	{
    	SWI_DISABLE();
    	// bobris: jump straight to the target instead of reading every page up to
    	// it (also when there is no later chained stream section).
    	if(	pos_skip>sync_pos+64 && 
    		vd && 
    		!stream_transition && 
       		(!milestone_ptr->next || milestone_ptr->next->offset>pos_skip))
       	{      
      		empty_playback(decode);
      		SWI_ENABLE();

      		sync_pos=pos_skip;
      		sync_pos &= ~1;
      		// Jump once: the word-aligned target can be one byte short of an
      		// odd pos_skip, which kept this test true and looped for ever.
      		pos_skip=sync_pos;
      		DECODER_seek(sync_pos>>1);
      		oggs_reset(sync_pos);
      		prev_gran=0;
    	}
    	else SWI_ENABLE();

		/* A page with a new serial number starts a new logical stream: let the
		   decoder drain and drop the old one (dump_playback), then take it. */
		if(stream_transition)
		{
			SWI_DISABLE();
			if(!vd)
			{
				cur_serial = og.serialno;
				have_serial = 1;
				stream_transition = 0;
				SWI_ENABLE();
				oggs_page_accept();
				continue;
			}
			SWI_ENABLE();
			break;
		}
		else
		{
			ogg_int16_t ret = oggs_parse(&og);

			if(ret == OGGS_PAGE)
			{
				ogg_int64_t gran = og.granulepos;
				ogg_uint32_t grandel = gran.lo - prev_gran;

				#if 1
				// I don't know what I am doing here, but this will fix
				// the long OGG rewind/fastforward bug. MG. 02/10/2004.
				if( (cmp64_int(gran,-1))== -1)
				{
					gran = neg64(gran);
					gran = asr64(gran, 13);
					grandel = gran.lo-prev_gran;
				}
				#endif

				thispage_pos = og.pos;
				sync_pos = og.pos + og.size;
				/* determine rough seeking delta for 5 seconds */
				if(grandel>=64 && prev_gran!=0)
					// bobris: bytes for 5 s = size * rate / grandel * 5, in an order
					// that does not truncate to one page when pages are long.
					scan_del = ((og.size * (ogg_uint32_t)(decode->status.sampleRate/100)) / grandel) * 500;

				prev_gran=gran.lo;

				// bobris gapless: the next track's first page follows the old
				// stream; take it as a new stream at once so its header packets
				// queue behind the old stream's last packets (even if the serial
				// number happens to be the same).
				if((GAP_SWITCHED == Gapless.state) && og.bos)
				{
					cur_serial = og.serialno;
					have_serial = 1;
					Gapless.state = GAP_BOSQUEUED;
					oggs_page_accept();
					continue;
				}

				// After a jump the parser may sync on something that only looks
				// like a page: a foreign serial without BOS is not a new stream.
				if(have_serial && og.serialno != cur_serial && !og.bos)
				{
					oggs_page_skip();
					continue;
				}

				if(!have_serial || og.serialno != cur_serial)
				{
					SWI_DISABLE();
					stream_transition=1;
					readahead=0;
					SWI_ENABLE();
					return; // we have not yet processed the page
				}

				if(vd)
				{
					ogg_int64_t gran = og.granulepos;

					#if 1
					// I don't know what I am doing here also, but this seems
					// a fix of the time display bug of long OGG. MG. 02/10/2004.
					if( (cmp64_int(gran,-1))== -1)
					{
						gran = neg64(gran);
						gran = asr64(gran, 13);
					}
					#endif

					if(cmp64_int(gran,-1))
					{
						long newtime=div64_int(asl64(gran,4),
						decode->status.sampleRate).lo;

						// look for granpos of first audio page
						if(!milestone_ptr->timep)
						{
							milestone_ptr->timep=1;
							milestone_ptr->timeend=newtime;
							// bobris: streams normally start at granule 0; with
							// ~3 s pages, subtracting the first page's end time made
							// the clock run 3 s late. Keep it only for streams that
							// clearly start late (recorded streams): > 60 s.
							milestone_ptr->timeadj=(newtime > 60L*16)? -newtime : 0;

							if(milestone_ptr->prev)
							{
								milestone_ptr->timeadj=
									milestone_ptr->prev->timeadj+
									milestone_ptr->prev->timeend;
							}
						}
						if(newtime>milestone_ptr->timeend)
							milestone_ptr->timeend=newtime;
						newtime+=milestone_ptr->timeadj;

						// update playback display; not exact but very close
						// (bobris: only while seeking or until the decoded
						// position is known, see OGGV_decode)
						if(pos_skip && (newtime>>4)!=Audio.playtime)
						{
							Audio.playtime = newtime>>4;
							mMSG_send(sysMsgQ, SYS_MSG_ID, SAUDIOTIME_UPDT, DONTCARE, 0);
						}
					}
				}

				SWI_DISABLE();
				if(!vd || sync_pos>pos_skip)
				{
					if(sync_pos>pos_skip)pos_skip=0;
					SWI_ENABLE();
					oggs_page_accept();
				}
				else
				{
					// still short of the seek target: skip this page
					SWI_ENABLE();
					oggs_page_skip();
				}
				continue;
			}

			if(ret == OGGS_FULL) break;		// let the decoder drain the queue
			if(ret < 0) goto bail;			// packet bigger than the packet ring

			/* OGGS_NEED_DATA: stop once a few packets are waiting */
			if(vd && oggs_queued() >= 4) break;

			/* bobris: bytes the parser would only throw away (comment header
			   art, a fragment after a seek, a skipped page): move the file
			   position past them instead of reading them. */
			{
				ogg_uint32_t k = oggs_skippable();
				if(k >= 1024)
				{
					oggs_jump(k);
					DECODER_seek(oggs_bytepos() >> 1);
				}
			}
		}

		/* logic dictates we read and sync more data from FS */
		{
			ogg_int16_t strmLen = 256;

			// bobris gapless: ask the UI for the next track near the end, and
			// switch files once this one has been read completely.
			if( (GAP_IDLE == Gapless.state) && vd && !pos_skip &&
				(Audio.file.size > Audio.fptr) &&
				(Audio.file.size - Audio.fptr < GAP_REQUEST_WORDS) )
			{
				Gapless.state = GAP_REQUESTED;
				mMSG_send(uiParentMsgQ, SYS_MSG_ID, SGAPLESSNEXT, DONTCARE, 0);
			}
			if( (GAP_ARMED == Gapless.state) && (Audio.fptr >= Audio.file.size) )
			{
				_gaplessSwitch();
				continue;
			}

			pDst = oggs_bufferin(&strmLen);
			if(!pDst) break;

			strmLen = (ogg_int16_t)DECODER__oggRead(pDst, strmLen);
			if(strmLen <= 0) break;
			oggs_wrote(strmLen);
		}
	}

	return;

bail:
	// unplayable stream (or out of heap)
	Coder.flag |= F_CODER_DEC_EOF;
}

// bobris: playing time from the decoded position (1/16 s units like the
// page-based code, plus the chained-stream offset).
static void _showPcmTime(DECODER_struct *decode)
{
	ogg_uint32_t rate = (ogg_uint32_t)decode->status.sampleRate;
	long newtime;
	if(!rate || !milestone_ptr) return;
	newtime = (long)(pcm_pos / rate) * 16 + (long)(((pcm_pos % rate) * 16) / rate);
	newtime += milestone_ptr->timeadj;
#ifdef OGG_CPUMETER
	newtime = (long)cpuLoad * 16;	/* the load instead of the time */
#endif
	if(newtime < 0) newtime = 0;
	if((newtime>>4) != Audio.playtime)
	{
		Audio.playtime = newtime>>4;
		mMSG_send(sysMsgQ, SYS_MSG_ID, SAUDIOTIME_UPDT, DONTCARE, 0);
	}
}

#ifdef OGG_CPUMETER
#define OGGV_decode OGGV_decode_body
#endif
void OGGV_decode(DECODER_struct *decode)
{
  	/* special case EOF */
  	if(Coder.flag & F_CODER_DEC_EOF_POSTED) send_silence(decode);

    /* are we decoding, and is there space for decoded data? */
  	while(os)
  	{
    	if(vd && vorbis_dsp_pcmout(vd,0,0,0))
    	{
      		//if(vd && (decode->flag & DEC_PAUSE))
      		//{
			//	send_silence(decode);
			//	break;
      		//}

      		/* we have to finish pulling the uncompressed data out from
	 			decoding this packet before we can grab another */
      
      		if(PIPE_writeFrameNum(&decode->pipe))
      		{
				/* write as much of pending as we can to the pipe */
#ifdef OGG_CPUMETER
				unsigned long cpuT=CLK_gethtime();
#endif
				int samples=
	  				vorbis_dsp_pcmout(vd,
			    		(ogg_int16_t *)(decode->pipe.WrFrame.Frame)+
			    		(OGG_PIPE_FRAMELEN>>1)-frame_space, 
			    		OGG_PIPE_FRAMELEN>>1,
			    		frame_space);
#ifdef OGG_CPUMETER
				cpuWin += CLK_gethtime()-cpuT;
				cpuShow(decode, samples);
#endif
	
				vorbis_dsp_read(vd,samples);
				frame_space-=samples;
				pcm_pos += samples;
				if(pcm_known && !pos_skip) _showPcmTime(decode);
	
				/* is the pipe full? */
				if(!frame_space)
				{
	  				PIPE_writeNext(&decode->pipe);
	  				frame_space=OGG_PIPE_FRAMELEN>>1;
				}
				continue;
      		}
      		else	break;
    	}
    	else
    	{
	   		// bobris gapless: no silence while the next track's headers decode.
	   		if((!vd && (GAP_HEADERS != Gapless.state)) || pos_skip)
				send_silence(decode);

      		/* no data from a preceeding packet in pcm out queue; pull in
	 			another packet */
      		//SWI_post(&SWI_media); // posts after we return
      		if(0 == SEM_count(SEM_media)) SEM_post(SEM_media);
      		
      		if(oggs_packetout(&op))
      		{
				// bobris gapless: first packet of the next track. The old
				// stream's audio has all gone to the pipe; switch decoders.
				if(vd && op.b_o_s && (GAP_BOSQUEUED == Gapless.state))
				{
					dump_playback(decode);
					Gapless.state = GAP_HEADERS;
				}

				if(vd)
				{
	  				ogg_int16_t ret=vorbis_dsp_synthesis(vd,&op,1);
	  				// A packet with a granule position ends at that sample;
	  				// what it produced is still waiting in the PCM queue.
	  				if(ret>=0 && op.granulepos.hi>=0)
	  				{
	  					pcm_pos = op.granulepos.lo - (ogg_uint32_t)vorbis_dsp_pcmout(vd,0,0,0);
	  					pcm_known = 1;
	  				}
	  				oggs_packet_release(&op);
	  				if(ret<0)
	  				{
	    				break; // we ran out of heap; bail from decode             
	    			}
				}
				else
				{
	  				int ret=vorbis_dsp_headerin(&vi,&op);
	  				oggs_packet_release(&op);
	  
	  				// bobris gapless: a new track reuses the single milestone that
	  				// _gaplessSwitch reset; walking the list here would allocate a
	  				// new one per track (the parser is already ahead in the file).
	  				if(!header_flag && (GAP_HEADERS == Gapless.state) && milestone_ptr)
	  				{
	  					milestone_ptr->offset = 0;
	  					header_flag = 1;
	  				}
	  				if(!header_flag)
	  				{
					    /* we've processed the first header of the next stream
	       					section.  Are we retracing a previously played section
	       					or starting a new section? */
	    				if(milestone_ptr==0)
	    				{
	      					/* new (first) */
	      					milestone_ptr=_ogg_calloc(0,sizeof(*milestone_ptr));
	      					if(!milestone_ptr) break;
	      					milestone_ptr->offset=thispage_pos;
	    				}
	    				else
	    				{
	      					while(milestone_ptr->offset<thispage_pos)
	      					{
								if(!milestone_ptr->next)
								{
								 	/* new */
		  							milestone_ptr->next=_ogg_calloc(0,sizeof(*milestone_ptr));
		  							if(!milestone_ptr->next) break;
		  							milestone_ptr->next->prev=milestone_ptr;
		  							milestone_ptr=milestone_ptr->next;
		  							break;
								} /* else retracing */
		
								milestone_ptr=milestone_ptr->next;
	      					}
	      					milestone_ptr->offset=thispage_pos;
	    				}
	    				header_flag=1;
	  				}
	  				if(ret<0)goto eof;
	  				if(ret>0)
	  				{
	    				decode->status.sampleRate=vi.rate;
	    				decode->status.numChannels=vi.channels;
	    				vd=vorbis_dsp_create(&vi);
	    				if(vd)decode->status.isValid=1;
	    				if(GAP_HEADERS == Gapless.state)
	    				{
	    					Gapless.state = GAP_IDLE;
	    					if(vd)
	    					{
	    						if(Pcm.sampleRate != vi.rate)
	    						{
	    							PCM_samplerateChanged();
	    							Pcm.sampleRate = vi.rate;
	    						}
	    						mMSG_send(uiParentMsgQ, SYS_MSG_ID, SGAPLESSTRACK, DONTCARE, 0);
	    					}
	    				}
	    				header_flag=0;
	    				prev_gran=0;
	  				}
				}
				continue;
      		}
    	}
    	/* no output waiting, no packet to process; are we at an
       		end-of-stream condition? */

    	/* end of physical stream? */
    	if(Coder.flag & F_CODER_DEC_EOF)goto eof;

    	/* end of logical stream? */
    	if(vd && stream_transition)dump_playback(decode);
  
    	/* none of the above; we need media lovin', so let it run */
    	break;
  	}

  	return;

eof:  
  	// EOF or error; shut down decode
  	eof_shutdown(decode);
}

BOOL OGGV_first(DECODER_struct *decode)
{
  if(TRUE == oggInited) return TRUE;
  oggInited = TRUE;
  Gapless.state = GAP_IDLE;	// bobris: every normal track start

  OGGV_reset(decode);
 
  decode->oy=0;
  os=(0 == oggs_init())? 1 : 0;	// bobris: streaming framing
  if(os) oggs_reset((ogg_uint32_t)Audio.fptr << 1);
  if(vorbis_info_init(&vi)) os=0; // ie, "borked"
  frame_space=OGG_PIPE_FRAMELEN>>1;

  decode->status.size=sizeof(decode->status);
  decode->status.frameLen=0;
  decode->status.fastFwdLen=0;
  decode->status.isValid=0;
  decode->status.bitRate=-1;
  decode->status.sampleRate=44100;
  decode->status.numChannels=0;
  decode->status.frameSize=-1;

  return TRUE;
}

#ifdef OGG_CPUMETER
#undef OGGV_decode
void OGGV_decode_body(DECODER_struct *decode);
void OGGV_decode(DECODER_struct *decode)
{
	unsigned long t=CLK_gethtime();
	OGGV_decode_body(decode);
	cpuTotal += CLK_gethtime()-t;
}

/* every second of audio: minutes = load %, seconds = window/overlap % */
static void cpuShow(DECODER_struct *decode, int samples)
{
	unsigned long rate=(unsigned long)decode->status.sampleRate;
	unsigned long per=(unsigned long)CLK_countspms()*10;	/* ticks for 1% of a second */
	unsigned long load, win;
	if(!rate || !per) return;
	cpuSamples += samples;
	if(cpuSamples < rate) return;
	cpuSamples -= rate;
	load = cpuTotal/per; win = cpuWin/per;
	cpuTotal = cpuWin = 0;
	cpuLoad = load;		/* shown by _showPcmTime */
}
#endif
