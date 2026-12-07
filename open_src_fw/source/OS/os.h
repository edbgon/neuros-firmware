/* os.h - bobris: the firmware's own kernel: tasks, semaphores, locks, mailboxes,
   software interrupts, heaps (OS_kernel.c, OS_asm.asm). The names are those the
   firmware uses. Copyright (c) 2026 bobris. Same licence as the rest of the firmware. */
#ifndef OS_H_
#define OS_H_
#include <std.h>

typedef struct TSK_Obj TSK_Obj;
typedef TSK_Obj *TSK_Handle;
typedef struct { TSK_Obj *head, *tail; } OS_Queue;

typedef struct { Int count; OS_Queue wait; } SEM_Obj;
typedef SEM_Obj *SEM_Handle;
typedef struct { Int type; } SEM_Attrs;
extern SEM_Attrs SEM_ATTRS;

struct TSK_Obj {
	Uns			sp;			/* OS_asm.asm: first */
	TSK_Obj		*next;		/* in a ready or waiting queue */
	OS_Queue	*queue;		/* the one it is in */
	TSK_Obj		*all;		/* all tasks */
	Int			pri;
	Ptr			env;
	Uns			timeout;	/* ticks left, 0: none */
	Int			waiting;	/* blocked */
	Int			ok;			/* what the wait gives back */
	Fxn			fxn;
	Ptr			mem;		/* stack from the heap */
	Uns			*stack;
	Uns			stacksize;
};
typedef struct { Int priority; Ptr stack; Uns stacksize; Int stackseg; Ptr environ; String name; Bool exitflag; } TSK_Attrs;
typedef struct { TSK_Attrs attrs; Uns used; } TSK_Stat;
extern TSK_Attrs TSK_ATTRS;
extern TSK_Obj	*OS_cur;
extern TSK_Obj	TSK_idle, TSK_sys;

typedef struct { SEM_Obj sem; TSK_Obj *owner; Int n; } LCK_Obj;
typedef LCK_Obj *LCK_Handle;
typedef struct { SEM_Obj data, room; Uns size, len, rd, wr; Char *buf; } MBX_Obj;
typedef MBX_Obj *MBX_Handle;
typedef struct SWI_Obj { Fxn fxn; Uns mailbox, initial; Int posted; } SWI_Obj;
typedef SWI_Obj *SWI_Handle;

#define TSK_self()		(OS_cur)
#define TSK_getpri(t)	((t)->pri)
#define TSK_getenv(t)	((t)->env)
#define TSK_setenv(t, e) ((t)->env = (Ptr)(e))
TSK_Handle TSK_create(Fxn fxn, TSK_Attrs *attrs, ...);
Void	TSK_delete(TSK_Handle t);
Void	TSK_exit(void);
Int		TSK_setpri(TSK_Handle t, Int pri);
Void	TSK_sleep(Uns ticks);
Void	TSK_disable(void);
Void	TSK_enable(void);

#define SEM_count(s)	((s)->count)
#define SEM_reset(s, n)	((s)->count = (n))
SEM_Handle SEM_create(Int count, SEM_Attrs *attrs);
Void	SEM_delete(SEM_Handle s);
Bool	SEM_pend(SEM_Handle s, Uns timeout);
Void	SEM_post(SEM_Handle s);
#define SEM_ipost(s)	SEM_post(s)

Bool	LCK_pend(LCK_Handle l, Uns timeout);
Void	LCK_post(LCK_Handle l);

MBX_Handle MBX_create(Uns size, Uns len, Ptr attrs);
Void	MBX_delete(MBX_Handle m);
Bool	MBX_pend(MBX_Handle m, Ptr msg, Uns timeout);
Bool	MBX_post(MBX_Handle m, Ptr msg, Uns timeout);

Void	SWI_post(SWI_Handle s);
Void	SWI_andn(SWI_Handle s, Uns mask);
Void	SWI_disable(void);
Void	SWI_enable(void);

Uns		HWI_disable(void);
Void	HWI_enable(void);
Void	HWI_restore(Uns old);

Int		MEM_define(Ptr base, Uns length, Ptr attrs);
Ptr		MEM_alloc(Int seg, Uns size, Uns align);
Bool	MEM_free(Int seg, Ptr p, Uns size);

LgUns	CLK_gethtime(void);
Uns		CLK_countspms(void);

extern SWI_Obj	SWI_codecData, SWI_pcm;
extern SEM_Obj	SEM_sysaudio;
extern LCK_Obj	LCK_diskdb, LCK_nand, LCK_fatnand, LCK_fathdd, LCK_fathdd2, LCK_fatnand2, LCK_hdd, LCK_spi, LCK_db;
#endif
