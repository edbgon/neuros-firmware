/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to delete specified DB record.
///
/// <B>REVISION</B>
/// @li 10/23/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "db.h"
#include "db_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
static void _sortSAI (unsigned long *, USHORT);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
//#pragma CODE_SECTION(DB_deleteRecord, ".db_code")
#pragma CODE_SECTION(DB_deleteRecord, ".sram0_resident")
/// 
/// Function deletes specified record from the root database, it also updtes
///	all corresponding child database.
///
/// @param id
///			DB ID.
/// @param entry
///			DB entry.
/// @return
///			TRUE if record successfully deleted, otherwise FALSE.
///
BOOL DB_deleteRecord(DB_ID id, DB_ENTRY entry)
{
	if(DB__cdDBdir(DB__name(DB__rootID(id), MDB)) == FALSE)   return FALSE;
	return DB__deleteChildRecord(id, entry);
}

#pragma CODE_SECTION(DB_deleteRecordByMdb, ".db_code")
/// 
/// Function deletes specified record indexed by root offset from the 
/// root database, it also updtes all corresponding child database.
///
/// @param id
///			DB ID.
/// @param mdb
///			DB root mdb offset.
/// @return
///			TRUE if record successfully deleted, otherwise FALSE.
///
BOOL DB_deleteRecordByMdb(DB_ID id, DB_MDBOFFSET mdb)
{
	DB_MDBOFFSET offset;
	USHORT		entryNum;
	DB_ENTRY	entry = 1;
	File * 		idxfile;
	BOOL		ret = FALSE;

	if(DB__cdDBdir(DB__name(DB__rootID(id), MDB)) == FALSE)   return FALSE;
	
	// Fetch entry number from SAI file.
	idxfile = FAT_fopen(DB__name(id, SAI), rb);
	FAT_fseek(idxfile, DB_SAIENTRYNUMOFFSET, SEEK_HEAD);
	FAT_fread(idxfile, &entryNum, 1);

	FAT_fseek(idxfile, (unsigned long)(1+DB_SAIFIRSTENTRY)<<2, SEEK_HEAD);
	while(entryNum--)
	{
		if(2!=FAT_fread(idxfile, (unsigned short *)&offset, 2)) break;
		if(mdb == offset)
		{
			ret = TRUE;
			break;
		}
		// Skip the PAI entry.
		if(2!=FAT_fread(idxfile, (unsigned short *)&offset, 2)) break;
		
		entry++;
	}
	FAT_fclose(idxfile);
	
	if(TRUE == ret)	return DB__deleteChildRecord(id, entry);
	
	return FALSE;
}

#pragma CODE_SECTION(DB__deleteChildRecord, ".db_code")
/// 
/// Function deletes an entry form a child DB. It is the caller's responsibility
/// to make sure the PAI entries are all cleared or it is deleted from root, 
/// in which case there is no PAI at all. Function deletes the child DB
/// entry and updates all its children if any.
///
/// @param id
///			DB ID.
/// @param entry
///			DB entry.
/// @return
/// 		TRUE if record successfully deleted, otherwise FALSE.
///
BOOL DB__deleteChildRecord(DB_ID id, DB_ENTRY entry)
{
	DB_ID			childID;
	st_DBIDNODE *	node;
	DB_MDBOFFSET	offset;
	DB_PAIOFFSET	pai;
	unsigned short	entryNum;
	unsigned short	entryLeft;
	File *			idxfile;
	File *			dbfile;
	DB_SAIOFFSET	sai;
   	DB_FIELDIDX    	fldidx;
   	USHORT         	fldlen;
   	USHORT			usTmp, usLen;
   	USHORT			buf[DB_MAXRECLEN];
   	unsigned long	fld[32];// Assuming that one field could hold up to
                            // 32 valid offset values.

	// Get MDB offset from SAI file.
	idxfile = FAT_fopen(DB__name(id, SAI), r_b);
	FAT_fseek(idxfile, (unsigned long)(entry+DB_SAIFIRSTENTRY)<<2, SEEK_HEAD);
	FAT_fread(idxfile, (unsigned short *)&offset, 2);

	// Remove SAI entry.
	FAT_fseek(idxfile, DB_SAIENTRYNUMOFFSET, SEEK_HEAD);
	FAT_fread(idxfile, &entryNum, 1);

	DB_assert(entryNum, DB__DELETECHILDRECORD);
	
	/* Decrement entry number. */
	FAT_fseek(idxfile, -1, SEEK_MID);
	entryNum--;
	FAT_fwrite(idxfile, &entryNum, 1);	
	
	/* Process the rest of the entries. */
	usTmp = (unsigned long)(entryNum - entry)<<2;
	FAT_fseek(idxfile, (unsigned long)(entry + DB_SAIFIRSTENTRY) << 2, SEEK_HEAD);	
	while(usTmp)
	{		
		/* Skip the current entry which should be deleted. */
		FAT_fseek(idxfile, 4, SEEK_MID);

		if(usTmp > DB_MAXRECLEN )	usLen = DB_MAXRECLEN;
		else 						usLen = (unsigned short)usTmp;

		FAT_fread(idxfile, (unsigned short *)buf, usLen);
		FAT_fseek(idxfile, (long)((long)(-4) - usLen ), SEEK_MID);
		FAT_fwrite(idxfile, (unsigned short *)buf, usLen);
		usTmp -= usLen;		
	}

	buf[0] = buf[1] = buf[2] = buf[3] = 0;

	/* Zero out last entry. */
	FAT_fwrite(idxfile, (unsigned short *)buf, 4);
	FAT_fclose(idxfile);

	/* Mark entry as deleted. */
	dbfile = FAT_fopen(DB__name(id, MDB), r_b);

	// Read back the entire record here.
    FAT_fseek(dbfile, offset, SEEK_HEAD);
   	DB__getRecord(dbfile, (DB_DATA *)buf);

	FAT_fseek(dbfile, offset, SEEK_HEAD);
	FAT_fread(dbfile, (unsigned short *)&usTmp, 1);
	usTmp |= RECORD_DELETED;
	FAT_fseek(dbfile, -1, SEEK_MID);
	FAT_fwrite(dbfile, (unsigned short *)&usTmp, 1);
	FAT_fclose(dbfile);


	/* Check all the children database. */
	node = &DB_idtree.node[id];
   	fldidx = 0;

	if(node->child)
	{
		node = node->child;
		
		while(node->next)
		{
			node = node->next;
			childID = node->id;

			fldidx++;
			
			fldlen = DB__getField(buf, fldidx, fld)>>1;
			
			// Sort all SAIs in field if any.
			_sortSAI(fld, fldlen);
			
			idxfile = FAT_fopen(DB__name(childID, SAI), rb);			
			FAT_fseek(idxfile, DB_SAIENTRYNUMOFFSET, SEEK_HEAD);
			FAT_fread(idxfile, &entryNum, 1);

			// Note that entry has to be checked from the end of file to 
			// support recursively deleting. 
			while( (entryNum) && (fldlen) ) 
			{
			   	entryNum--;
				FAT_fseek(idxfile, ((unsigned long)(entryNum + DB_SAIFIRSTENTRY)<<2), SEEK_HEAD);
				FAT_fread(idxfile, (unsigned short *)&sai, 2);
				FAT_fread(idxfile, (unsigned short *)&pai, 2);
				
				if( sai == fld[fldlen-1])
				{
				    fldlen--;

				    // If pai == 0, there is no PAI entries available, does 
				    // NOT need to check.
					if(pai) DB__removePAIentry(childID, offset, pai, &entryLeft);
				}
				
				else continue;
				
				// if( (sai != fld[fldlen-1]) || (pai == 0) ) continue;
				// fldlen may have been post decremented already.
				if(pai == 0) continue;

				if(entryLeft == 0)
				{
					/* Close file before deleting SAI entry. */
					FAT_fclose(idxfile);

					// The first entry always(?) points to the default empty record,
					// do not delete it even when it is empty since it defaults to
					// have at least one virtual record. 				
					if(entryNum != 0)
					{					 
						DB__deleteChildRecord(childID, entryNum);
					}

					/* Reopen SAI file after deleting. */
					idxfile = FAT_fopen(DB__name(childID, SAI), rb);
				}
			}

			/* Close file before return. */
			FAT_fclose(idxfile);
		}
	}

	return TRUE;
}

#pragma CODE_SECTION(_sortSAI, ".db_code")
// Function sorts all SAIs.
static void _sortSAI ( unsigned long * pSAI, USHORT numOfSAI )
{
    BOOL          bSortPending = TRUE;
    USHORT        ii;
    unsigned long sai;
    
    if( numOfSAI < 2 ) return;
    
    while( bSortPending == TRUE )
    {
        ii = numOfSAI;        
        bSortPending = FALSE;
        
        while(ii > 1)
        {
            ii--;
            
            if( (*(pSAI+ii)) <  (*(pSAI+ii-1)) )
            {
            	// Switch.
                sai = *(pSAI+ii);
                *(pSAI+ii) = *(pSAI+ii-1);
                *(pSAI+ii-1) = sai;
                bSortPending = TRUE;
            }        
        }    
    }
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
