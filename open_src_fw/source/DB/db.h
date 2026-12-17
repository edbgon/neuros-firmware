/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// Database system module C header file.
///
/// <B>REVISION</B>
/// @li 10/22/2003 M.GAO	<br>
///     Initial creation.
///
#ifndef DB__H
#define DB__H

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
/// Maximum DB file name length, this definition over rides FAT definition
/// to save memory.
#define DB_MAXLFN 32

///
/// Move registration to SRAM to save memory.
#define DB_REGIST2SRAM	

///
/// Maximum database ID.
#define DB_MAX_ID			0x018

///
/// Maximum num of concurrent opened DBs.
#define DB_OPENMAX			4
///
/// Maximum length of record in words.
#define DB_MAXRECLEN		512	
///
/// Maximum length of record field in words.
#define DB_MAXFIELDLEN		256
///
/// Maximum DB key name in words.
#define DB_MAXNAMELEN 		32

#define DB_INVALID_ENTRY	0xFFFF		/* Maximum entry is 0xFFFE. */
#define DB_INVALID_HDL		0xFFFF		/* Invalid database handle. */
#define DB_INVALID_ID		0xFFFF		/* Invalid database ID. */
#define DB_INVALID_MDB		0xFFFFFFFFL /* Invalid db mdb offset. */

#define DB_HEADER_SIGNATURE 0x574F4944L
#define DB_SAI_SIGNATURE	0x05181971L
#define DB_PAI_SIGNATURE	0x01162002L

#define DB_SAIFIRSTENTRY	 3	/* SAI file first entry offset. */
#define	DB_SAIENTRYNUMOFFSET 4	/* SAI entryNum control offset. */

#define DB_MINPAILEN		32	/* Minimum PAI module data length in words. */
#define DB_PAIHEADERLEN		8	/* PAI file header length in words. */

#define DB_ID_OFFSET		15
#define DB_PNAME_OFFSET		16

#define DB_FLDDLMT			'#'
#define DB_RECDLMT			'%'
#define DB_BAGDLMT			'$'
#define DB_ESCCHAR			'/'

/* DB record flag bit definitions. */
#define RECORD_DELETED		0x0001

/* DB PAI flag bit definitions. */
#define PAI_FREE			0x0001

// DB data type definitions.
typedef unsigned short		DB_ID;			/* DB ID type. */
typedef unsigned short		DB_FLAG;		/* DB flag type. */
typedef unsigned short		DB_ENTRY;		/* DB entry index type. */
typedef unsigned short		DB_FIELDIDX;	/* DB field index type. */
typedef unsigned short		DB_HDL;			/* DB handle type. */
typedef unsigned short		DB_FIELDLEN;	/* DB field length type. */
typedef unsigned short		DB_RECLEN;		/* DB record length type. */
typedef void 				DB_DATA;		/* DB data type. */
typedef unsigned short		DB_DATALEN;		/* DB data length in words. */
typedef char *				DB_FNAME;		/* DB file name type. */
typedef unsigned short *	DB_DSPDATA;		/* DB display data type. */
typedef unsigned short		DB_DSPDATALEN;	/* DB display data length type. */
typedef unsigned short		DB_DSPDATAIDX;	/* DB display data index type. */
typedef unsigned long		DB_MDBOFFSET;	/* DB MDB file offset type. */
typedef unsigned long		DB_PAIOFFSET;	/* DB PAI file offset type. */
typedef unsigned long		DB_SAIOFFSET;	/* DB SAI file offset type. */

///
/// DB file extention name enumeration definition.
typedef enum 
{
	MDB,
	SAI,
	PAI,
	Invalid_ext
} DB_FEXTNAME;

///
/// DB insertion data tree node structure definition.
struct DB_dinode;
typedef struct DB_dinode 
{	
	struct DB_dinode *		prev;		///< Previous node. 
	struct DB_dinode *		next;		///< Next node.
	struct DB_dinode *		parent;		///< Parent node.
	struct DB_dinode *		child;		///< First child.
	DB_MDBOFFSET			mdb;		///< mdb offset.
	DB_DATA	*				data;	    ///< data pointer.
	DB_RECLEN				len;        ///< record length.
	DB_ID					id;         ///< node DB ID.
} st_DBDINODE;

///
/// DB ID tree node structure definition.
struct DB_idnode;
typedef struct DB_idnode 
{
	struct DB_idnode *		prev;		///< Previous node.
	struct DB_idnode *		next;		///< Next node.
	struct DB_idnode *		parent;		///< Parent node.
	struct DB_idnode *		child;		///< First child.
	DB_ID					id;			///< node DB ID.
} st_DBIDNODE;


///
/// DB ID tree structure definition.
typedef struct 
{	
	unsigned short		counter;		///< Tree node counter. 
	st_DBIDNODE			node[DB_MAX_ID];///< Tree node holder. 
} st_DBIDTREE;

///
/// DB header structure definition.
typedef struct 
{	
	unsigned short		len;
	unsigned short 		attribute;		
	unsigned short 		status;		
	unsigned short 		numOfKeys;		
	unsigned short		numOfFields;
	
	//unsigned long		recordStart;
	unsigned short		recordStartHi;
	unsigned short		recordStartLo;
	
	//unsigned long	ptrXIM;
	unsigned short		ptrXIMhi;
	unsigned short		ptrXIMlo;
	
	unsigned short		reserved[6];
	unsigned short		id;
} st_DBHEADER;
/* DB attribute bits definitions. */
#define		DB_ROOT			0x0001
#define		DB_REMOVABLE	0x0002

///
/// DB information structure definition.
typedef struct 
{	
	DB_ID				id;
	unsigned short 		attribute;		
	unsigned short 		status;		
	unsigned short 		numOfKeys;		
	unsigned short		numOfFields;
	unsigned short		numOfSAIent;
	unsigned short 		numOfPAIent;///< Number of PAI entries under current query.
	unsigned long		ptrXIM;		///< Generic XIM data pointer.
	BOOL				bVirtual;	///< If DB is virtual.
} st_DBINFO;

///
/// DB query control structure definition.
typedef struct 
{
	DB_SAIOFFSET	idx;
	DB_PAIOFFSET	pai;

	BOOL			free;
	File *			dbfile;
	File *			idxfile;
	unsigned short	step; 	///< Entry step in long words.
} st_DBQUERYCTL;


///
/// DB registration structure definition.
typedef struct 
{
#ifdef DB_REGIST2SRAM	
	unsigned long	fname;
#else
	DB_FNAME		fname;	///< file name. 
#endif
	unsigned short	len;	///< file name length.
} st_DBREGIST;

///
/// DB PAI module control data structure definition. 
typedef struct 
{
	unsigned short	dlen;
	unsigned short	flag;
	unsigned short	entryNum;
	unsigned short	reserved[3];
} st_DBPAICTL;

///
/// DB navigation support structure.
typedef struct
{
	DB_ID idedhisi;
	DB_ID unidedhisi;
	DB_ID failedhisi;
	DB_ID audio;
	DB_ID pcaudio;
} st_DBNAV;

/*-- GLOBAL DATA OBJECT REFERENCE -------------------------------------------*/
/// Sort weight per character byte (DB__compare.c): letters fold case and
/// accents, so equal weights = same letter group (bobris: FF/REW jumps).
extern const unsigned char _char_sorting_table[256];
extern const char    strDBBUPDIR[];
extern const char    strDBDIR[];
extern const char    strAUDIODIR[];
extern const char    strAUDIO[];
extern const char    strPCAUDIO[];
extern const char    strFAILEDHISI[];
extern const char    strIDEDHISI[];
extern const char    strUNIDEDHISI[];

extern st_DBREGIST	 DB_registration[];
extern st_DBIDTREE	 DB_idtree;
extern st_DBQUERYCTL DB_qctl[];
extern st_DBINFO	 DB_qinfo[];
extern st_DBNAV		 DBnav;

extern LCK_Obj 				LCK_db;
#define DB_LOCK(tick)		LCK_pend(&LCK_db, tick)
#define DB_UNLOCK()			LCK_post(&LCK_db)

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/
BOOL 		DB_add2child(DB_MDBOFFSET,DB_ID,const DB_DATA *);
BOOL 		DB_deleteRecord(DB_ID, DB_ENTRY);
BOOL 		DB_deleteRecordByMdb(DB_ID, DB_MDBOFFSET);
BOOL 		DB_removeRecord(DB_ID, DB_ENTRY, DB_ENTRY);
DB_FIELDLEN DB_getField(const DB_DATA *,DB_FIELDIDX,DB_DATA *,st_DBINFO *);
DB_ENTRY 	DB_getSaiByMdb(ULONG,DB_ID);
DB_MDBOFFSET DB_getMdbByRecord(DB_ID, const unsigned short *);
#if 1
st_DBINFO * DB_info(DB_HDL);
#else
BOOL 		DB_info(DB_ID, st_DBINFO *);
#endif
BOOL		DB_init(void);
DB_ID		DB_mount(const DB_FNAME);
DB_HDL 		DB_queryFirst(DB_ID,DB_FIELDIDX,DB_ENTRY,DB_ENTRY,DB_DATA *);
BOOL 		DB_queryNext(DB_HDL, DB_ENTRY, DB_DATA *);
BOOL		DB_queryClose(DB_HDL);
BOOL		DB_umount(DB_ID);
DB_ID 		DB_parentID(DB_ID);
#define 	DB_rootID(id) DB__rootID(id)
DB_ID		DB_childID(DB_ID, DB_FIELDIDX);
#define		DB_fieldIndex(id) DB__fieldIndex(id)

void 		DB_setSyncMark(const char *);
BOOL 		DB_checkSyncMark(const char *);

BOOL 		DB__addSAIentry(DB_ID,DB_ENTRY,DB_MDBOFFSET,DB_PAIOFFSET);
BOOL 		DB__cdDBdir(const DB_FNAME);
BOOL 		DB__deleteChildRecord(DB_ID, DB_ENTRY);
DB_FIELDIDX DB__fieldIndex(DB_ID);
DB_FIELDLEN DB__getField(const DB_DATA *,DB_FIELDIDX,DB_DATA *);
BOOL 		DB__getRecord(File *, DB_DATA *);
BOOL 		DB__info(DB_ID, st_DBINFO *);
DB_DATA * 	DB__locateField(const DB_DATA *, DB_FIELDIDX);
DB_FNAME 	DB__name(DB_ID, DB_FEXTNAME);
DB_RECLEN 	DB__recordLen(const DB_DATA *);
BOOL 		DB__recordPosition(DB_ID,DB_ENTRY *,const DB_DATA *,BOOL);
BOOL 		DB__removePAIentry(DB_ID,DB_MDBOFFSET,DB_PAIOFFSET,unsigned short *);
DB_ID		DB__rootID(DB_ID);
DB_ID 		DB__register(const DB_FNAME, st_DBIDNODE *, st_DBIDNODE *);

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* DB__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
