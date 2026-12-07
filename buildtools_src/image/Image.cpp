/******************************************************************************
   Copyright (c) 2002 Digital Innovations Inc, All rights reserved.

    Digital Innovations, INC.
    7250 N. Cicero Avenue, Suite 100, 
    Lincolnwood, IL 60712 U.S.A.
-------------------------------------------------------------------------------
REVISIONS:



        2002/11/24		Sherine Zaky Johnson
						Cleared bootchecksum and length for second bootloader loading into woid_flash.hex file
						v2.0
*******************************************************************************/


#include "stdafx.h"
// Merges three HEX files into one HEX file for re-flashing the WOID device.

#include <string.h>

#include <stdlib.h>
#include <dos.h>
#include <io.h>
#include <stdio.h>
#include <conio.h>
#include <time.h>

#include "readcmdfile.h"
#include "image.h"
#include "miscfunctions.h"
#include "hexprocess.h"
#include "calcChecksum.h"



const char MAPHeader[] = "\
image.exe\n\
Version 2.1, 01/15/03\n\
Digital Innovations, DMG\n\
T. Johnson\n";


const char Header[] =  "\
image.exe\n\
Version 2.1, 01/15/03\n\
Digital Innovations, DMG\n\
T. Johnson\n\
This program is designed to take three HEX files, one each for\n\
manufacturing test, boot loader and the main application, and\n\
merge them into on image file for use within the WOID player.\n\
Command File Arguments\n\
   % Comment: Inserts a comment\n\
  -o name: specifies MAP filename\n\
  -O name: specifies output filename\n\
  -b name: specifies boot loader filename\n\
  -B comment: specifies boot loader description\n\
  -m name: specifies manufacturing test code filename\n\
  -M comment: specifies comment for manufacturing test code\n\
  -a name: specifies filename for application\n\
  -A comment: specifies comment for applicaiton\n\
  -s addr: start address of boot tables\n\
  -S addr: start address of data\n";


int ArgCheck(int);


main (int argc, char **argv)
{
	CONTROL_STRUCT ControlStruct;
	char cmdfilename[LINE_BUF_LEN/4];
	char LineBuffer[LINE_BUF_LEN];


	char stamp_str[LINE_BUF_LEN/4];




	// Get time and create time stamp
	_strdate(stamp_str);
	strcat (stamp_str, "-\0");	/* add dash between date and time */
	_strtime(stamp_str + 9);	/* put time stamp after date & dash */
	stamp_str[14] = '\n';	/* get rid of seconds information */
	stamp_str[15] = '\0';	/* get rid of seconds information */

	if (ArgCheck(argc)) exit (1);
	sprintf (cmdfilename, "%s", argv [1]);

	if (ReadCMDFile(&ControlStruct, &cmdfilename[0])) exit (2);



	if (OpenFiles(&ControlStruct)) exit(2);

	WriteMapfileHeader(&ControlStruct, &stamp_str[0]);

	ControlStruct.LastPage = 0x0;		// this is the last address written to the output file
	ControlStruct.LastReadAddress = 0x0;			// last address read from a HEX file.
	ControlStruct.LastBootAddress = ControlStruct.BootAddress;		// initialize boot address

	ControlStruct.BootLength = 0;
	ControlStruct.DataLength = 0;
	ControlStruct.AppLength = 0;
	ControlStruct.MFGLength = 0;

	ControlStruct.BootCKSUM = 0;
	ControlStruct.AppCKSUM = 0;
	ControlStruct.MFGCKSUM = 0;
	ControlStruct.DataCKSUM = 0;

	printf("-------- Processing First Copy of Bootloader --------\n");
	fprintf(ControlStruct.mapfile, "-------- Processing First Copy of Bootloader --------\n");
	fprintf(ControlStruct.mapfile, " First copy bootloader begins at: 0x%s\n", HEX2ASCII(&LineBuffer[0], ControlStruct.Boot1Add = ControlStruct.LastBootAddress, 8));
	if (HEXProcess(&ControlStruct, PROCESS_BOOT)) exit (3);
	fprintf(ControlStruct.mapfile, "    First copy bootloader length: 0x%s\n", HEX2ASCII(&LineBuffer[0], ControlStruct.BootLength, 8));
	ConvertChecksum(&ControlStruct.BootCKSUM);      /* sszj 11/19/02 */
	fprintf(ControlStruct.mapfile, "                  First copy CKSUM: 0x%s\n", HEX2ASCII(&LineBuffer[0], ControlStruct.BootCKSUM, 4));
	fprintf(ControlStruct.mapfile, "-----------------------------------------------------\n");

	fprintf(ControlStruct.mapfile, "-------- Processing Manufacturing Test Code --------\n");
	printf("-------- Processing Manufacturing Test Code --------\n");
	fprintf(ControlStruct.mapfile, "    Manufacturing Test begins at: 0x%s\n", HEX2ASCII(&LineBuffer[0], ControlStruct.MFGAdd = ControlStruct.LastBootAddress, 8));
	if (HEXProcess(&ControlStruct, PROCESS_MFG)) exit (3);
	fprintf(ControlStruct.mapfile, "       Manufacturing Test length: 0x%s\n", HEX2ASCII(&LineBuffer[0], ControlStruct.MFGLength, 8));
	ConvertChecksum(&ControlStruct.MFGCKSUM);      /* sszj 11/19/02 */
	fprintf(ControlStruct.mapfile, "          Manufacturing Test CKSUM: 0x%s\n", HEX2ASCII(&LineBuffer[0], ControlStruct.MFGCKSUM, 4));
	fprintf(ControlStruct.mapfile, "-----------------------------------------------------\n");

	fprintf(ControlStruct.mapfile, "-------- Processing Application --------\n");
	printf("-------- Processing Application --------\n");
	fprintf(ControlStruct.mapfile, "           Application begins at: 0x%s\n", HEX2ASCII(&LineBuffer[0], ControlStruct.AppAdd = ControlStruct.LastBootAddress, 8));
	if (HEXProcess(&ControlStruct, PROCESS_APP)) exit (3);
	fprintf(ControlStruct.mapfile, "              Application length: 0x%s\n", HEX2ASCII(&LineBuffer[0], ControlStruct.AppLength, 8));
	ConvertChecksum(&ControlStruct.AppCKSUM);      /* sszj 11/19/02 */
	fprintf(ControlStruct.mapfile, "                 Application CKSUM: 0x%s\n", HEX2ASCII(&LineBuffer[0], ControlStruct.AppCKSUM, 4));
	fprintf(ControlStruct.mapfile, "-----------------------------------------------------\n");

	
	
	
	ControlStruct.BootLength = 0;				/* Re-initializing these for the second copy to start anew ---sszj 11/24/02 */
	ControlStruct.BootCKSUM = 0;				/* Re-initializing these for the second copy to start anew ---sszj 11/24/02 */

	fprintf(ControlStruct.mapfile, "-------- Processing Second Copy of Bootloader --------\n");
	printf("-------- Processing Second Copy of Bootloader --------\n");
	fprintf(ControlStruct.mapfile, "Second copy bootloader begins at: 0x%s\n", HEX2ASCII(&LineBuffer[0], ControlStruct.Boot2Add = ControlStruct.LastBootAddress, 8));
	if (HEXProcess(&ControlStruct, PROCESS_BOOT)) exit (3);
	fprintf(ControlStruct.mapfile, "                 Second copy CKSUM: 0x%s\n", HEX2ASCII(&LineBuffer[0], ControlStruct.BootCKSUM, 4));
	ConvertChecksum(&ControlStruct.BootCKSUM);      /* sszj 11/19/02 */
	fprintf(ControlStruct.mapfile, "-----------------------------------------------------\n");

	WriteBootTableEnd(&ControlStruct);
	fprintf(ControlStruct.mapfile, "                    End of table: 0x%s\n", HEX2ASCII(&LineBuffer[0], ControlStruct.LastBootAddress, 8));

	fprintf(ControlStruct.mapfile, "-------- Processing Application Data --------\n");
	printf("-------- Processing Application Data --------\n");
	fprintf(ControlStruct.mapfile, "      Application data begins at: 0x%s\n", HEX2ASCII(&LineBuffer[0], ControlStruct.DataAddress, 8));
	if (HEXProcess(&ControlStruct, PROCESS_DATA)) exit (3);
	fprintf(ControlStruct.mapfile, "         Application data length: 0x%s\n", HEX2ASCII(&LineBuffer[0], ControlStruct.DataLength, 8));
	ConvertChecksum(&ControlStruct.DataCKSUM);      /* sszj 11/19/02 */
	fprintf(ControlStruct.mapfile, "				        Data CRC: 0x%s\n", HEX2ASCII(&LineBuffer[0], ControlStruct.DataCKSUM, 4));
	fprintf(ControlStruct.mapfile, "-----------------------------------------------------\n");


	BootHeader(&ControlStruct, FIRST_PARAMETER_BLOCK);		// output the bootloader headers in the parameter blocks.
	BootHeader(&ControlStruct, SECOND_PARAMETER_BLOCK);		// output the bootloader headers in the parameter blocks.

	if (HEXOutputEOF(&ControlStruct)) exit (3);

	CloseFiles(&ControlStruct);

	exit (0);
	return (0);
}


int ArgCheck(int argc)
{
	char *pHeaderBuffer;
	if (argc < 2)
	{
		pHeaderBuffer = (char *)malloc(LINE_BUF_LEN*10);
		GenerateHeader((char *)&Header[0], pHeaderBuffer, '*');
		printf ("%s\n", pHeaderBuffer);
		free(pHeaderBuffer);
		return (-1);
	}
	else return(0);

}

void WriteMapfileHeader( CONTROL_STRUCT *pControlStruct, char *pTime )
{
	char *pStr;
	char *pStr2;
	char *pStr3;
	pStr = (char *)malloc(LINE_BUF_LEN*10);
	pStr2 = (char *)malloc(LINE_BUF_LEN*10);
	pStr3 = (char *)malloc(LINE_BUF_LEN/4);
	*pStr = '\0';
	strcat(pStr, &MAPHeader[0]);
	strcat(pStr, pTime);
	GenerateHeader((char *)pStr, pStr2, '*');
	fprintf (pControlStruct->mapfile, "%s", pStr2);

	printf("   Map File: %s\n", pControlStruct->MAPFilename);
	printf("   MFG File: %s\n", pControlStruct->MFGTestFilename);
	printf("Output File: %s\n", pControlStruct->OutFilename);
	printf("  Boot File: %s\n", pControlStruct->BootFilename);
	printf("   App File: %s\n", pControlStruct->AppFilename);
	printf("  Table Loc: 0x%s\n", HEX2ASCII(pStr3, pControlStruct->BootAddress, 8));
	printf("   Data Loc: 0x%s\n", HEX2ASCII(pStr3, pControlStruct->DataAddress , 8));


	fprintf(pControlStruct->mapfile, "   Map File: %s\n", pControlStruct->MAPFilename);
	fprintf(pControlStruct->mapfile, "   MFG File: %s\n", pControlStruct->MFGTestFilename);
	fprintf(pControlStruct->mapfile, "Output File: %s\n", pControlStruct->OutFilename);
	fprintf(pControlStruct->mapfile, "  Boot File: %s\n", pControlStruct->BootFilename);
	fprintf(pControlStruct->mapfile, "   App File: %s\n", pControlStruct->AppFilename);
	fprintf(pControlStruct->mapfile, "  Table Loc: 0x%s\n", HEX2ASCII(pStr3, pControlStruct->BootAddress, 8));
	fprintf(pControlStruct->mapfile, "   Data Loc: 0x%s\n", HEX2ASCII(pStr3, pControlStruct->DataAddress , 8));


	free(pStr);
	free(pStr2);
	free(pStr3);
};


