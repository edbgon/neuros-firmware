/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to remove PAI entry.
///
/// <B>REVISION</B>
/// @li 10/22/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "db.h"
#include "db_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

// Maximum PAI remove operation buffer length in long words.
#define DB_MAXPAIBUFLEN		64	

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(DB__removePAIentry, ".db_code")
/// 
/// Function removes specified PAI entry.
///
/// @param id
///			DB ID.
/// @param entry
///			DB data entry offset.
/// @param pai
///			PAI start offset.
/// @param pEntryNum
///			Pointer to number of entry left.
/// @return
///			TRUE if PAI successfully removed, otherwise FALSE.
///
BOOL DB__removePAIentry(	DB_ID				id, 
							DB_MDBOFFSET		entry, 
							DB_PAIOFFSET		pai,
							unsigned short *	pEntryNum)
{	
	st_DBPAICTL		control;
	DB_PAIOFFSET	rdstart;
	DB_PAIOFFSET	wrstart;
	unsigned short	dataleft;
	unsigned short	counter;
	unsigned short	rdlen;
	unsigned short	wrlen;
	unsigned short	ii;	
	DB_MDBOFFSET	rdbuf[DB_MAXPAIBUFLEN];
	DB_MDBOFFSET	wrbuf[DB_MAXPAIBUFLEN];
	DB_MDBOFFSET *	pWr;
	File *			idxfile;

	idxfile = FAT_fopen(DB__name(id, PAI), r_b);
	FAT_fseek(idxfile, pai - sizeof(st_DBPAICTL), SEEK_HEAD);
	FAT_fread(idxfile, (unsigned short *)&control, sizeof(st_DBPAICTL));

	rdstart = pai;
	wrstart = pai;
	dataleft = control.entryNum;
	*pEntryNum = control.entryNum;

	while(dataleft)
	{
		if(dataleft > DB_MAXPAIBUFLEN)	rdlen = DB_MAXPAIBUFLEN << 1;			
		else							rdlen = dataleft << 1;

		counter = 0;

		FAT_fread(idxfile, (unsigned short *)rdbuf, rdlen);

		pWr = wrbuf;

		for(ii = 0; ii < (rdlen>>1); ii++)
		{			
			if(rdbuf[ii] != entry)		*pWr++ = rdbuf[ii];
			else						counter++;
		}

		wrlen = rdlen - (counter<<1);
		*pEntryNum -= counter;

		FAT_fseek(idxfile, wrstart, SEEK_HEAD);
		FAT_fwrite(idxfile, (unsigned short *)wrbuf, wrlen);

		wrstart += wrlen;

		dataleft -= (rdlen>>1);

		rdstart += rdlen;

		FAT_fseek(idxfile, rdstart, SEEK_HEAD);
	}


	/* Zero out all free entries. */
	if( control.entryNum > *pEntryNum)
	{
		wrstart = pai + ( (long)(*pEntryNum) << 1 );

		dataleft = (control.entryNum - *pEntryNum) << 1;

		for(ii = 0; ii < DB_MAXPAIBUFLEN; ii++) wrbuf[ii] = 0L;

		while(dataleft)
		{
			if(dataleft > (DB_MAXPAIBUFLEN<<1))	wrlen = (DB_MAXPAIBUFLEN<<1);
			else								wrlen = dataleft;
		
			FAT_fseek(idxfile, wrstart, SEEK_HEAD);
			FAT_fwrite(idxfile, (unsigned short *)wrbuf, wrlen);

			wrstart += wrlen;
			dataleft -= wrlen;
		}
	}


	/* Update entryNum. */
	if(*pEntryNum)
	{
		FAT_fseek(idxfile, pai - sizeof(st_DBPAICTL) + 2, SEEK_HEAD);
		FAT_fwrite(idxfile, pEntryNum, 1);	
	}
	else
	{		
		/* Mark this module to be free. */
		FAT_fseek(idxfile, pai - sizeof(st_DBPAICTL) + 1, SEEK_HEAD);
		control.flag |= PAI_FREE;

		FAT_fwrite(idxfile, (unsigned short *)&control.flag, 1);
		FAT_fwrite(idxfile, pEntryNum, 1);
	}

	FAT_fclose(idxfile);
	
	return TRUE;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
