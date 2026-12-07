/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2004 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides NDB insertion support.
///
/// <B>REVISION</B>
/// @li 05/25/2004 M.GAO	<br>
///     Initial creation.
///
/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_main.h"
#include "../system/sys_hardware.h"
#include "../system/sys_assert.h"
#include "../menu/tmplt.h"
#include "ndb.h"
#ifdef SP_SUPPORT

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/
extern const unsigned char _char_sorting_table[];

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/

#pragma CODE_SECTION(NDB_putPsiBuf, ".ndb_code")
///
/// Function puts the PSI index buffer into the index file.
/// 
/// @param psiType
///			PSI type.
/// @param ndbfp
///			NDB file pointer.
/// @param psifp
///			PSI index file pointer, has to be r_b mode opened.
/// @param psiBuf
///			index buffer pointer.
/// @return
///			TRUE if index buffer successfully inserted into file, otherwise FALSE.
///
BOOL NDB_putPsiBuf(int psiType, File * ndbfp, File * psifp, unsigned short * psiBuf)
{

}

#pragma CODE_SECTION(NDB_insertMriBuf, ".ndb_code")
///
/// Function checks to insert MRI index to the index buffer for given entry.
/// 
/// @param psiType
///			PSI type.
/// @param ssifp
///			SSI file pointer.
/// @param ndbfp
///			NDB file pointer.
/// @param psiBuf
///			PSI buffer pointer.
/// @param entry
///			MRI entry data pointer.
/// @return
///			TRUE if index successfully inserted, otherwise FALSE.
///
BOOL NDB_insertPsiBuf(int psiType, File * ssifp, File * ndbfp, unsigned short * psiBuf, st_MRIENTRY * entry)
{

}

#pragma CODE_SECTION(NDB_putMriBuf, ".ndb_code")
///
/// Function puts the MRI index buffer into the index file.
/// 
/// @param ndbfp
///			NDB file pointer.
/// @param mrifp
///			MRI index file pointer, has to be r_b mode opened.
/// @param mriBuf
///			index buffer pointer.
/// @return
///			TRUE if index buffer successfully inserted into file, otherwise FALSE.
///
BOOL NDB_putMriBuf(	File * 			ndbfp, 
					File *          mrifp,
					unsigned short *mriBuf)
{
	st_MRIHEADER 	mriHeader;
	st_MRIENTRY *	pMriEntry;
	unsigned short  numOfEntry,
					numOfExistedEntry,
					numOfSkipEntry;
	
	FAT_fseek(mrifp, 0, SEEK_HEAD);
	FAT_fread(mrifp, (unsigned short *)&mriHeader, sizeof(st_MRIHEADER));
	numOfExistedEntry = mriHeader.numOfEntry;
	
	numOfEntry = *mriBuf;
	pMriEntry  = (st_MRIENTRY *)(mriBuf+2);
	
	numOfSkipEntry = 0;
	while(numOfEntry)
	{
		if(numOfSkipEntry == numOfExistedEntry)
		{
			FAT_fwrite(mrifp, (unsigned short *)pMriEntry, numOfEntry*sizeof(st_MRIENTRY));
			break;
		}
		numOfSkipEntry = NDB__insertMri(pMriEntry, ndbfp, mrifp, numOfSkipEntry, NULL);
		
		pMriEntry++;
		numOfExistedEntry++;
		numOfEntry--;
	}
	
	// Update header.
	mriHeader.numOfEntry += *mriBuf;
	FAT_fseek(mrifp, 0, SEEK_HEAD);
	FAT_fwrite(mrifp, (unsigned short *)&mriHeader, sizeof(st_MRIHEADER));

	return TRUE;
}

#pragma CODE_SECTION(NDB_insertMriBuf, ".ndb_code")
///
/// Function checks to insert MRI index to the index buffer for given entry.
/// 
/// @param ndbOffset
///			Entry NDB offset.
/// @param ndbfp
///			NDB file pointer.
/// @param mriBuf
///			MRI buffer pointer.
/// @param entry
///			NDB entry data pointer.
/// @return
///			TRUE if index successfully inserted, otherwise FALSE.
///
BOOL NDB_insertMriBuf(	unsigned long 	ndbOffset, 
						File * 			ndbfp, 
						unsigned short *mriBuf,  
						st_NDBENTRY * 	entry)
{	
	st_MRIENTRY			mriEntry;
	unsigned short		numOfEntry,
						step,
						head,
						cur,
						tail;
	
	mriEntry.ndbOffset = ndbOffset;
	mriEntry.hashID    = NDB__createRecordHashID((const unsigned short *)entry->title);

	numOfEntry = *mriBuf;
		
	if(0 == *mriBuf)
	{	
		memcpy(mriBuf+2, (unsigned short *)&mriEntry, sizeof(st_MRIENTRY));
	}
	else
	{
		short			cmp;
		unsigned short	title[TI_LEN];
		unsigned long   hashID;
		st_MRIENTRY *	tmpEntry;		
		
		cur     = 1;
		hashID  = mriEntry.hashID;
		
		// Check head
		tmpEntry = (st_MRIENTRY *)(mriBuf+2);
		if     (hashID > tmpEntry->hashID) cmp = 1;
		else if(hashID < tmpEntry->hashID) cmp = -1;
		else
		{
			NDB_getTitle(tmpEntry->ndbOffset, ndbfp, title);
			cmp = NDB__strcmp((const char *)entry->title, (const char *)title);
		}
		
		// check tail
		if( (cmp >= 0)&&(numOfEntry > 1) )
		{
			
			cur = numOfEntry;
			tmpEntry = (st_MRIENTRY *)(mriBuf+2+(numOfEntry-1)*sizeof(st_MRIENTRY));
			if     (hashID > tmpEntry->hashID) cmp = 1;
			else if(hashID < tmpEntry->hashID) cmp = -1;
			else
			{
				NDB_getTitle(tmpEntry->ndbOffset, ndbfp, title);
				cmp = NDB__strcmp((const char *)entry->title, (const char *)title);
			}	
			
			// Check middle.
			if( cmp < 0 )
			{
				head    = 1;
				tail    = numOfEntry;
				while(1)
				{	
					if( cmp >= 0 )			
					{ // go forward.
						if( tail <= cur+1 ) break;
						
						step = (tail-cur+1)/2;
						head = cur;
						cur += step;
						
						tmpEntry += step;
					}
					else
					{ // go backward.			
						if( cur <= head+1 ) break;
						
						step = (cur-head+1)/2;
						tail = cur;
						cur -= step;
						
						tmpEntry -= step;
					}			
					
					
					if     (hashID > tmpEntry->hashID) cmp = 1;
					else if(hashID < tmpEntry->hashID) cmp = -1;
					else
					{
						NDB_getTitle(tmpEntry->ndbOffset, ndbfp, title);
						cmp = NDB__strcmp((const char *)entry->title, (const char *)title);
					}
				}	
			}	
		}

		if(cmp >= 0)
		{ // Insert after current node.
		}
		else
		{ 
			// Insert before current node.
			cur--;
		}		
		
		step = cur*sizeof(st_MRIENTRY)+2;
		memmove(mriBuf+step+sizeof(st_MRIENTRY), mriBuf+step, (numOfEntry-cur)*sizeof(st_MRIENTRY));
		memcpy(mriBuf+step, &mriEntry, sizeof(st_MRIENTRY));
	}
	
	// Upate entry number.
	*mriBuf += 1;

	return TRUE;            
}


#pragma CODE_SECTION(NDB_insertMri, ".ndb_code")
///
/// Function checks to insert MRI index for given entry.
/// 
/// @param ndbOffset
///			Entry NDB offset.
/// @param ndbfp
///			NDB file pointer, has to be r_b mode opened.
/// @param mrifp
///			MRI file pointer, has to be r_b mode opened.
/// @param entry
///			NDB entry data pointer.
/// @return
///			TRUE if index successfully inserted, otherwise FALSE.
///
BOOL NDB_insertMri(	unsigned long 	ndbOffset, 
					File * 			ndbfp, 
					File * 			mrifp,
					st_NDBENTRY * 	entry)
{	
	st_MRIENTRY			mriEntry;

	mriEntry.ndbOffset = ndbOffset;
	mriEntry.hashID    = NDB__createRecordHashID((const unsigned short *)entry->title);
	
	return NDB__insertMri(&mriEntry, ndbfp, mrifp, 0, entry->title)? TRUE:FALSE;
}


#pragma CODE_SECTION(NDB__insertMri, ".ndb_code")
/// Function inserts MRI entry.
///
/// @param pMriEntry
/// 		Inserting MRI entry pointer.
/// @param ndbfp
///			NDB file pointer.
/// @param mrifp
///			MRI file pointer, has to be r_b mode opened.
/// @param startMriEntryNum
///			The entry number where search starts.
/// @param pTitle
///			NDB entry title data pointer.
/// @return
///			Next entry number right after newly inserted entry.
///
unsigned int NDB__insertMri(st_MRIENTRY * 		pMriEntry, 
							File * 				ndbfp, 
							File * 				mrifp, 
							unsigned short 		startMriEntryNum, 
							unsigned char *		pTitle)
{
	st_MRIHEADER	mriHeader;
	unsigned short 	step,
					head, 
					tail,
					cur,
					title2[TI_LEN];
		
	FAT_fseek(mrifp, 0, SEEK_HEAD);
	FAT_fread(mrifp, (unsigned short *)&mriHeader, sizeof(st_MRIHEADER));
	
	cur = 1;
	
	if(0 == mriHeader.numOfEntry)
	{	
		FAT_fwrite(mrifp, (unsigned short *)pMriEntry, sizeof(st_MRIENTRY));
	}
	else
	{
		short			cmp;
		unsigned short	numOfEntry,
						title[TI_LEN];
		unsigned long   hashID;
		st_MRIENTRY		tmpEntry;		
		
		hashID = pMriEntry->hashID;
		numOfEntry = mriHeader.numOfEntry;
		
  		cur = startMriEntryNum+1;	

		FAT_fseek(mrifp, (startMriEntryNum)*sizeof(st_MRIENTRY), SEEK_MID);
		numOfEntry -= startMriEntryNum;
		
		// Check head
		FAT_fread(mrifp, (unsigned short *)&tmpEntry, sizeof(st_MRIENTRY));
		if     (hashID > tmpEntry.hashID) cmp = 1;
		else if(hashID < tmpEntry.hashID) cmp = -1;
		else
		{
			if(NULL == pTitle)
			{
				NDB_getTitle(pMriEntry->ndbOffset, ndbfp, title2);
				pTitle = (unsigned char *)title2;
			}
			
			NDB_getTitle(tmpEntry.ndbOffset, ndbfp, title);
			cmp = NDB__strcmp((const char *)pTitle, (const char *)title);
		}
		
		// check tail
		if( (cmp >= 0)&&(numOfEntry > 1) )
		{
			cur = numOfEntry+startMriEntryNum;
				
			FAT_fseek(mrifp, (numOfEntry-2)*sizeof(st_MRIENTRY), SEEK_MID);
			FAT_fread(mrifp, (unsigned short *)&tmpEntry, sizeof(st_MRIENTRY));
			
			if     (hashID > tmpEntry.hashID) cmp = 1;
			else if(hashID < tmpEntry.hashID) cmp = -1;
			else
			{
				if(NULL == pTitle)
				{
					NDB_getTitle(pMriEntry->ndbOffset, ndbfp, title2);
					pTitle = (unsigned char *)title2;
				}
				NDB_getTitle(tmpEntry.ndbOffset, ndbfp, title);
				cmp = NDB__strcmp((const char *)pTitle, (const char *)title);
			}	
			
			// Check middle.
			if( cmp < 0 )
			{
				long            offset;

				head    = startMriEntryNum+1;
				tail    = numOfEntry;

				while(1)
				{	
					if( cmp >= 0 )			
					{ // go forward.
						if( tail <= cur+1 ) break;
						
						step = (tail-cur+1)/2;
						head = cur;
						offset = (step-1)*sizeof(st_MRIENTRY);
						cur += step;
					}
					else
					{ // go backward.			
						if( cur <= head+1 ) break;
						
						step = (cur-head+1)/2;
						tail = cur;
						offset = 0 - (long)(step+1)*sizeof(st_MRIENTRY);
						cur -= step;
					}			
					
					FAT_fseek(mrifp, offset, SEEK_MID);
					FAT_fread(mrifp, (unsigned short *)&tmpEntry, sizeof(st_MRIENTRY));
					
					if     (hashID > tmpEntry.hashID) cmp = 1;
					else if(hashID < tmpEntry.hashID) cmp = -1;
					else
					{
						if(NULL == pTitle)
						{
							NDB_getTitle(pMriEntry->ndbOffset, ndbfp, title2);
							pTitle = (unsigned char *)title2;
						}
						NDB_getTitle(tmpEntry.ndbOffset, ndbfp, title);
						cmp = NDB__strcmp((const char *)pTitle, (const char *)title);
					}
				}	
			}	
		}
		
		if(cmp >= 0)
		{ // Insert after current node.
			FAT_finsert( mrifp, mrifp->ptr, 
						(unsigned short *)pMriEntry, sizeof(st_MRIENTRY), 0);
		}
		else
		{ 
			// Insert before current node.
			FAT_finsert( mrifp, mrifp->ptr-sizeof(st_MRIENTRY), 
						(unsigned short *)pMriEntry, sizeof(st_MRIENTRY), 0);
		}		
	}
	
	// Upate header.
	mriHeader.numOfEntry++;
	FAT_fseek(mrifp, 0, SEEK_HEAD);
	FAT_fwrite(mrifp, (unsigned short *)&mriHeader, sizeof(st_MRIHEADER));
	
	return cur;            
}


#pragma CODE_SECTION(NDB__strcmp, ".ndb_code")
/// Function compares two NDB record strings.
///
/// @param str1
/// 		string 1.
/// @param str2
///			string 2.
/// @return
///			If string 1 > string 2 return 1;
/// 		If string 1 = string 2 return 0;
///			If string 1 < string 2 return -1;
///
short NDB__strcmp(const char * str1, const char * str2)
{
	unsigned short	value1,
					value2,
					byteH, 
					byteL;

	while( 1 ) 
	{
		if( (*str1 == *str2)&&(*str1 == 0) ) return 0;
		
		byteH = *str1 >> 8;
		byteL = *str1 & 0xFF;
		if ( byteL<128 ) byteL = _char_sorting_table[byteL];		
		if ( byteH<128 ) byteH = _char_sorting_table[byteH];
		value1 = (byteH<<8) | byteL;
		
		byteH = *str2 >> 8;
		byteL = *str2 & 0xFF;
		if ( byteL<128 ) byteL = _char_sorting_table[byteL];		
		if ( byteH<128 ) byteH = _char_sorting_table[byteH];
		value2 = (byteH<<8) | byteL;
		
		if(value1 > value2)      return 1;
		else if(value1 < value2) return -1;
		else 
		{
			str1++;
			str2++;
		}
	}
}


#pragma CODE_SECTION(NDB__createRecordHashID, ".ndb_code")
/// Function creates NDB record hash ID.
///
/// @param record
/// 		NDB record string.
/// @return
///			NDB record ID.
///
unsigned long NDB__createRecordHashID(const unsigned short * record)
{
	unsigned short	byte;
	unsigned long   id;
	
	id = 0L;
	
	byte = (*record)>>8;
	if( 0 == byte ) return id;
	id = (byte<128)? (unsigned long)_char_sorting_table[byte] << 24 : (unsigned long)byte << 24;
	
	byte = (*record)&0x0ff;
	if( 0 == byte ) return id;
	id |= (byte<128)? (unsigned long)_char_sorting_table[byte] << 16 : (unsigned long)byte << 16;

	record++;
	
	byte = (*record)>>8;
	if( 0 == byte ) return id;
	id |= (byte<128)? _char_sorting_table[byte] << 8 : byte << 8;
	
	byte = (*record)&0x0ff;
	if( 0 == byte ) return id;
	id |= (byte<128)? _char_sorting_table[byte] : byte;

	return id;
}

#endif
/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
