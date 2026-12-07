/* OGGV_stream.c -- streaming Ogg page/packet parser for the Neuros (bobris).
 *
 * Replaces the Tremor-lowmem framing layer (OGGV_framing.obj in ogg.lib).
 * That layer kept a whole Ogg page in heap buffers before it handed out any
 * packet.  Files with very large pages (OptiVorbis repacks to 40-60 KB pages)
 * or a large comment header (embedded cover art, 100-200 KB) did not fit the
 * ~51 KB decoder heap, so the player skipped them.
 *
 * This parser walks the stream byte by byte:
 *   capture pattern "OggS" -> 27-byte page header + lacing table -> body.
 * Packet bytes are copied into a FIFO ring and complete packets are handed to
 * the Vorbis decoder as ogg_reference chains (two references when a packet
 * wraps around the end of the ring).  Memory is fixed and taken from heap
 * stack 0 once, in oggs_init(), before the Vorbis code allocates anything.
 *
 * The comment header is cut to its 7-byte signature: the decoder only checks
 * the signature (vorbis_dsp_headerin, packet type 3).  Page CRCs are not
 * checked.
 *
 * Byte order (as in the original framing): byte n of a buffer is in word n/2,
 * even bytes in the high half.
 *
 * Threads: the media task produces (bufferin/wrote/parse/accept/skip/reset),
 * the coder task consumes (packetout/release).  Producer and consumer keep
 * separate counters; reset/drop, packetout and release lock out task switches.
 * The object's .text goes into the Ogg code overlay (see Neuros200.cmd).
 */

#include "OGGV_stream.h"
extern void ogg_copybytes(ogg_uint16_t *d, ogg_uint16_t dp, const ogg_uint16_t *src,
                          ogg_uint16_t sp, ogg_uint16_t n);	/* OGGV_misc.c */

#ifdef OGGS_HOST
extern void *_ogg_alloc(int stack, ogg_uint32_t n);
extern void *_ogg_calloc(int stack, ogg_uint32_t n);
#define OGGS_LOCK()
#define OGGS_UNLOCK()
#else
extern void *_ogg_alloc(int stack, ogg_uint32_t n);
extern void *_ogg_calloc(int stack, ogg_uint32_t n);
extern void TSK_disable(void);
extern void TSK_enable(void);
#define OGGS_LOCK()		TSK_disable()
#define OGGS_UNLOCK()	TSK_enable()
#endif

#define IN_BYTES	((ogg_uint16_t)(OGGS_IN_WORDS * 2))
#define RING_BYTES	((ogg_uint16_t)(OGGS_RING_WORDS * 2))

#define ST_CAPTURE	0
#define ST_HEADER	1
#define ST_PENDING	2	/* header parsed, waiting for accept/skip */
#define ST_BODY		3
#define ST_SKIP		4

typedef struct {
  ogg_uint16_t   start;		/* ring byte offset */
  ogg_uint16_t   len;		/* bytes */
  ogg_int64_t    granulepos;
  ogg_uint32_t   packetno;
  ogg_int16_t    bos;
  ogg_int16_t    eos;
  ogg_reference  ref[2];
} oggs_qent;

typedef struct {
  /* input ring (producer only) */
  ogg_uint16_t  *in;
  ogg_uint16_t   in_rd;		/* byte index of the next byte to parse */
  ogg_uint16_t   in_fill;	/* bytes buffered */
  ogg_uint32_t   bytepos;	/* stream byte offset of the next byte to parse */

  /* packet ring */
  ogg_buffer     ringbuf;
  ogg_uint16_t  *ring;
  ogg_uint16_t   pk_wr;		/* producer: byte index of the next write */
  ogg_uint16_t   p_bytes;	/* producer: bytes written (wrapping counter) */
  ogg_uint16_t   pk_tail;	/* consumer: byte index of the oldest live byte */
  ogg_uint16_t   c_bytes;	/* consumer: bytes released (wrapping counter) */

  /* packet queue */
  oggs_qent     *q;
  ogg_int16_t    q_wi;		/* producer: next entry to fill */
  ogg_uint16_t   q_in;		/* producer: packets queued (wrapping) */
  ogg_int16_t    q_ri;		/* consumer: next entry to hand out */
  ogg_uint16_t   q_out;		/* consumer: packets released (wrapping) */
  ogg_int16_t    out;		/* consumer: head entry handed out, not released */

  /* packet being built (producer) */
  ogg_int16_t    cur_active;
  ogg_int16_t    cur_skip;	/* discard the rest of this packet */
  ogg_int16_t    cur_comment;	/* comment header: keep 7 bytes only */
  ogg_int16_t    cur_bos;
  ogg_uint16_t   cur_start;
  ogg_uint16_t   cur_len;
  ogg_uint32_t   packetno;

  /* page parser (producer) */
  ogg_int16_t    state;
  ogg_int16_t    cap;		/* capture pattern bytes matched */
  ogg_int16_t    hdr_n;
  ogg_int16_t    nseg;
  ogg_int16_t    seg;		/* current segment index */
  ogg_int16_t    seg_open;
  ogg_int16_t    seg_left;
  ogg_int16_t    last_term;	/* last segment < 255 on this page, -1 if none */
  ogg_int16_t    first_on_page;
  ogg_uint32_t   body_left;	/* ST_SKIP */
  ogg_uint32_t   page_pos;
  oggs_page_info page;
  ogg_uint16_t   hdr[27 + 255];	/* one byte per word */
} oggs_t;

static oggs_t *S;

/*--------------------------------------------------------------------------*/
static ogg_uint16_t _getbyte(oggs_t *s)
{
  ogg_uint16_t w = s->in[s->in_rd >> 1];
  ogg_uint16_t b = (s->in_rd & 1) ? (w & 0xff) : ((w >> 8) & 0xff);
  s->in_rd++;
  if(s->in_rd >= IN_BYTES) s->in_rd = 0;
  s->in_fill--;
  s->bytepos++;
  return b;
}

/* Consume n buffered bytes without looking at them (n <= in_fill). */
static void _skipbytes(oggs_t *s, ogg_uint16_t n)
{
  s->in_rd += n;
  if(s->in_rd >= IN_BYTES) s->in_rd -= IN_BYTES;
  s->in_fill -= n;
  s->bytepos += n;
}

/* Is the parser throwing away the bytes of the open segment? */
static ogg_int16_t _discarding(oggs_t *s)
{
  return (ogg_int16_t)(s->cur_skip || (s->cur_comment && s->cur_len >= 7));
}

static void _putbyte(oggs_t *s, ogg_uint16_t b)
{
  ogg_uint16_t *p = &s->ring[s->pk_wr >> 1];
  if(s->pk_wr & 1) *p = (*p & 0xff00) | b;
  else             *p = (*p & 0x00ff) | (b << 8);
  s->pk_wr++;
  if(s->pk_wr >= RING_BYTES) s->pk_wr = 0;
  s->p_bytes++;
}

/* Forget the packet being built (producer). */
static void _drop_partial(oggs_t *s)
{
  if(s->cur_active)
  {
    s->p_bytes -= s->cur_len;
    s->pk_wr = s->cur_start;
    s->cur_active = 0;
    s->cur_len = 0;
  }
}

/* Forget queued packets except one the decoder holds.  Call locked. */
static void _drop_queue(oggs_t *s)
{
  if(s->out)
  {
    oggs_qent *e = &s->q[s->q_ri];
    s->q_wi = s->q_ri + 1;
    if(s->q_wi >= OGGS_MAXQ) s->q_wi = 0;
    s->q_in = s->q_out + 1;
    s->pk_wr = e->start + e->len;
    if(s->pk_wr >= RING_BYTES) s->pk_wr -= RING_BYTES;
    s->p_bytes = s->c_bytes + e->len;
  }
  else
  {
    s->q_wi = s->q_ri;
    s->q_in = s->q_out;
    s->pk_wr = s->pk_tail;
    s->p_bytes = s->c_bytes;
  }
  s->cur_active = 0;
  s->cur_len = 0;
  s->packetno += 2;	/* tell the codec there is a gap */
}

/*--------------------------------------------------------------------------*/
ogg_int16_t oggs_init(void)
{
  oggs_t *s = (oggs_t *)_ogg_calloc(0, sizeof(oggs_t));
  if(!s) return -1;
  s->in   = (ogg_uint16_t *)_ogg_alloc(0, OGGS_IN_WORDS * sizeof(ogg_uint16_t));
  s->ring = (ogg_uint16_t *)_ogg_alloc(0, OGGS_RING_WORDS * sizeof(ogg_uint16_t));
  s->q    = (oggs_qent *)_ogg_calloc(0, OGGS_MAXQ * sizeof(oggs_qent));
  if(!s->in || !s->ring || !s->q) return -1;
  s->ringbuf.data = s->ring;
  s->ringbuf.size = RING_BYTES;
  s->ringbuf.refcount = 1;
  s->ringbuf.ptr.owner = 0;
  s->state = ST_CAPTURE;
  S = s;
  return 0;
}

void oggs_reset(ogg_uint32_t bytepos)
{
  oggs_t *s = S;
  OGGS_LOCK();
  s->in_rd = 0;
  s->in_fill = 0;
  s->bytepos = bytepos;
  s->state = ST_CAPTURE;
  s->cap = 0;
  s->cur_skip = 0;
  _drop_queue(s);
  OGGS_UNLOCK();
}

/* bobris gapless: the next file follows. Leftover input of the old file is
 * dropped (it can only be padding after the last page) by moving the read
 * position to the write position, which keeps the ring word aligned; the
 * byte position restarts at 0 and the parser resyncs. Queued packets of the
 * old stream stay, so its last audio still plays. */
void oggs_newfile(void)
{
  oggs_t *s = S;
  s->in_rd += s->in_fill;
  if(s->in_rd >= IN_BYTES) s->in_rd -= IN_BYTES;
  s->in_fill = 0;
  s->bytepos = 0;
  s->state = ST_CAPTURE;
  s->cap = 0;
  s->cur_skip = 0;
  _drop_partial(s);
}

void oggs_drop_packets(void)
{
  oggs_t *s = S;
  ogg_int16_t was_active;
  OGGS_LOCK();
  was_active = s->cur_active;
  _drop_queue(s);
  /* the rest of a packet we were in the middle of is no use */
  if(was_active && s->state == ST_BODY) s->cur_skip = 1;
  OGGS_UNLOCK();
}

ogg_uint16_t *oggs_bufferin(ogg_int16_t *words)
{
  oggs_t *s = S;
  ogg_uint16_t wr = s->in_rd + s->in_fill;
  ogg_uint16_t avail, contig;
  if(wr >= IN_BYTES) wr -= IN_BYTES;
  avail  = IN_BYTES - s->in_fill;
  contig = IN_BYTES - wr;
  if(contig > avail) contig = avail;
  contig >>= 1;
  if((ogg_int16_t)contig < *words) *words = (ogg_int16_t)contig;
  if(*words <= 0) { *words = 0; return 0; }
  return &s->in[wr >> 1];
}

void oggs_wrote(ogg_int16_t words)
{
  if(words > 0) S->in_fill += (ogg_uint16_t)words << 1;
}

ogg_int16_t oggs_queued(void)
{
  return (ogg_int16_t)(ogg_uint16_t)(S->q_in - S->q_out);
}

ogg_uint32_t oggs_bytepos(void)
{
  return S->bytepos;
}

void oggs_page_accept(void)
{
  oggs_t *s = S;
  if(s->state != ST_PENDING) return;
  if(s->page.continued)
  {
    /* joined mid-packet (start or after a seek): drop the fragment */
    if(!s->cur_active) s->cur_skip = 1;
  }
  else
  {
    /* a packet left unfinished on the previous page is lost */
    _drop_partial(s);
    s->cur_skip = 0;
  }
  s->seg = 0;
  s->seg_open = 0;
  s->first_on_page = 1;
  s->state = ST_BODY;
}

void oggs_page_skip(void)
{
  oggs_t *s = S;
  ogg_int16_t i;
  if(s->state != ST_PENDING) return;
  s->body_left = 0;
  for(i = 0; i < s->nseg; i++) s->body_left += s->hdr[27 + i];
  _drop_partial(s);
  s->cur_skip = 0;
  s->state = ST_SKIP;
}

static void _start_packet(oggs_t *s)
{
  s->cur_active = 1;
  s->cur_len = 0;
  s->cur_start = s->pk_wr;
  s->cur_comment = 0;
  s->cur_bos = (s->first_on_page && s->page.bos) ? 1 : 0;
  s->first_on_page = 0;
}

static void _finish_packet(oggs_t *s)
{
  oggs_qent *e = &s->q[s->q_wi];
  e->start = s->cur_start;
  e->len = s->cur_len;
  if(s->seg == s->last_term)
  {
    e->granulepos = s->page.granulepos;
    e->eos = s->page.eos;
  }
  else
  {
    e->granulepos.hi = -1;
    e->granulepos.lo = 0xffffffffUL;
    e->eos = 0;
  }
  e->bos = s->cur_bos;
  e->packetno = s->packetno++;
  s->q_wi++;
  if(s->q_wi >= OGGS_MAXQ) s->q_wi = 0;
  s->q_in++;			/* publish */
  s->cur_active = 0;
  s->cur_len = 0;
}

static void _parse_header(oggs_t *s)
{
  ogg_uint16_t *h = s->hdr;
  oggs_page_info *p = &s->page;
  ogg_int16_t i;
  ogg_uint32_t body = 0;

  p->granulepos.lo = (ogg_uint32_t)h[6] | ((ogg_uint32_t)h[7] << 8) |
                     ((ogg_uint32_t)h[8] << 16) | ((ogg_uint32_t)h[9] << 24);
  p->granulepos.hi = (ogg_int32_t)((ogg_uint32_t)h[10] | ((ogg_uint32_t)h[11] << 8) |
                     ((ogg_uint32_t)h[12] << 16) | ((ogg_uint32_t)h[13] << 24));
  p->serialno = (ogg_uint32_t)h[14] | ((ogg_uint32_t)h[15] << 8) |
                ((ogg_uint32_t)h[16] << 16) | ((ogg_uint32_t)h[17] << 24);
  p->pageno = (ogg_uint32_t)h[18] | ((ogg_uint32_t)h[19] << 8) |
              ((ogg_uint32_t)h[20] << 16) | ((ogg_uint32_t)h[21] << 24);
  p->continued = (h[5] & 1) ? 1 : 0;
  p->bos = (h[5] & 2) ? 1 : 0;
  p->eos = (h[5] & 4) ? 1 : 0;
  s->nseg = (ogg_int16_t)h[26];
  s->last_term = -1;
  for(i = 0; i < s->nseg; i++)
  {
    body += h[27 + i];
    if(h[27 + i] < 255) s->last_term = i;
  }
  p->pos = s->page_pos;
  p->size = 27 + (ogg_uint32_t)s->nseg + body;
}

ogg_int16_t oggs_parse(oggs_page_info *pi)
{
  oggs_t *s = S;
  ogg_uint16_t b;

  for(;;)
  {
    switch(s->state)
    {
      case ST_CAPTURE:
        while(s->in_fill)
        {
          b = _getbyte(s);
          if(b == (ogg_uint16_t)("OggS"[s->cap] & 0xff))
          {
            if(s->cap == 0) s->page_pos = s->bytepos - 1;
            s->cap++;
            if(s->cap == 4) break;
          }
          else if(b == 'O')
          {
            s->cap = 1;
            s->page_pos = s->bytepos - 1;
          }
          else s->cap = 0;
        }
        if(s->cap < 4) return OGGS_NEED_DATA;
        s->cap = 0;
        s->hdr[0] = 'O'; s->hdr[1] = 'g'; s->hdr[2] = 'g'; s->hdr[3] = 'S';
        s->hdr_n = 4;
        s->state = ST_HEADER;
        /* fall through */

      case ST_HEADER:
        while(s->hdr_n < 27 || s->hdr_n < 27 + (ogg_int16_t)s->hdr[26])
        {
          if(!s->in_fill) return OGGS_NEED_DATA;
          s->hdr[s->hdr_n++] = _getbyte(s);
          if(s->hdr_n == 5 && s->hdr[4] != 0) break;	/* not a version 0 page */
        }
        if(s->hdr[4] != 0) { s->state = ST_CAPTURE; continue; }
        _parse_header(s);
        s->state = ST_PENDING;
        /* fall through */

      case ST_PENDING:
        *pi = s->page;
        return OGGS_PAGE;

      case ST_SKIP:
        if(s->body_left && s->in_fill)
        {
          ogg_uint16_t take = s->in_fill;
          if((ogg_uint32_t)take > s->body_left) take = (ogg_uint16_t)s->body_left;
          _skipbytes(s, take);
          s->body_left -= take;
        }
        if(s->body_left) return OGGS_NEED_DATA;
        s->state = ST_CAPTURE;
        continue;

      case ST_BODY:
        for(;;)
        {
          if(s->seg_open && s->seg_left == 0)
          {
            /* segment s->seg fully read */
            s->seg_open = 0;
            if(s->hdr[27 + s->seg] < 255)
            {
              if(s->cur_skip) s->cur_skip = 0;
              else if(s->cur_active) _finish_packet(s);
            }
            s->seg++;
          }
          if(!s->seg_open)
          {
            if(s->seg >= s->nseg) break;		/* page done */
            if(!s->cur_active && !s->cur_skip)
            {
              if((ogg_uint16_t)(s->q_in - s->q_out) >= OGGS_MAXQ) return OGGS_FULL;
              _start_packet(s);
            }
            s->seg_left = (ogg_int16_t)s->hdr[27 + s->seg];
            s->seg_open = 1;
            continue;
          }
          if(!s->in_fill) return OGGS_NEED_DATA;
          if(_discarding(s))
          {
            ogg_uint16_t take = s->in_fill;
            if(take > (ogg_uint16_t)s->seg_left) take = (ogg_uint16_t)s->seg_left;
            _skipbytes(s, take);
            s->seg_left -= take;
            continue;
          }
          if((ogg_uint16_t)(s->p_bytes - s->c_bytes) >= RING_BYTES)
          {
            /* ring full: wait for the decoder, unless this packet alone fills it */
            if((ogg_uint16_t)(s->q_in - s->q_out) == 0) return OGGS_ERR_BIG;
            return OGGS_FULL;
          }
          if(s->cur_len == 0 || s->cur_comment)
          {
            b = _getbyte(s);
            if(s->cur_len == 0 && b == 3) s->cur_comment = 1;
            _putbyte(s, b);
            s->cur_len++;
            s->seg_left--;
          }
          else
          {
            /* bobris: the rest of the segment in runs (OGGV_misc.c
               ogg_copybytes), as far as the input, the ring space and
               both rings' ends allow: as the byte loop, faster */
            ogg_uint16_t run = (ogg_uint16_t)s->seg_left;
            ogg_uint16_t room = (ogg_uint16_t)(RING_BYTES - (ogg_uint16_t)(s->p_bytes - s->c_bytes));
            if(run > s->in_fill) run = s->in_fill;
            if(run > room) run = room;
            if(run > (ogg_uint16_t)(IN_BYTES - s->in_rd)) run = (ogg_uint16_t)(IN_BYTES - s->in_rd);
            if(run > (ogg_uint16_t)(RING_BYTES - s->pk_wr)) run = (ogg_uint16_t)(RING_BYTES - s->pk_wr);
            ogg_copybytes(s->ring, s->pk_wr, s->in, s->in_rd, run);
            s->in_rd += run;
            if(s->in_rd >= IN_BYTES) s->in_rd = 0;
            s->in_fill -= run;
            s->bytepos += run;
            s->pk_wr += run;
            if(s->pk_wr >= RING_BYTES) s->pk_wr = 0;
            s->p_bytes += run;
            s->cur_len += run;
            s->seg_left -= run;
          }
        }
        s->state = ST_CAPTURE;
        continue;
    }
  }
}

/* Bytes ahead of the parse point that will be thrown away anyway: the rest
 * of a skipped page, or the rest of a discarded packet on this page (comment
 * header art, a fragment after a seek). Only while the input is empty, so
 * the caller can move the file position instead of reading them. */
ogg_uint32_t oggs_skippable(void)
{
  oggs_t *s = S;
  ogg_uint32_t k;
  ogg_int16_t i;
  if(s->in_fill) return 0;
  if(s->state == ST_SKIP) return s->body_left;
  if(s->state != ST_BODY || !s->seg_open || !_discarding(s)) return 0;
  k = (ogg_uint32_t)s->seg_left;
  for(i = s->seg; s->hdr[27 + i] == 255 && i + 1 < s->nseg; )
  {
    i++;
    k += s->hdr[27 + i];
  }
  return k;
}

/* Account for k skippable bytes the caller jumps over (input empty). The
 * jump is shortened by one byte if needed so the next read stays word
 * aligned; the caller seeks to oggs_bytepos(). */
void oggs_jump(ogg_uint32_t k)
{
  oggs_t *s = S;
  ogg_uint32_t left;
  if(s->in_fill || k > oggs_skippable()) return;
  if((s->bytepos + k) & 1) k--;
  if(!k) return;
  if(s->state == ST_SKIP)
    s->body_left -= k;
  else
  {
    left = k;
    for(;;)
    {
      ogg_uint16_t take = (left > (ogg_uint32_t)s->seg_left)? (ogg_uint16_t)s->seg_left : (ogg_uint16_t)left;
      s->seg_left -= take;
      left -= take;
      if(!left) break;
      /* move on into the next (continuation) segment of the same packet */
      s->seg++;
      s->seg_left = (ogg_int16_t)s->hdr[27 + s->seg];
    }
  }
  s->in_rd = (ogg_uint16_t)((s->in_rd + k) % IN_BYTES);
  s->bytepos += k;
}

/*--------------------------------------------------------------------------
 * Consumer side (coder task). */
ogg_int16_t oggs_packetout(ogg_packet *op)
{
  oggs_t *s = S;
  oggs_qent *e;
  ogg_uint16_t first;

  OGGS_LOCK();
  if(s->out || (ogg_uint16_t)(s->q_in - s->q_out) == 0)
  {
    OGGS_UNLOCK();
    return 0;
  }
  e = &s->q[s->q_ri];
  s->out = 1;
  OGGS_UNLOCK();

  first = RING_BYTES - e->start;
  e->ref[0].buffer = &s->ringbuf;
  e->ref[0].begin = e->start;
  if(e->len > first)
  {
    e->ref[0].length = first;
    e->ref[0].next = &e->ref[1];
    e->ref[1].buffer = &s->ringbuf;
    e->ref[1].begin = 0;
    e->ref[1].length = e->len - first;
    e->ref[1].next = 0;
  }
  else
  {
    e->ref[0].length = e->len;
    e->ref[0].next = 0;
  }
  op->packet = &e->ref[0];
  op->bytes = e->len;
  op->b_o_s = e->bos;
  op->e_o_s = e->eos;
  op->granulepos = e->granulepos;
  op->packetno.hi = 0;
  op->packetno.lo = e->packetno;
  return 1;
}

void oggs_packet_release(ogg_packet *op)
{
  oggs_t *s = S;
  oggs_qent *e;
  OGGS_LOCK();
  if(!s->out) { OGGS_UNLOCK(); return; }
  e = &s->q[s->q_ri];
  s->pk_tail += e->len;
  if(s->pk_tail >= RING_BYTES) s->pk_tail -= RING_BYTES;
  s->c_bytes += e->len;
  s->q_ri++;
  if(s->q_ri >= OGGS_MAXQ) s->q_ri = 0;
  s->q_out++;
  s->out = 0;
  OGGS_UNLOCK();
  op->packet = 0;
}
