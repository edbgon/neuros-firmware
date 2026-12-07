/******************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2002 Digital Innovations Inc, All rights reserved.

    Digital Innovations, INC.
    7250 N. Cicero Avenue, Suite 100, 
    Lincolnwood, IL 60712 U.S.A.
-------------------------------------------------------------------------------
REVISIONS:



         2002/11/13     Sherine Zaky Johnson
						Changed CRC notations to CKSUM
*******************************************************************************/
#if !defined(ReadCMDFile_Inc)
#define ReadCMDFile_Inc

#include <io.h>
#include <stdio.h>

#define FILENAMELEN		128
#define DESCRIPTIONLEN	32
#define FILE_BUF_LEN_SMALL	32768
#define FILE_BUF_LEN_LARGE	2^17

typedef struct boot_table_entry
{
	unsigned long Location;
	unsigned long Length;
	unsigned long CRC;
	char *Description;
} BOOT_TABLE_ENTRY;


typedef struct control_struct
{
	char MFGTestFilename[FILENAMELEN];
	char BootFilename[FILENAMELEN];
	char AppFilename[FILENAMELEN];
	char MAPFilename[FILENAMELEN];
	char OutFilename[FILENAMELEN];

	FILE *outfile;
	FILE *appfile;
	FILE *mfgfile;
	FILE *bootfile;
	FILE *mapfile;

	char outfilebuf[FILE_BUF_LEN_LARGE];
	char appfilebuf[FILE_BUF_LEN_LARGE];
	char mfgfilebuf[FILE_BUF_LEN_LARGE];
	char bootfilebuf[FILE_BUF_LEN_SMALL];
	char mapfilebuf[FILE_BUF_LEN_SMALL];

	BOOT_TABLE_ENTRY MFGTestEntry;
	BOOT_TABLE_ENTRY AppEntry;
	BOOT_TABLE_ENTRY BootEntry;
	BOOT_TABLE_ENTRY DataEntry;
	char MFGTestDesc[DESCRIPTIONLEN];
	char AppDesc[DESCRIPTIONLEN];
	char BootDesc[DESCRIPTIONLEN];
	char DataDesc[DESCRIPTIONLEN];

	unsigned long BootAddress;
	unsigned long DataAddress;
	unsigned int  LastPage;
	unsigned long LastReadAddress;
	unsigned long LastBootAddress;

	unsigned long BootLength;
	unsigned long AppLength;
	unsigned long MFGLength;
	unsigned long DataLength;

	unsigned int BootCKSUM;
	unsigned int AppCKSUM;
	unsigned int MFGCKSUM;
	unsigned int DataCKSUM;
	unsigned int TableCKSUM;
	unsigned int *pCKSUM;


	unsigned long Boot1Add;
	unsigned long Boot2Add;
	unsigned long MFGAdd;
	unsigned long AppAdd;

} CONTROL_STRUCT;


int ReadCMDFile(CONTROL_STRUCT *, char *);
void convert_to_lower (char *);
void CopyString(char *, char *);


#endif
