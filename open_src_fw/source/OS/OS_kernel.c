/*****************************************************************************
    OS_kernel.c - bobris: a small priority kernel in place of TI's DSP/BIOS
    (build.py OS=own). Written from the firmware's use of it and TI's public
    API guide. PC test: tools/ostest.

    - Tasks: priority 0 .. 15, the highest ready one runs, first come first
      served within a priority; -1 = not to run.
    - Software interrupts (SWI) run on the system stack with interrupts on and
      come before all tasks. Hardware interrupts run with interrupts off.
    - A task switch also sets the memory window (PMST.DROM) as the task's
      environment says (OS_switch): external RAM or on-chip memory at 8000h.

    Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
 *****************************************************************************/
#include <os.h>

#ifndef OS_HOST
#pragma DATA_SECTION(OS_cur, ".sysdata")
#pragma DATA_SECTION(OS_need, ".sysdata")
#pragma DATA_SECTION(OS_nest, ".sysdata")
#pragma DATA_SECTION(OS_ints, ".sysdata")
#endif
TSK_Obj	*OS_cur;
Int		OS_need;			/* look for another task at the end of the interrupt */
Int		OS_nest;			/* > 0: on the system stack (interrupt or SWI) */
Uns		OS_ints;			/* interrupts taken (counts on; HWI_disable) */

static Int		tskOff, swiOff, swiRun, swiWait;
static OS_Queue	ready[16];
static TSK_Obj	*all;
static LgUns	ticks;
static Int		asleep;			/* TSK_sleep's queue is set up */

TSK_Attrs TSK_ATTRS = { 1, NULL, 0x100, 0, NULL, "", TRUE };
SEM_Attrs SEM_ATTRS = { 0 };
TSK_Obj	TSK_idle, TSK_sys;
SEM_Obj	SEM_sysaudio;
LCK_Obj	LCK_diskdb, LCK_nand, LCK_fatnand, LCK_fathdd, LCK_fathdd2, LCK_fatnand2, LCK_hdd, LCK_spi, LCK_db;

extern int	ENV_idata;
#ifndef OS_HOST
#pragma DATA_SECTION(idleStk, ".sysstk")
#pragma DATA_SECTION(sysStk, ".sysstk")
#pragma DATA_SECTION(heap, ".sysheap")
#endif
static Uns	idleStk[0x100], sysStk[0x140];
#define HEAPLEN	0x1300
static LgUns	heap[HEAPLEN / 2];

extern Int	CODEC_data(), CODEC_pcm(), SYS_main(), SYS_kickoff();
extern void	SYS_hookDelete(TSK_Handle t), SYS_hookExit(void);
extern void	OS_switch(Uns *oldSp, Uns newSp, Int window);
extern void	OS_runSwis(void);	/* OS_swis() on the system stack */
extern Uns	OS_frame(Uns *top, Int window);	/* the stack of a task that has not run */
extern void	OS_startTimer(void);
extern void	OS_cmode(void);		/* OVM, FRCT, C16 off, SXM on */

SWI_Obj	SWI_codecData = { CODEC_data, 3, 3, 0 };

#ifdef OS_METER
/* test aid (build.py METER=1): at each tick count what was running:
   0 idle task, 1 an SWI or interrupt, 2..8 a task of priority 1..7 (8: 7+).
   Every 1000 ticks (5 s) OS_meter gets the percentages [0..8], then
   CODEC_pcm runs/s [9], CODEC_data runs/s [10], task switches/s [11].
   MENU__properties.c shows them. */
Uns		OS_meter[12];
static Uns	mCnt[9], mPcm, mData, mSw, mTicks;
#endif
SWI_Obj	SWI_pcm = { CODEC_pcm, 0, 0, 0 };

/*-- queues (interrupts off) --*/
static void put(OS_Queue *q, TSK_Obj *t)
{
	t->next = NULL;
	t->queue = q;
	if(q->head) q->tail->next = t; else q->head = t;
	q->tail = t;
}

static void cut(TSK_Obj *t)
{
	OS_Queue	*q = t->queue;
	TSK_Obj		*p;

	if(!q) return;
	t->queue = NULL;
	if(q->head == t)
	{
		q->head = t->next;
		return;
	}
	for(p = q->head; p && p->next != t; p = p->next) ;
	if(!p) return;		/* (not in it: never walk past the end) */
	p->next = t->next;
	if(q->tail == t) q->tail = p;
}

static void makeReady(TSK_Obj *t)
{
	t->waiting = 0;
	t->timeout = 0;
	if(t->pri >= 0) put(&ready[t->pri], t);
}

/* run the highest ready task (interrupts off) */
void OS_sched(void)
{
	TSK_Obj	*t, *old;
	Int		p;

	if(OS_nest || tskOff || swiOff)
	{
		OS_need = 1;
		return;
	}
	OS_need = 0;
	for(p = 15; !ready[p].head; p--) ;		/* (TSK_idle is always ready) */
	t = ready[p].head;
	if(t == OS_cur) return;
#ifdef OS_METER
	mSw++;
#endif
	old = OS_cur;
	OS_cur = t;
	OS_switch(&old->sp, t->sp, t->env ? *(int *)t->env : 0);
}

/*-- software interrupts --*/
/* All dispatcher bookkeeping is done with hardware interrupts off. */

static Int swiPending(void)
{
    return SWI_codecData.posted || SWI_pcm.posted;
}

/* Called on the system stack, with interrupts off. */
void OS_swis(void)
{
    SWI_Obj *s;

    if (swiRun || swiOff)
        return;

    swiRun = 1;

    for (;;) {
        /*
         * Select and claim one pending SWI before enabling interrupts.
         * Preserve the existing priority: codec data before PCM.
         */
        if (SWI_codecData.posted)
            s = &SWI_codecData;
        else if (SWI_pcm.posted)
            s = &SWI_pcm;
        else
            break;

        s->posted = 0;
        s->mailbox = s->initial;
#ifdef OS_METER
        if (s == &SWI_pcm) mPcm++; else mData++;
#endif
        swiWait = swiPending();

        OS_cmode();
        HWI_enable();
        (*s->fxn)();
        HWI_disable();
        OS_cmode();

        /*
         * The callback ran with interrupts enabled, so an ISR or another
         * producer may have posted work. Re-read the flags, not just the
         * old swiWait value.
         */
        swiWait = swiPending();
    }

    swiWait = swiPending();
    swiRun = 0;
}

/* Interrupts off. */
static void kick(void)
{
    swiWait = swiPending();

    if (OS_nest || swiOff)
        return;                 /* deferred until outer ISR/SWI exit */

    if (swiWait)
        OS_runSwis();

    if (OS_need)
        OS_sched();
}

Void SWI_post(SWI_Handle s)
{
    Uns i = HWI_disable();

    s->posted = 1;
    swiWait = 1;
    kick();

    HWI_restore(i);
}

Void SWI_andn(SWI_Handle s, Uns mask)
{
    Uns i = HWI_disable();

    s->mailbox &= ~mask;

    if (!s->mailbox) {
        s->posted = 1;
        swiWait = 1;
        kick();
    }

    HWI_restore(i);
}

Void SWI_disable(void)
{
    Uns i = HWI_disable();

    swiOff++;
    HWI_restore(i);
}

Void SWI_enable(void)
{
    Uns i = HWI_disable();

    if (swiOff > 0)
        swiOff--;

    kick();
    HWI_restore(i);
}

/*-- tasks --*/
Void TSK_disable(void)
{
	Uns	i = HWI_disable();
	tskOff++;
	HWI_restore(i);
}

Void TSK_enable(void)
{
	Uns	i = HWI_disable();
	tskOff--;
	if(OS_need) OS_sched();
	HWI_restore(i);
}

/* where a new task starts (interrupts off) */
void OS_taskMain(void)
{
	HWI_enable();
	(*OS_cur->fxn)();
	TSK_exit();
}

static void newTask(TSK_Obj *t, Fxn fxn, Int pri, Uns *stack, Uns size, Ptr env)
{
	Uns	i;

	t->fxn = fxn;
	t->pri = pri;
	t->env = env;
	t->queue = NULL;
	t->waiting = 0;
	t->timeout = 0;
	t->stack = stack;
	t->stacksize = size;
	t->sp = OS_frame(stack + size, env ? *(int *)env : 0);
	i = HWI_disable();
	t->all = all;
	all = t;
	makeReady(t);
	if(OS_cur) OS_sched();
	HWI_restore(i);
}

TSK_Handle TSK_create(Fxn fxn, TSK_Attrs *a, ...)
{
	TSK_Obj	*t = (TSK_Obj *)MEM_alloc(0, sizeof(TSK_Obj), 0);
	Uns		*stack;

	if(!a) a = &TSK_ATTRS;
	if(!t) return NULL;
	t->mem = NULL;
	stack = (Uns *)a->stack;
	if(!stack)
	{
		stack = (Uns *)MEM_alloc(0, a->stacksize, 0);
		if(!stack) { MEM_free(0, t, 0); return NULL; }
		t->mem = stack;
	}
	newTask(t, fxn, a->priority, stack, a->stacksize, a->environ);
	return t;
}

static void leave(TSK_Obj *t)
{
	TSK_Obj	**p;

	cut(t);
	for(p = &all; *p; p = &(*p)->all)
		if(*p == t) { *p = t->all; break; }
	t->pri = -1;
	t->timeout = 0;
}

Void TSK_delete(TSK_Handle t)
{
	Uns	i;

	if(!t) return;
	SYS_hookDelete(t);
	i = HWI_disable();
	leave(t);
	HWI_restore(i);
	if(t->mem) MEM_free(0, t->mem, 0);
	MEM_free(0, t, 0);
}

/* the task stays until it is deleted */
Void TSK_exit(void)
{
	SYS_hookExit();
	HWI_disable();
	for(;;)
	{
		cut(OS_cur);
		OS_cur->pri = -1;
		OS_sched();
	}
}

/* The running task keeps the CPU unless a higher task is ready (as DSP/BIOS):
   it goes first in its new level, not last. Last let the system task (6) run
   in the middle of the new cache task's first NAND_lock (7 -> 6 -> 7), set it
   to 1 there, and the unlock put it back to 7: the song cache then ran above
   the keys, UI and screen (UI stuck ~35 s at each song, glitches). */
static void putFirst(OS_Queue *q, TSK_Obj *t)
{
	t->queue = q;
	t->next = q->head;
	if(!q->head) q->tail = t;
	q->head = t;
}

Int TSK_setpri(TSK_Handle t, Int pri)
{
	Uns	i = HWI_disable();
	Int	old = t->pri;

	if(old != pri)
	{
		if(!t->waiting) cut(t);
		t->pri = pri;
		if(!t->waiting && pri >= 0)
		{
			if(t == OS_cur) putFirst(&ready[pri], t);
			else put(&ready[pri], t);
		}
		OS_sched();
	}
	HWI_restore(i);
	return old;
}

/*-- waiting --*/
/* block the running task on s (interrupts off) */
static Bool block(SEM_Obj *s, Uns timeout)
{
	TSK_Obj	*t = OS_cur;

	cut(t);
	t->waiting = 1;
	t->ok = 0;
	t->timeout = timeout == SYS_FOREVER ? 0 : timeout;
	put(&s->wait, t);
	OS_sched();
	return t->ok;
}

Bool SEM_pend(SEM_Handle s, Uns timeout)
{
	Uns		i = HWI_disable();
	Bool	ok = TRUE;

	if(s->count > 0) s->count--;
	else if(timeout == 0 || OS_nest) ok = FALSE;
	else
	{
		ok = block(s, timeout);
		i = 0;	/* see below */
	}
	HWI_restore(i);
	return ok;
}
/* bobris: a task that had to wait comes back with interrupts on, even if it
   came in with them off (other tasks ran meanwhile with them on anyway). A
   task that waited with them off by mistake (see HWI_disable in OS_asm.asm)
   came back with them off and ran on that way: the system task its whole
   next message, 1.3 ms, and the sound DMA block came late (fast scrolling in
   the song list). */

Void SEM_post(SEM_Handle s)
{
	Uns		i = HWI_disable();
	TSK_Obj	*t = s->wait.head;

	if(t)
	{
		cut(t);
		t->ok = 1;
		makeReady(t);
		OS_sched();
	}
	else s->count++;
	HWI_restore(i);
}

static void semInit(SEM_Obj *s, Int count)
{
	s->count = count;
	s->wait.head = NULL;
}

SEM_Handle SEM_create(Int count, SEM_Attrs *a)
{
	SEM_Obj	*s = (SEM_Obj *)MEM_alloc(0, sizeof(SEM_Obj), 0);
	if(s) semInit(s, count);
	return s;
}

/* Tasks still waiting on a semaphore that goes away are taken off it and stay
   parked (AUDIO_shutdown deletes SEM_coder etc. before the tasks waiting on
   them). Before, the later TSK_delete walked the freed semaphore's queue: once
   the block was reused that was a walk through junk with interrupts off
   (milliseconds: the sound skipped, worse over time) and then a stray write. */
static void semDetach(SEM_Obj *s)
{
	TSK_Obj	*t;

	while((t = s->wait.head) != NULL)
	{
		s->wait.head = t->next;
		t->queue = NULL;
		t->next = NULL;
		t->timeout = 0;
	}
}

Void SEM_delete(SEM_Handle s)
{
	Uns	i;

	if(!s) return;
	i = HWI_disable();
	semDetach(s);
	HWI_restore(i);
	MEM_free(0, s, 0);
}

Void TSK_sleep(Uns n)
{
	static SEM_Obj	never;		/* (nobody posts it) */
	Uns	i = HWI_disable();

	if(n)
	{
		never.count = 0;
		if(!asleep) { never.wait.head = NULL; asleep = 1; }
		block(&never, n);
		i = 0;	/* back with interrupts on (see SEM_pend) */
	}
	HWI_restore(i);
}


/* every 5 ms, from the timer interrupt */
void OS_tick(void)
{
	TSK_Obj	*t;

	ticks++;
#ifdef OS_METER
	{
		Int	c, i;
		if(OS_nest > 1) c = 1;
		else if(OS_cur == &TSK_idle) c = 0;
		else c = OS_cur->pri < 1 ? 2 : (OS_cur->pri > 7 ? 8 : OS_cur->pri + 1);
		mCnt[c]++;
		if(++mTicks == 1000)
		{
			for(i = 0; i < 9; i++) { OS_meter[i] = mCnt[i] / 10; mCnt[i] = 0; }
			OS_meter[9] = mPcm / 5; OS_meter[10] = mData / 5; OS_meter[11] = mSw / 5;
			mPcm = mData = mSw = mTicks = 0;
		}
	}
#endif
	for(t = all; t; t = t->all)
		if(t->timeout && --t->timeout == 0)
		{
			cut(t);
			makeReady(t);
			OS_need = 1;
		}
}

Bool LCK_pend(LCK_Handle l, Uns timeout)
{
	if(l->owner == OS_cur) { l->n++; return TRUE; }
	if(!SEM_pend(&l->sem, timeout)) return FALSE;
	l->owner = OS_cur;
	l->n = 1;
	return TRUE;
}

Void LCK_post(LCK_Handle l)
{
	/* another task than the owner may unlock: the disk task does (LCK_diskdb) */
	if(!l->owner || --l->n) return;
	l->owner = NULL;
	SEM_post(&l->sem);
}

/*-- mailboxes --*/
MBX_Handle MBX_create(Uns size, Uns len, Ptr attrs)
{
	MBX_Obj	*m = (MBX_Obj *)MEM_alloc(0, sizeof(MBX_Obj), 0);

	if(!m) return NULL;
	m->buf = (Char *)MEM_alloc(0, size * len, 0);
	if(!m->buf) { MEM_free(0, m, 0); return NULL; }
	semInit(&m->data, 0);
	semInit(&m->room, len);
	m->size = size;
	m->len = len;
	m->rd = m->wr = 0;
	return m;
}

Void MBX_delete(MBX_Handle m)
{
	Uns	i = HWI_disable();
	semDetach(&m->data);
	semDetach(&m->room);
	HWI_restore(i);
	MEM_free(0, m->buf, 0);
	MEM_free(0, m, 0);
}

static void copy(Char *to, Char *from, Uns n) { while(n--) *to++ = *from++; }

Bool MBX_pend(MBX_Handle m, Ptr msg, Uns timeout)
{
	Uns	i;

	if(!SEM_pend(&m->data, timeout)) return FALSE;
	i = HWI_disable();
	copy((Char *)msg, m->buf + m->rd * m->size, m->size);
	if(++m->rd == m->len) m->rd = 0;
	SEM_post(&m->room);
	HWI_restore(i);
	return TRUE;
}

Bool MBX_post(MBX_Handle m, Ptr msg, Uns timeout)
{
	Uns	i;

	if(!SEM_pend(&m->room, timeout)) return FALSE;
	i = HWI_disable();
	copy(m->buf + m->wr * m->size, (Char *)msg, m->size);
	if(++m->wr == m->len) m->wr = 0;
	SEM_post(&m->data);
	HWI_restore(i);
	return TRUE;
}

/*-- heaps: blocks one after another, each with a header of 2 words: its length
     with the header (even), and 1 if in use --*/
#define SEGS	4
static struct { Uns *base; Uns len; } seg[SEGS];
static Int	segs;

Int MEM_define(Ptr base, Uns len, Ptr attrs)
{
	Uns	*b = (Uns *)base;

	if(segs == SEGS) return -1;
	if((Uns)(LgUns)b & 1) { b++; len--; }
	len &= ~1U;
	b[0] = len;
	b[1] = 0;
	seg[segs].base = b;
	seg[segs].len = len;
	return segs++;
}

Ptr MEM_alloc(Int s, Uns size, Uns align)
{
	Uns	*b, *end, *n;
	Ptr	r = NULL;

	if(size > 0xFFF0U) return NULL;
	size = ((size + 1) & ~1U) + 2;
	TSK_disable();
	b = seg[s].base;
	end = b + seg[s].len;
	while(b < end)
	{
		if(!b[1])
		{
			while((n = b + b[0]) < end && !n[1]) b[0] += n[0];	/* join free blocks */
			if(b[0] >= size)
			{
				if(b[0] > size + 2)
				{
					n = b + size;
					n[0] = b[0] - size;
					n[1] = 0;
					b[0] = size;
				}
				b[1] = 1;
				r = b + 2;
				break;
			}
		}
		b += b[0];
	}
	TSK_enable();
	return r;
}

Bool MEM_free(Int s, Ptr p, Uns size)
{
	if(p) ((Uns *)p)[-1] = 0;
	return TRUE;
}

#ifndef OS_HOST
void *malloc(Uns n) { return MEM_alloc(0, n, 0); }
void free(void *p) { MEM_free(0, p, 0); }
void *calloc(Uns n, Uns m)
{
	Char	*p = (Char *)MEM_alloc(0, n * m, 0), *q = p;
	if(p) for(n *= m; n--; ) *q++ = 0;
	return p;
}

#define TIM		(*(volatile Uns *)0x24)
#define PRDREG	(*(volatile Uns *)0x25)
LgUns CLK_gethtime(void)
{
	Uns		i = HWI_disable();
	LgUns	r = ticks * ((LgUns)PRDREG + 1) + (PRDREG - TIM);
	HWI_restore(i);
	return r;
}
Uns CLK_countspms(void) { return (PRDREG + 1) / 5; }
#endif

static Int idle(void)
{
	for(;;) SYS_kickoff();
}

static void lckInit(LCK_Obj *l) { semInit(&l->sem, 1); l->owner = NULL; }

/* after main(), interrupts off */
void OS_start(void)
{
	Ptr	e = TSK_idle.env;
	Uns	none;

	/* .bss is not cleared at start */
	OS_need = OS_nest = tskOff = swiOff = swiRun = swiWait = segs = asleep = 0;
	for(none = 0; none < 16; none++) ready[none].head = NULL;
	all = OS_cur = NULL;
	ticks = 0;
#ifdef OS_METER
	for(none = 0; none < 12; none++) OS_meter[none] = 0;
	for(none = 0; none < 9; none++) mCnt[none] = 0;
	mPcm = mData = mSw = mTicks = 0;
#endif
	MEM_define(heap, HEAPLEN, NULL);
	semInit(&SEM_sysaudio, 0);
	lckInit(&LCK_diskdb); lckInit(&LCK_nand); lckInit(&LCK_fatnand);
	lckInit(&LCK_fathdd); lckInit(&LCK_fathdd2); lckInit(&LCK_fatnand2);
	lckInit(&LCK_hdd); lckInit(&LCK_spi); lckInit(&LCK_db);
	newTask(&TSK_sys, SYS_main, -1, sysStk, 0x140, &ENV_idata);
	newTask(&TSK_idle, idle, 0, idleStk, 0x100, e);
	OS_startTimer();
	OS_cur = &TSK_idle;
	OS_switch(&none, TSK_idle.sp, 0);
}
