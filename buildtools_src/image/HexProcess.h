/******************************************************************************
   Copyright (c) 2002 Digital Innovations Inc, All rights reserved.

    Digital Innovations, INC.
    7250 N. Cicero Avenue, Suite 100, 
    Lincolnwood, IL 60712 U.S.A.
-------------------------------------------------------------------------------
REVISIONS:



        2002/10/29		Sherine Zaky Johnson
						Modified name HEXLineChkSum from HESLineCRC

*******************************************************************************/

#if !defined(HexProcess_Inc)
#define HexProcess_Inc

#define MAX_DATA_LEN		48
#define MAX_LINE_LEN		128
#define MAX_SECTIONS		512	/* bobris: was 64; the image now has more (overflowed the stack) */
#define BOOT_TABLE_HEADER	0x10aa

enum
{
	WAIT_FOR_END = 0,
	GET_LENGTH,
	GET_MSWORD,
	GET_LSWORD,
	NEXT_SECTION,
	NO_MORE_SECTIONS
};

enum
{
	PROCESS_APP = 0,
	PROCESS_BOOT,
	PROCESS_MFG,
	PROCESS_DATA
};


typedef struct intel_line
{
	int Length;
	int Address;
	int Type;
	int Checksum;
	int *pData;
} INTEL_LINE;



/* This structure contains information about individual structures that are found
 * in a particular boot table
 */
typedef struct section_struct
{
	unsigned long LoadAddress;
	unsigned long RunAddress;
	unsigned int  Length;

} SECTION_STRUCT;


int HEXProcess( CONTROL_STRUCT *, int);
int DecodeHEXLine( INTEL_LINE *, FILE *);
char *EncodeHEXLine( CONTROL_STRUCT *, INTEL_LINE *, char *);
void HEXLineChkSum( INTEL_LINE *pLine);
void WriteHEXLine( CONTROL_STRUCT *pControlStruct, INTEL_LINE *pLine);
int HEXOutputEOF(CONTROL_STRUCT *pControlStruct);
void BootHeader( CONTROL_STRUCT *pControlStruct, int Address);
int BootTableEntryOut( CONTROL_STRUCT *pControlStruct, int LineAdd, unsigned long Address, unsigned long Length, char *Desc, unsigned int CRC);
void WriteBootTableEnd( CONTROL_STRUCT *pControlStruct);
void ExtractSectionHeader ( int *pData, SECTION_STRUCT *pSectionStruct );
unsigned long Logical2Physical( unsigned long Logical );

#endif
