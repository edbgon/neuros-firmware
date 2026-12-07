/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// FAT file system module C header file.
///
/// <B>REVISION</B>
/// @li 10/07/2003 M.GAO	<br>
///     Initial creation.
/// @li 11/12/2003 M.GAO	<br>
///		Added runtime file handle ID supprot.
/// @li 02/01/2004 M.GAO	<br>
///		Added oldFreeClusNum to monitor free cluster number change.
/// @li 04/29/2004 M.GAO	<br>
///		File flush macro definition.
///
#ifndef FAT__H
#define FAT__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"
#include "../message/message.h"
#include "../generic/generic.h"
#include "../nand/nand.h"
#include "../hdd/hdd.h"

/*-- SHARED DEFINITIONS -----------------------------------------------------*/

///
/// Enable date time support for file/dir creation.
#define SET_DATETIME

///
/// Enable this definition removes FAT12 support.
#define _FAT_REMOVE_FAT12_SUPPORT
///
/// Define to record current working directory path name.
#define _RECORD_CURWORKDIR_PATH

///
/// 256 Sectors reserved for bootloader backup in NAND.
#define BOOTLOADER_SEC_LEN 	256 

///
/// 64 sectors reserved for parameters etc.
#define MEDIA_RSV_SEC_LEN  	64  

///
/// Number concurrently opened files.
#define FAT_MAX_FOPEN		16

///
/// Maximum LFN length in bytes.
#define FAT_MAXLFN			(260)
///
/// Invalid FAT sector.
#define FAT_INVALIDSEC		(0xFFFFFFFFL)
///
/// First data cluster.
#define FAT_FIRSTCLUS		(2)

// FAT file/dir attibutes. 
#define FAT_ATTR_RDONLY		0x01    
#define FAT_ATTR_HIDDEN		0x02    
#define FAT_ATTR_SYSTEM		0x04    
#define FAT_ATTR_VOLUME		0x08    
#define FAT_ATTR_DIR		0x10    
#define FAT_ATTR_ARCHIVE	0x20    
#define	FAT_ATTR_LFN		0x0F

#define FAT_LFN_MASK		0x3F

///
/// Disk ID definition.
typedef enum
{
	DISK_C,	///< Hard disk.
	DISK_D	///< NAND disk.
} DISK_ID;


///
/// FAT mount disk returning message.
typedef enum 
{
	FAT_MOUNT_SUCCESS,			///< success.
	FAT_MOUNT_MEDIA_FAILURE,	///< unable to mount media.
	FAT_MOUNT_FAT_FAILURE,		///< unable to mount fat.
	FAT_MOUNT_MEDIA_NOT_PRESENT,///< media not present.
	FAT_MOUNT_UNKNOWN_ERROR
} FAT_MOUNT_MSG;


/// 
/// FAT type enumeration. 
typedef enum 
{	
	FAT_12,
	FAT_16,
	FAT_32,
	FAT_INVALID
} FAT_TYPE;

///
/// FAT format type enumeration
typedef enum 
{
	FAT_HIGH_LEVEL_FORMAT,	///< high-level format, rewrite FAT table.
	FAT_LOW_LEVEL_FORMAT,	///< low-level format, rewrite MBR/BR.
	FAT_MEDIA_FORMAT		///< media level format.
} FAT_FORMAT_TYPE;

///
/// File open mode defintion.
/// Use enumeration instead of string to save memeory. 
typedef enum 
{
    wb,	///< open(if exist) or create(if not exist) binary file to be written continuously only. 
    rb,	///< open binary file to be read only.
    ab,	///< open(if exist) or create(if not exist) binary file to be appended continuously only. 
    r_b,///< open(if exist) or create(if not exist) binary file to be read/written. 
	w_b,///< create binary file to be read/written, not supported yet. 
	a_b,///< append to binary read/write file, not supported yet.
    fopen_invalid_mode
} FOPEN_MODE;

///
/// File seek mode flag. 
typedef enum 
{	
	SEEK_HEAD,	///< From start. 
	SEEK_MID,	///< From current position.
	SEEK_TAIL	///< From end.
} SEEK_MODE;

/// 
// Directory entry type enumeration. 
typedef enum 
{
	ENT_FREE,	///< free entry.
	ENT_DEL,	///< deleted entry.
	ENT_DIR,	///< directory.
	ENT_FILE,	///< file.
	ENT_VOL,	///< volume entry.
	ENT_LFN,	///< long file name entry.
	ENT_INVALID
} ENT_TYPE;

#define FAT_lock(lck) 		LCK_pend(lck, SYS_FOREVER)
#define FAT_unlock(lck)		LCK_post(lck)
typedef BOOL (func_RWSEC) 	(unsigned long, unsigned short *, BOOL);
/// bobris: read several consecutive sectors (sector, count, buffer).
typedef BOOL (func_RDSECS) 	(unsigned long, unsigned short, unsigned short *);
typedef BOOL (func_WRSECS) 	(unsigned long, unsigned short, unsigned short *);

#define DISK_WRITE_PENDING				0x0001
#define DISK_CLUS_SEARCH_ROLLOVER		0x0004
#define DISK_FATWRITE_PENDING			0x0008
///
/// FAT disk data structure.
typedef struct 
{
	unsigned long	brPhySec;		///< Boot record physical sector.  
	unsigned long	curActvPhySec;	///< Current active phySec.  
	unsigned long	FATsz16_32;		///< Sectors per FAT.  
	unsigned long	totalSec16_32;	///< total sectors on disk.
	unsigned long	maxClus;		///< Maximum cluster number.  
	unsigned long	rootDirCluster;	///< Clus num of the 1st cluster of root dir for FAT32  
	unsigned long   rootDirSec;		///< Sector number of root dir offset from boot record.									 
	unsigned long   dataStartSec;	///< First data sector offset from boot record. 									 
	unsigned long	EOC;			///< End of Cluster mark.  
	unsigned short	wordsPerLogSec;	///< words per logical sector.
	unsigned short	numFATs;		///< Number of FATs.
	unsigned short	rootEntCnt;		///< number of root entries.
	unsigned short	wordsPerClus;	///< number of words per cluster.
	unsigned short	maxDirEntPerClus;///< Maximum number of directory entries per cluster.
	unsigned short	rsvdSecCnt;		///< number of reserved sectors.
	unsigned short	maxFndClus;		///< Max num of contiguous clusters to find.
	unsigned long	fsInfoSec;		///< Sector number of FSINFO structure 
	unsigned short	secBuf[256];	///< Data buffer of current active phySec.
	unsigned short	fatSecBuf[256];	///< Data buffer of current active FAT sector. 
	unsigned long	curActvFatPhySec;///< Current active FAT physical sector. 
	unsigned char	secPerClus;		///< number of sectors per cluster.
	FAT_TYPE		fileSysType;	///< FAT type. 
	unsigned short	flag;			///< disk control flags.

	// the following two variables are used for allocate new clusters for files.
	// when no file is open, pStart should equal to pSearch, and bRollover should be FALSE.
	// in other words, upon file closing, a check is to make sure the unused preallocated
	// cluster with the smallest number will be set to newStartSrchClus and oldStartSrchClus.
	unsigned long	newStartSrchClus;///< Every availabe clus search starts from here.
	///
	/// Rollover search stops here, clusters after this one have been processed already.
	unsigned long 	oldStartSrchClus;
	///
	/// The minimum cluster number of those allocated but not used.
	unsigned long 	minAvlblClus;
	///	
	/// number of writable files opened.
	unsigned short	wrFileNum;
	
	///
	/// Used for both FAT32 and FAT16 system, remember how many free cluster left.
	/// Every time fat table is updated, this number should be updated too.
	/// when disk is unmounting, this number will be written back to disk info sector. 
	unsigned long 	freeClusNum; 		
	///
	/// Only used for FAT32 to remember the original free cluster left right after
	///	disk is mounted.
	unsigned long	oldFreeClusNum;
	
	func_RWSEC *	readSec;		///< sector read handle.
	func_RWSEC *	writeSec;		///< sector write handle.	
	LCK_Obj *		lock;			///< disk data access lock.	
	LCK_Obj *		lock2;			///< disk FAT access lock.	
	func_RDSECS *	readSecs;		///< bobris: multi-sector read handle, or 0.
	func_WRSECS *	writeSecs;		///< bobris: multi-sector write handle, or 0.
} st_FATDISK;


///
/// Current working directory.
typedef struct
{
	unsigned long	startClus;		 ///< Start cluster of current dir data.
	BOOL			bIsRoot;		 ///< Root dir. flag of current directory
	st_FATDISK *	pDisk;			 ///< disk global structure pointer
#ifdef _RECORD_CURWORKDIR_PATH
	char			path[FAT_MAXLFN];///< path name.
#endif	
} st_CURWORKDIR;

///
/// FAT file info.
typedef struct
{
	/* Info to assist file/dir operation. */
	unsigned long		fstLFNphySec;	///< First LFN entry physical sector offset.
	unsigned long		fstLFNclus;		///< First LFN cluster entry.
	unsigned long		fstLFNsecOffset;///< First LFN sector offset in current cluster.
	unsigned short		fstLFNwordOffset;///< First LFN word offset in current sector.

	unsigned short		numLFN;			///< Number of long file name entries.
	unsigned long		phySec;			///< Physical sector offset of the sname dir/file entry.
	unsigned short		wordOffset;		///< sname Dir/file entry offset in sector.

	/* Private file/dir info. */
	unsigned long		startClus;		///< Start cluster.
	unsigned long		size;			///< File size in bytes.
	char				sname[9];		///< Null terminated short file name.
	char				ext[4];			///< Null terminated file extension.
	unsigned short      attr;			///< File attribute.
	unsigned short		lname[FAT_MAXLFN]; ///< unicode long file name.
} st_FATFILEINFO;

///
/// FAT dir/file entry structure. 
typedef struct 
{
	unsigned long	startClus;	///< Start cluster.
	unsigned long	size;		///< File size in bytes.
	unsigned short	attr;		///< File attribute.
	unsigned short	numLFN;		///< Number of LFN entry.
	ENT_TYPE		ent;		///< Entry type.
	char *			sname;		///< Null terminated short file name.
	char *			ext;		///< Null terminated file extension.
	unsigned short	lname[13]; 	///< LFN entry. 
} st_FATDIRENT;

///
/// FAT dir/file entry search control structure. 
typedef struct 
{	
	unsigned long	curClus;	///< Current active cluster.
	unsigned long	phySec;		///< Corresponding physical sector of current cluster.
	unsigned short	secOffset;	///< Sector offset in current cluster. 
	unsigned short	wordOffset;	///< Start word offset in current sector.
	unsigned short	curEnt;		///< Current active entry number.
	st_FATDISK	*	pDisk;		///< Associated disk structure.
} st_FATDIRSEARCH;

#define MAX_CONCURRENT_FIND 	2
/// 
/// FAT find operation control structure.
typedef struct 
{
	st_FATDIRSEARCH	*	_pCtl;	///< Search control structure pointer.
	st_FATDIRENT *		_pEnt;	///< Dir entry structure pointer.
} st_FATFIND;

///
/// File structure defintion. 
typedef struct {

	FOPEN_MODE			mode;		///< File open mode. 
	st_FATDISK     *	pDisk;		///< Disk control data pointer.
	unsigned long		size;		///< Active file size in words, might not been flushed to disk yet. 
	unsigned long		flushedSize;///< Size after flushing to disk.
	unsigned long		ptr;		///< Active file position pointer in words.
		
	unsigned long		startClus;	///< the start cluster.
	unsigned long		curClus;	///< Current active cluster.
	unsigned long		preBroknClus;///< Start point of contiguous clusters.
	unsigned long		nxtBroknClus;///< End point of contiguous clusters.
	unsigned long 		startUpdtClus;///< Start cluster of second copy FAT that is flush pending.
	unsigned long		curPhySec;	///< Current active physical sector.
	unsigned short		curSecOffsetInClus;///< Current sector offset.
	unsigned short		curWordOffsetInSec;///< Current word offset.

	unsigned long		dirEntphySec;///< Physical sector offset of the sname dir/file entry.
	unsigned short		dirEntwordOffset;///< sname Dir/file entry word offset in sector.
	unsigned short		flag;		///< Various file status flags.
			
	unsigned long		centClus;	///< Central clus between proBroknClus and nxtBroknClus.
	unsigned long		nxtPreBroknClus;///< Start of next contiguous cluster block.
	unsigned short		preAllocatedClusNum;///< number of preallocated contiguous clusters
	
/*
 *  -- example --
									(centClus)
      startClus     preBrokenClus    curClus  nxtBroknClus  nxtPreBroknClus
         |              |              |           |          |
         V              V              V           V          V
  --------------------------------------------------------------------------------------------------
  |...  |4 |5 |6 |...  |11|12|13|14|15|16|17|18|19|20|...    |41|42| cluNum of reserved clusters...
  --------------------------------------------------------------------------------------------------
                ^       ^                           ^         ^
                |       |                           |         |
               cluster broken here             cluster broken here
*/
	unsigned short		hdlID;
} File;
// File flags definition.
#define FILE_DISK_FULL					0x0001
#define FILE_FLUSH_BROKNCLUS_PENDING	0x0002
#define FILE_CLUS_PREALLOCATED			0x0004
#define FILE_FAT_FLUSH_PENDING			0x0008
#define FILE_OBJ_ALLOCATED				0x8000

#define MAX_CONCURRENT_WORKDIR 3
typedef struct 
{
	TSK_Handle 		task;
	st_CURWORKDIR * pDir;
} st_WORKDIRREG;


/*-- GLOBAL DATA OBJECT REFERENCE -------------------------------------------*/
extern st_FATDISK	DiskC;
extern st_FATDISK	DiskD;
extern LCK_Obj		LCK_fatnand;
extern LCK_Obj		LCK_fathdd;
extern LCK_Obj		LCK_fatnand2;
extern LCK_Obj		LCK_fathdd2;

extern const char	strDISKD[];
extern const char	strDISKC[];
extern const char	strDOT[];
extern const char	strDOTDOT[];

extern st_FATFIND 		FATfindObj[];
extern st_FATDIRENT 	FATentryObj[];
extern st_FATDIRSEARCH 	FATcontrolObj[];

extern st_CURWORKDIR sysWORKDIR[];
extern st_WORKDIRREG workdirREG[];

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/
BOOL 				FAT_format(DISK_ID, FAT_FORMAT_TYPE, unsigned long);
FAT_MOUNT_MSG 		FAT_mountDisk(DISK_ID);
#if 1
#define 			FAT_unmountDisk(disk) FAT__unmountDisk(disk)
#else
BOOL 				FAT_unmountDisk(DISK_ID);
#endif
void 				FAT_releaseCurWorkDir(TSK_Handle);

#define				FAT_findClose(hdl) FAT__findClose(hdl)
long 				FAT_findFirst(const char *, st_FATFILEINFO *);
#define				FAT_findNext(hdl, pInfo) FAT__findNext(hdl, pInfo)
BOOL 				FAT_finsert(File *,unsigned long,const unsigned short *,unsigned short,unsigned long);
				 
BOOL 				FAT_attr(const char *, unsigned short);
File * 				FAT_bfopen(const char *, FOPEN_MODE, File *);
BOOL 				FAT_cd(const char *);
BOOL 				FAT_delete(const char *);
BOOL				FAT_flushDisk(DISK_ID);
BOOL 				FAT_mkdir(const char *);
BOOL 				FAT_rmdir(const char *);
#define 			FAT_fflush(f)	FAT__fflush(f)
File * 				FAT_fopen(const char *, FOPEN_MODE);
BOOL 				FAT_fclose(File *);
BOOL 				FAT_fseek(File *, long, SEEK_MODE);
short 				FAT_fread(File *, unsigned short *, short);
short 				FAT_fwrite(File *, unsigned short *, short);
BOOL 				FAT_copyFile(const char *, const char *, USHORT *, USHORT);
BOOL				FAT_copyDir(const char *, const char *, USHORT *, USHORT);

ULONG				FAT_freeSpace(DISK_ID);
ULONG 				FAT_totalSpace(DISK_ID);

BOOL				FAT_frevive(const char *);

unsigned long 		FAT__calcPhySecOfClus(unsigned long, st_FATDISK *);
BOOL				FAT__cd(const char *, st_CURWORKDIR *);
BOOL 				FAT__chg2PathDir(const char *, char **, st_CURWORKDIR *);
void 				FAT__clearWorkDirReg(void);
unsigned long 		FAT__clusEntry(unsigned long, st_FATDISK *);
BOOL 				FAT__createFile(const char *,unsigned short,unsigned long *,unsigned short *,st_CURWORKDIR *);
BOOL 				FAT__delete(st_FATFILEINFO *, st_CURWORKDIR *);
void 				FAT__findClose(long);
long 				FAT__findFirst(const char *, st_FATFILEINFO *, st_CURWORKDIR *);
BOOL 				FAT__findNext(long, st_FATFILEINFO *);
unsigned short 		FAT__findNxtAvlblClus(unsigned long *,unsigned short,st_FATDISK *);
unsigned short 		FAT__findNxtOcupdClus( unsigned long, st_FATDISK *);
BOOL 				FAT__flush(st_FATDISK *);
File * 				FAT__fopen(const char * pName, FOPEN_MODE eMode, st_CURWORKDIR *);
File * 				FAT__bfopen(const char * pName, FOPEN_MODE eMode, File *, st_CURWORKDIR *);
BOOL 				FAT__fflush(File *);
unsigned long		FAT__freeClusNum(DISK_ID);
BOOL 				FAT__fseek(File *, long, SEEK_MODE);
st_CURWORKDIR * 	FAT__getCurWorkDir(void);
void 				FAT__getFinfo(st_FATFILEINFO *, st_FATDIRSEARCH *, st_FATDIRENT *);
void 				FAT__getFrstDirEnt(st_FATDIRSEARCH *,st_FATDIRENT *,st_CURWORKDIR *);
BOOL 				FAT__getNxtDirEnt(st_FATDIRSEARCH *,st_FATDIRENT *);
void 				FAT__intprtDirEnt(const unsigned short *, st_FATDIRENT *, st_FATDISK *);
BOOL 				FAT__isSnameChar(char);
BOOL 				FAT__mkdir(const char *, st_CURWORKDIR *);
void 				FAT__pathAppend(char *, const char *);
BOOL				FAT__readWord(unsigned long,unsigned short,unsigned short*,unsigned short,BOOL,st_FATDISK *);
BOOL				FAT__readFatWord(unsigned long,unsigned short,unsigned short*,unsigned short,BOOL,st_FATDISK *);
BOOL 				FAT__releaseClus(unsigned long, st_FATDISK *);
int 				FAT__strcmp(const char *, const char *);
void 				FAT__pathTruncate(char *);
BOOL				FAT__unmountDisk(DISK_ID);
BOOL 				FAT__updateCopyOfFAT(	unsigned long,unsigned long,unsigned short,unsigned short, st_FATDISK *);
BOOL 				FAT__updateSecondCopyOfFAT(unsigned long, st_FATDISK *);
BOOL 				FAT__updateFAT(	unsigned long,unsigned long,unsigned short,st_FATDISK *);
BOOL				FAT__writeWord(unsigned long,unsigned short,unsigned short*,unsigned short,st_FATDISK *);
//BOOL				FAT__writeFatWord(unsigned long,unsigned short,unsigned short*,unsigned short,st_FATDISK *);

void 				FAT_hdlInit(void);
USHORT				FAT__getHdlID(void);
BOOL				FAT__isHdlValid(File *);
void				FAT__releaseHdlID(File *);

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* FAT__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
