/*****************************************************************************
                           C   M O D U L E   F I L E

    bobris branch: sector cache for the hard disk and NAND drivers.

******************************************************************************/

/// @file
///
/// See dcache.h. Line data and the line table live in SRAM3 (program space, section
/// .diskcache); the tags below are in data memory.
///

#include "dcache.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/// One line table entry (4 words so its offset is line << 2 in assembly).
typedef struct
{
	unsigned short	sechi;	///< Sector held by this line, high word.
	unsigned short	seclo;	///< Sector held by this line, low word.
	unsigned short	used;	///< 0: empty, otherwise LRU stamp (higher = newer).
	unsigned short	pad;
} DCACHE_ENT;

typedef struct
{
	unsigned short	line;	///< Line index (0 .. DCACHE_LINES_ALL-1).
	unsigned short *data;	///< Data-memory buffer (256 words, or one entry).
} DCACHE_XFER;

extern void DCACHE__progRead(DCACHE_XFER * x);	// store line -> data
extern void DCACHE__progWrite(DCACHE_XFER * x);	// data -> store line
extern void DCACHE__tblRead(DCACHE_XFER * x);	// table entry -> data
extern void DCACHE__tblWrite(DCACHE_XFER * x);	// data -> table entry

/*-- STATIC DATA ------------------------------------------------------------*/
// The line table is in program SRAM (data memory is full) and starts as
// garbage, so the first call clears it. These two are explicitly initialised
// (TI's C runtime does not zero globals; NAND_readSec can run before the
// first mount, e.g. for system parameters).
static unsigned short	stamp[2] = {0, 0};
static unsigned short	dcacheReady = 0;

#define DCACHE_BASE(d)	((d)? DCACHE_LINES_HDD : 0)
#define DCACHE_NUM(d)	((d)? DCACHE_LINES_NAND : DCACHE_LINES_HDD)

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(DCACHE__get, ".saram0_3_resident")
static void DCACHE__get(unsigned short line, DCACHE_ENT * e)
{
	DCACHE_XFER x;
	x.line = line;
	x.data = (unsigned short *)e;
	DCACHE__tblRead(&x);
}

#pragma CODE_SECTION(DCACHE__put, ".saram0_3_resident")
static void DCACHE__put(unsigned short line, DCACHE_ENT * e)
{
	DCACHE_XFER x;
	x.line = line;
	x.data = (unsigned short *)e;
	DCACHE__tblWrite(&x);
}

#pragma CODE_SECTION(DCACHE__ready, ".saram0_3_resident")
static void DCACHE__ready(void)
{
	DCACHE_ENT e;
	unsigned short ii;
	if(dcacheReady) return;
	e.sechi = e.seclo = e.used = e.pad = 0;
	for(ii = 0; ii < DCACHE_LINES_ALL; ii++) DCACHE__put(ii, &e);
	stamp[0] = stamp[1] = 0;
	dcacheReady = 1;
}

#pragma CODE_SECTION(DCACHE_invalidate, ".saram0_3_resident")
void DCACHE_invalidate(unsigned short disk)
{
	DCACHE_ENT e;
	unsigned short ii;
	DCACHE__ready();
	e.sechi = e.seclo = e.used = e.pad = 0;
	for(ii = 0; ii < DCACHE_NUM(disk); ii++) DCACHE__put(DCACHE_BASE(disk) + ii, &e);
	stamp[disk] = 0;
}

#pragma CODE_SECTION(DCACHE__touch, ".saram0_3_resident")
/// Give a line the newest LRU stamp (renumbering when the counter wraps).
static void DCACHE__touch(unsigned short disk, unsigned short ii, DCACHE_ENT * e)
{
	if(stamp[disk] == 0xFFFF)
	{
		DCACHE_ENT o;
		unsigned short jj;
		for(jj = 0; jj < DCACHE_NUM(disk); jj++)
		{
			if(jj == ii) continue;
			DCACHE__get(DCACHE_BASE(disk) + jj, &o);
			if(o.used) { o.used = 1; DCACHE__put(DCACHE_BASE(disk) + jj, &o); }
		}
		stamp[disk] = 1;
	}
	e->used = ++stamp[disk];
	DCACHE__put(DCACHE_BASE(disk) + ii, e);
}

#pragma CODE_SECTION(DCACHE__find, ".saram0_3_resident")
static short DCACHE__find(unsigned short disk, unsigned long sec, DCACHE_ENT * e)
{
	unsigned short ii;
	unsigned short hi = (unsigned short)(sec >> 16), lo = (unsigned short)sec;
	for(ii = 0; ii < DCACHE_NUM(disk); ii++)
	{
		DCACHE__get(DCACHE_BASE(disk) + ii, e);
		if(e->used && (e->seclo == lo) && (e->sechi == hi)) return (short)ii;
	}
	return -1;
}

#pragma CODE_SECTION(DCACHE_read, ".saram0_3_resident")
/// Copy a cached sector into pBuf. Returns FALSE if it is not cached.
BOOL DCACHE_read(unsigned short disk, unsigned long sec, unsigned short * pBuf)
{
	DCACHE_XFER x;
	DCACHE_ENT	e;
	short ii;
	DCACHE__ready();
	ii = DCACHE__find(disk, sec, &e);
	if(ii < 0) return FALSE;
	x.line = DCACHE_BASE(disk) + ii;
	x.data = pBuf;
	DCACHE__progRead(&x);
	DCACHE__touch(disk, ii, &e);
	return TRUE;
}

#pragma CODE_SECTION(DCACHE_fill, ".saram0_3_resident")
/// Remember a sector just read from the disk (replaces the oldest line).
void DCACHE_fill(unsigned short disk, unsigned long sec, unsigned short * pBuf)
{
	DCACHE_XFER x;
	DCACHE_ENT	e;
	short ii;
	DCACHE__ready();
	ii = DCACHE__find(disk, sec, &e);
	if(ii < 0)
	{
		unsigned short jj, oldest = 0xFFFF;
		ii = 0;
		for(jj = 0; jj < DCACHE_NUM(disk); jj++)
		{
			DCACHE__get(DCACHE_BASE(disk) + jj, &e);
			if(e.used < oldest)
			{
				oldest = e.used;
				ii = (short)jj;
			}
		}
	}
	x.line = DCACHE_BASE(disk) + ii;
	x.data = pBuf;
	DCACHE__progWrite(&x);
	e.sechi = (unsigned short)(sec >> 16);
	e.seclo = (unsigned short)sec;
	e.pad = 0;
	DCACHE__touch(disk, ii, &e);
}

#pragma CODE_SECTION(DCACHE_forget, ".saram0_3_resident")
/// Drop a sector (called before it is written).
void DCACHE_forget(unsigned short disk, unsigned long sec)
{
	DCACHE_ENT e;
	short ii;
	DCACHE__ready();
	ii = DCACHE__find(disk, sec, &e);
	if(ii >= 0)
	{
		e.used = 0;
		DCACHE__put(DCACHE_BASE(disk) + ii, &e);
	}
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
