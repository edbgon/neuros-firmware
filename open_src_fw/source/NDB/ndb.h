/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2004 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// Database system module C header file.
///
/// <B>REVISION</B>
/// @li 05/25/2003 M.GAO	<br>
///     Initial creation.
///
#ifndef NDB__H
#define NDB__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"
#include "../message/message.h"
#include "../generic/generic.h"
#include "../fat/fat.h"

/*-- SHARED DEFINITIONS -----------------------------------------------------*/

///
/// NDB header signature.
#define NDB_SIGNATURE 	0x4E555253	// 'NURS'

#define AR_LEN			64	///< Maximum artist string length.
#define TI_LEN			128 ///< Maximum title string length.
#define AL_LEN			64  ///< Maximum album string length.
#define GE_LEN			64  ///< Maximum genre string length.

#define GENRE_PSI		0
#define ALBUM_PSI		1

///
/// NDB header structure definition.
typedef struct
{
	unsigned short lengOfHeader;	///< length in words, including this word.
	unsigned short attr;			///< attribute.
	unsigned short status;			///< DB status.
	unsigned short reserve[3];		///< reserved words.
	unsigned long  signature;		///< signature words.
} st_NDBHEADER;

///
/// NDB entry header structure definition.
typedef struct
{
	unsigned short lengOfEntry;		///< length of entry, including header.
	unsigned short artistOffset;	///< artist field offset.
	unsigned short albumOffset;		///< album field offset.
	unsigned short genreOffset;		///< genre field offset.
	unsigned short pathOffset;		///< path field offset.
	unsigned short reserved1;		///< reserved word.
	unsigned long  duration;		///< track duration in seconds.
	unsigned long  size;			///< track file size in bytes.
	unsigned short reserved2;		///< reserved word.
	unsigned short checksum;		///< entry header checksum word.
} st_NDBENTRYHEADER;

///
/// NDB entry structure definition
typedef struct
{
	st_NDBENTRYHEADER header;		///< entry header.
	unsigned char 	  title[TI_LEN];///< title field.
	unsigned char     artist[AR_LEN];///< artist field.
	unsigned char     album[AL_LEN];///< album field.
	unsigned char     genre[GE_LEN];///< genre field.
	unsigned char     path[FAT_MAXLFN];///< path field.
} st_NDBENTRY;

///
/// MRI header structure definition.
typedef struct
{
	unsigned short lengOfHeader;	///< length in words, including this word.
	unsigned short numOfEntry;		///< total entry number.
	unsigned short reserve[2];		///< reserved words.
} st_MRIHEADER;

///
/// MRI entry structure definition.
typedef struct
{
	unsigned long ndbOffset;		///< NDB offset.
	unsigned long hashID;			///< master record hash ID.
} st_MRIENTRY;

///
/// PSI header structure definition.
typedef struct
{
	unsigned short lengthOfHeader;	///< length in words, including this word.
	unsigned short numOfEntry;		///< total number of sorting key entries.
	unsigned short reserve[2];		///< reserved words.
} st_PSIHEADER;

///
/// PSI entry structure definition.
typedef struct
{
	unsigned long ndbOffset;		///< NDB offset.
	unsigned long ssiOffset;		///< SSI offset.
	unsigned long hashID;			///< sorting record hash ID.
} st_PSIENTRY;

///
/// SSI header structure definition.
typedef struct
{
	unsigned short lengthOfHeader;	///< length in words, including this word.
	unsigned short reserve1;		///< reserved word.
	unsigned long  pFirstEmptyBlock;///< file pointer to the first empty block.
	unsigned short reserve2[4];		///< reserved words.
} st_SSIHEADER;

///
/// SSI entry structure definition.
typedef struct
{
	unsigned long ndbOffset;		///< NDB offset.
	unsigned long hashID;			///< sorting record hash ID.
} st_SSIENTRY;

///
/// First SSI entry structure definition.
typedef struct
{
	unsigned short lengthOfBlock;	///< Number of words in current block.
	unsigned short entryNum;		///< Number of entry in current block.
	unsigned short reserved[2];		///< reserved zero.
} st_FIRSTSSIENTRY;


///
/// CPI header structure definition.
typedef struct
{
	unsigned short lengthOfHeader;	///< length in words, including this word.
	unsigned short numOfEntry;		///< total number of sorting key entries.
	unsigned short reserve[2];		///< reserved words.
} st_CPIHEADER;

///
/// CPI entry structure definition.
typedef struct
{
	unsigned long ndbOffset;		///< NDB offset.
	unsigned long ssiOffset;		///< SSI offset.
	unsigned long csiOffset;		///< CSI offset.
	unsigned long hashID;			///< sorting record hash ID.
} st_CPIENTRY;

///
/// CSI header structure definition.
typedef struct
{
	unsigned short lengthOfHeader;	///< length in words, including this word.
	unsigned short reserve1;		///< reserved word.
	unsigned long  pFirstEmptyBlock;///< file pointer to the first empty block.
	unsigned short reserve2[4];		///< reserved words.
} st_CSIHEADER;

///
/// CSI entry structure definition.
typedef struct
{
	unsigned long ndbOffset;		///< NDB offset.
	unsigned long ssiOffset;		///< SSI offset.
	unsigned long hashID;			///< sorting record hash ID.
} st_CSIENTRY;

///
/// First CSI entry structure definition.
typedef struct
{
	unsigned short lengthOfBlock;	///< Number of words in current block.
	unsigned short entryNum;		///< Number of entry in current block.
	unsigned short reserved[4];		///< reserved zero.
} st_FIRSTCSIENTRY;
	

/*-- GLOBAL DATA OBJECT REFERENCE -------------------------------------------*/
extern const char    strDBDIR[];
extern const char    strAUDIODIR[];
extern const char    strAUDIO[];
extern const char    strPCAUDIO[];
extern const char    strFAILEDHISI[];
extern const char    strIDEDHISI[];
extern const char    strUNIDEDHISI[];

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/
#ifndef SP_SUPPORT

#define 		NDB_init() ;

#else

unsigned int 	NDB__checksum(st_NDBENTRYHEADER *);
unsigned long 	NDB__createRecordHashID(const unsigned short * record);
unsigned int	NDB__insertMri(st_MRIENTRY *, File *, File *, unsigned short, unsigned char *);

short 			NDB__strcmp(const char *, const char *);
void 			NDB_init(void);
int 			NDB_getTitle(unsigned long, File *, unsigned short *);
int 			NDB_getArtist(unsigned long, File *, unsigned short *);
int 			NDB_getAlbum(unsigned long, File *, unsigned short *);
int 			NDB_getGenre(unsigned long, File *, unsigned short *);

BOOL 			NDB_insertMri(unsigned long, File *, File *, st_NDBENTRY *);
BOOL 			NDB_insertMriBuf(unsigned long, File *, unsigned short *, st_NDBENTRY *);
BOOL 			NDB_putMriBuf(File *, File *, unsigned short *);

BOOL 			NDB_insertPsiBuf(int, File *, File *, unsigned short *, st_MRIENTRY *);
BOOL			NDB_putPsiBuf(int, File *, File *, unsigned short *);

#endif
/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* NDB__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
