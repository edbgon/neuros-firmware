/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to insert a record to specified leaf database.
///
/// <B>REVISION</B>
/// @li 10/22/2003 M.GAO	<br>
///     Initial creation.
/// @li 02/18/2004 M.GAO	<br>
///		Type cast file seek constants to enable sign extension, thus to 
///		prevent a negative offset turning to a big positive one.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "db.h"
#include "db_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
static DB_PAIOFFSET _checkPAI(DB_ID,DB_PAIOFFSET,DB_MDBOFFSET);
static DB_PAIOFFSET _createPAIentry(DB_ID,DB_MDBOFFSET);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(DB__insert2leaf, ".db_code")
/// 
/// Function inserts a record to specified leaf database. Function returns the 
/// child database MDB data offset. It is the caller's responsibility to 
/// maintain id integrity.
///
///	@param id
///			Child DB ID.
/// @param parentId
///			Parent DB ID.
///	@param pParentRecord
///			Parent DB record.
/// @param pRecord
///			Child DB record.
/// @param len
///			Child DB record length.
///	@param bAlwaysInsert
///			Insert control
/// @return
///			Child DB MDB data offset.
///
DB_MDBOFFSET DB__insert2leaf(	DB_ID				id, 
								DB_ID				parentId,
								DB_MDBOFFSET		parentMdb, 							 
								const DB_DATA *		pParentRecord,
								const DB_DATA *		pRecord,							 
								DB_RECLEN			len,
								BOOL				bAlwaysInsert)
{
	DB_MDBOFFSET	leafMdb;
	DB_MDBOFFSET	leafPai;
	DB_PAIOFFSET	newPaiStart;
	DB_PAIOFFSET	newPai;
	DB_ENTRY		entry;
	DB_PAIOFFSET	rdStart;
	unsigned short	moduleLen;
	
	union 
	{		
		unsigned short		field[DB_MAXFIELDLEN];
		
		struct 
		{
			unsigned short	pai[DB_MINPAILEN];
			unsigned short	clear[DB_MINPAILEN];
		} pai;	
	} buf;

	DB_PAIOFFSET	paiOffset;
	st_DBPAICTL		control;
	unsigned short	ii;
	File *			idxfile;
	File *			dbfile;
	
	/* First round, check if record already exists. */
	if( DB__recordPosition(id, &entry, pRecord, FALSE) == FALSE)
	{
		/* Record does not exits, append to MDB file. */
		dbfile = FAT_fopen(DB__name(id, MDB), ab);
		
		leafMdb = dbfile->size;
		FAT_fwrite(dbfile, (unsigned short *)pRecord, len);
		FAT_fclose(dbfile);

		/* Create a new entry to PAI file. */
		leafPai = _createPAIentry(id, parentMdb);

		/* Add entry to SAI file. */
		DB__addSAIentry(id, entry, leafMdb, leafPai);

		return leafMdb;
	}


	/* Record exists, all we need to do here is to update the
	** PAI entry if it exists, or create new PAI if it does not 
	** exist.
	*/

	/* Fetch PAI entry index. */
	idxfile = FAT_fopen(DB__name(id, SAI), r_b);
	
	FAT_fseek(idxfile, ((unsigned long)entry << 2), SEEK_HEAD);
	FAT_fread(idxfile, (unsigned short *)&leafMdb, 2);
	FAT_fread(idxfile, (unsigned short *)&leafPai, 2);

	if( leafPai == 0L ) 
	{
		/* PAI does not exist, add a new entry to PAI file. */
		leafPai = _createPAIentry(id, parentMdb);
			
		/* Update PAI entry in SAI file. */
		FAT_fseek(idxfile, -2, SEEK_MID);
		FAT_fwrite(idxfile, (unsigned short *)&leafPai, 2);
		FAT_fclose(idxfile);

		return leafMdb;
	}
	FAT_fclose(idxfile);
	
	
	/* Record exists and SAI contains a valid PAI entry. We'll check
	** to insert into the existed PAI module. 
	*/
	if( bAlwaysInsert == FALSE ) 
	{
		/* Check to see if PAI already exists. */
		if( _checkPAI(id, leafPai, parentMdb) )
		{					
			/* Everything matches, do NOT update. */
			return leafMdb;
		}
	}

	
	/* Now to check PAI entry number to see if a new module needs to 
	** be created.
	*/

	/* Read back control data of the current module. */
	idxfile = FAT_fopen(DB__name(id, PAI), r_b);
	
	/* Points to control data. */
	FAT_fseek(idxfile, leafPai - sizeof(st_DBPAICTL), SEEK_HEAD);
	FAT_fread(idxfile, (unsigned short *)&control, sizeof(st_DBPAICTL));

	paiOffset = 
	newPai = leafPai;			

			
	if(control.entryNum == ( (control.dlen - sizeof(st_DBPAICTL) - 2)>>1 ) )
	{
		/* Entry full, free this entry and move it to the end of file.
		**
		** NOTE:
		**		There might be a TRAP here, ideally we need to search
		**		throught the PAI to see if there is any available entry
		**		with a size bigger than the current one. Here we just
		**		choose not to search and directly create a new moudle
		**		at the end of the PAI file. 
		*/

		/* Set up PAI clear buffer. */
		for(ii = 0; ii < DB_MINPAILEN; ii++) buf.pai.clear[ii] = 0;
		
		newPaiStart = idxfile->size;

		/* Check if current module is at the file end. If it is, we'll expand
		** current module instead of allocating a new one.
		*/	
		if(newPaiStart == leafPai - sizeof(st_DBPAICTL) + control.dlen)
		{
			/* At the end of the file. */			
			control.dlen += DB_MINPAILEN;

			/* Update module length before moving it. */
			FAT_fseek(idxfile, -(long)sizeof(st_DBPAICTL), SEEK_MID);
			FAT_fwrite(idxfile, (unsigned short *)&control.dlen, 1); 

					
			/* Clear all the newly-added entries. */
			FAT_fseek(idxfile, newPaiStart, SEEK_HEAD);
			FAT_fwrite(idxfile, buf.pai.clear, DB_MINPAILEN);
		}

		else
		{
			/* We'll have to allocate a new module. To prevent PAI
			** file gets too much fragmented, set up a flag here to
			** do defragmentation( NOT SUPPORTED. ). 
			*/
			paiOffset = 
			newPai    = newPaiStart + sizeof(st_DBPAICTL);;

			FAT_fseek(idxfile, leafPai - sizeof(st_DBPAICTL), SEEK_HEAD);

			/* Read back first block. */
			FAT_fread(idxfile, buf.pai.pai, DB_MINPAILEN);
			FAT_fseek(idxfile, (long)(-DB_MINPAILEN), SEEK_MID);

			/* Mark this module to be free. */
			buf.pai.clear[0] = control.dlen;
			buf.pai.clear[1] = PAI_FREE;


			FAT_fwrite(idxfile, buf.pai.clear, DB_MINPAILEN);


			/* Restore clear buffer. */
			buf.pai.clear[0] = 0;
			buf.pai.clear[1] = 0;


			/* Sets up new entry length. */
			buf.pai.pai[0] = control.dlen + DB_MINPAILEN;

			/* Reserve control.dlen. */
			moduleLen = buf.pai.pai[0];


			/* To use the same code as that of direct insertion. We'll 
			** NOT update the entry number here. 
			*/
			//buf.pai.pai[2] = control.entryNum + 1;

			FAT_fseek(idxfile, newPaiStart, SEEK_HEAD);
			FAT_fwrite(idxfile, buf.pai.pai, DB_MINPAILEN);

			newPaiStart += DB_MINPAILEN;

			rdStart = leafPai - sizeof(st_DBPAICTL) + DB_MINPAILEN;

			control.dlen -= DB_MINPAILEN;				
					
			while(control.dlen)
			{
				FAT_fseek(idxfile, rdStart, SEEK_HEAD);
				FAT_fread(idxfile, buf.pai.pai, DB_MINPAILEN);

				FAT_fseek(idxfile, (long)(-DB_MINPAILEN), SEEK_MID);
				FAT_fwrite(idxfile, buf.pai.clear, DB_MINPAILEN);

				FAT_fseek(idxfile, newPaiStart, SEEK_HEAD);
				FAT_fwrite(idxfile, buf.pai.pai, DB_MINPAILEN);

				rdStart      += DB_MINPAILEN;
				newPaiStart  += DB_MINPAILEN;

				control.dlen -= DB_MINPAILEN;
			}

			FAT_fseek(idxfile, newPaiStart, SEEK_HEAD);
			FAT_fwrite(idxfile, buf.pai.clear, DB_MINPAILEN);
			FAT_fclose(idxfile);

			/* Update the SAI file. */
			idxfile = FAT_fopen(DB__name(id, SAI), r_b);
			FAT_fseek(idxfile, ((unsigned long)entry<<2) + 2, SEEK_HEAD);
			FAT_fwrite(idxfile, (unsigned short *)&newPai, 2);
			FAT_fclose(idxfile);

			/* Restore control.dlen. */
			control.dlen = (unsigned short)moduleLen;


			/* Reopen the PAI file. */
			idxfile = FAT_fopen(DB__name(id, PAI), r_b);
		}
	}

	/* Let's insert the record PAI here. */

	/* Update entryNum first. */
	FAT_fseek(idxfile, newPai - sizeof(st_DBPAICTL) + 2, SEEK_HEAD);

	control.entryNum++;

	FAT_fwrite(idxfile, (unsigned short *)&control.entryNum, 1); 
	
	// If add2child, always append.
	if( bAlwaysInsert == FALSE ) 
	{
		// This has to be an insertion to root DB.
		dbfile = FAT_fopen(DB__name(parentId, MDB), rb);
		
  		/* Check to insert. */
		FAT_fseek(idxfile, newPai, SEEK_HEAD);

		while(1)
		{
			FAT_fread(idxfile, (unsigned short *)&rdStart, 2);
	
			if(rdStart == 0L) break;
	
			FAT_fseek(dbfile, rdStart, SEEK_HEAD);
			FAT_fread(dbfile, buf.field, DB_MAXFIELDLEN);
	
			if(DB__compare(buf.field, pParentRecord) < 0)
			{
				newPai += 2;
			}
			else break;
		}
	
		FAT_fclose(dbfile);
	}
	else  newPai += (control.entryNum-1)*2; // Append.
	
	FAT_finsert(idxfile, newPai, 
				(unsigned short *)&parentMdb, 2, 
				paiOffset + control.dlen - sizeof(st_DBPAICTL) );
				
	FAT_fclose(idxfile);
	
	return(leafMdb);
}

#pragma CODE_SECTION(_checkPAI, ".db_code")
// Function checks to see if specified PAI entry exists and returns the offset
// if it does.
static DB_PAIOFFSET _checkPAI(	DB_ID				id, 
						  		DB_PAIOFFSET		pai, 
						  		DB_MDBOFFSET		mdb )
{

	DB_PAIOFFSET	matchPai;
	DB_MDBOFFSET	matchMdb;
	File *			idxfile;

	matchPai = pai;

	idxfile = FAT_fopen(DB__name(id, PAI), rb);
	FAT_fseek(idxfile, pai, SEEK_HEAD);
	FAT_fread(idxfile, (unsigned short *)&matchMdb, 2); 
	
	while(matchMdb)
	{
		if(matchMdb == mdb) 
		{			
			FAT_fclose(idxfile);
			return matchPai;
		}
		else matchPai += 2;

		FAT_fread(idxfile, (unsigned short *)&matchMdb, 2); 
	}

	FAT_fclose(idxfile);
	
	/* No match found. */
	return 0L;
}

#pragma CODE_SECTION(_createPAIentry, ".db_code")
// Function creates a new PAI module and returns the start of PAI entry.
static DB_PAIOFFSET _createPAIentry(	DB_ID				id, 
							    		DB_MDBOFFSET	parentMdb )
{
	File *				file;
	unsigned long		offset;
	unsigned short		tmp[DB_MINPAILEN];
	unsigned short		len;
	unsigned short		flag;
	unsigned short		ii;
	
		file = FAT_fopen(DB__name(id, PAI), r_b);
		
		offset = (long)DB_PAIHEADERLEN;

		/* Search the first empty module if any. */
		while(1)
		{
			/* Seek to next PAI module. */
			FAT_fseek(file, offset, SEEK_HEAD);

			if(FAT_fread(file, &len, 1) == 0)
			{
				/* End of file. */
				break;
			}

			FAT_fread(file, &flag, 1);
			if( flag & PAI_FREE)
			{
				/* Free PAI found! */

				/* Clear the free flag. */
				flag &= ~PAI_FREE;

				FAT_fseek(file, -1, SEEK_MID);
				FAT_fwrite(file, &flag, 1);

				/* Update entry counter. */
				tmp[0] = 1;

				FAT_fwrite(file, tmp, 1);
				


				/* Skip reserved 3 words. */
				FAT_fseek(file, 3, SEEK_MID);

				/* Write entry. */
				FAT_fwrite(file, (unsigned short *)&parentMdb, 2);
				FAT_fclose(file);

				return (offset + sizeof(st_DBPAICTL));
			}
			offset += len;
		}
		

		/* Add to end of file. */
		FAT_fseek(file, offset, SEEK_HEAD);
		

		/* Following to create a new PAI module. */
		for( ii = 0; ii < DB_MINPAILEN; ii++) tmp[ii] = 0;

		tmp[0] = DB_MINPAILEN;

		tmp[2] = 1;
		
		tmp[sizeof(st_DBPAICTL)] = (unsigned short)((long)parentMdb >> 16);

		tmp[sizeof(st_DBPAICTL) + 1] = (unsigned short)(parentMdb & 0xFFFF);

		FAT_fwrite(file, tmp, DB_MINPAILEN);
		FAT_fclose(file);

		return (offset + sizeof(st_DBPAICTL));
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
