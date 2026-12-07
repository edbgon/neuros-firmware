/*****************************************************************************
                           C   H E A D E R   F I L E

    bobris branch: sector cache for the hard disk and NAND drivers.

******************************************************************************/

/// @file
///
/// A small least-recently-used cache of disk sectors, kept in external
/// program SRAM (SRAM3) and copied with READA/WRITA, since data memory is
/// full. One cache per disk; each is only used under that disk's driver
/// lock (HDD_lock / NAND_lock), so no extra locking is needed.
///
/// Coherence: the drivers' sector write functions forget the sector, and
/// mount, unmount, format and NAND revive clear the whole cache.
///

#ifndef DCACHE__H
#define DCACHE__H

#include "../feature.h"

#define DCACHE_HDD		0
#define DCACHE_NAND		1

/// Sectors cached per disk (each takes 256 words of SRAM3). The NAND cache
/// is the bigger one: the database (index and record files) is always read
/// from the NAND flash disk, with the slow NAND read path.
#define DCACHE_LINES_HDD	8
#define DCACHE_LINES_NAND	32
#define DCACHE_LINES_ALL	(DCACHE_LINES_HDD + DCACHE_LINES_NAND)

void DCACHE_invalidate(unsigned short disk);
BOOL DCACHE_read(unsigned short disk, unsigned long sec, unsigned short * pBuf);
void DCACHE_fill(unsigned short disk, unsigned long sec, unsigned short * pBuf);
void DCACHE_forget(unsigned short disk, unsigned long sec);

#endif /* DCACHE__H */
