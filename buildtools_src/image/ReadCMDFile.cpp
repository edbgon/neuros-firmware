#include "stdafx.h"
// This function will open and read the specified command file and process
// the information.  It takes a file point, pointer to a filename and
// a pointer to the configuration structure.

#include <string.h>

#include <stdlib.h>
#include <dos.h>
#include <io.h>
#include <stdio.h>
#include <conio.h>
#include <time.h>

#include "ReadCMDFile.h"
#include "Image.h"
#include "miscfunctions.h"

int ReadCMDFile(CONTROL_STRUCT *ControlStruct, char *cmdfilename)
{
	FILE *cmdfile;
	char cmdfilebuf[FILE_BUF_LEN_SMALL];
	char line[LINE_BUF_LEN];
	char *pString;
	int i;


	//* Structure Initialization

	ControlStruct->MFGTestFilename[0] = '\0';
	ControlStruct->BootFilename[0] = '\0';
	ControlStruct->AppFilename[0] = '\0';
	ControlStruct->MAPFilename[0] = '\0';
	ControlStruct->OutFilename[0] = '\0';
	ControlStruct->MFGTestDesc[0] = '\0';
	ControlStruct->AppDesc[0] = '\0';
	ControlStruct->BootDesc[0] = '\0';
	ControlStruct->DataDesc[0] = '\0';

	ControlStruct->MFGTestEntry.Location = 0;
	ControlStruct->MFGTestEntry.Length = 0;
	ControlStruct->MFGTestEntry.CRC = 0;
	ControlStruct->MFGTestEntry.Description = &ControlStruct->MFGTestDesc[0];

	ControlStruct->AppEntry.Location = 0;
	ControlStruct->AppEntry.Length = 0;
	ControlStruct->AppEntry.CRC = 0;
	ControlStruct->AppEntry.Description = &ControlStruct->AppDesc[0];

	ControlStruct->DataEntry.Location = 0;
	ControlStruct->DataEntry.Length = 0;
	ControlStruct->DataEntry.CRC = 0;
	ControlStruct->DataEntry.Description = &ControlStruct->DataDesc[0];

	ControlStruct->BootEntry.Location = 0;
	ControlStruct->BootEntry.Length = 0;
	ControlStruct->BootEntry.CRC = 0;
	ControlStruct->BootEntry.Description = &ControlStruct->BootDesc[0];

	ControlStruct->BootAddress = 0;	// beginning address of where the boot tables will go
	ControlStruct->DataAddress = 0; // beginning address of where the data tables will go.

	convert_to_lower (cmdfilename);

	printf("Opening CMD File: %s\n", cmdfilename);

	if (NULL == (cmdfile = fopen (cmdfilename, "rt")))
	{
		printf ("Failed to open CMD File: %s\n", cmdfilename);
		return(-1);
	}
		

	if (0 != (i = setvbuf (cmdfile, cmdfilebuf, _IOFBF, FILE_BUF_LEN_SMALL)))
	{
		printf ("Failed to buffer CMD file: %s\n",
			cmdfilename);
		return(-1);
	}

	while (!feof(cmdfile))
	{
		do		// skip past comments
		{
			fgets(line, LINE_BUF_LEN, cmdfile);		// read in a line
		} while ((line[0] != '-') & (!feof(cmdfile)));

		pString = NULL;
		switch (line[1])
		{
			case 'o':
				CopyString(&line[3],&ControlStruct->MAPFilename[0]);
				break;
			case 'O':
				CopyString(&line[3], &ControlStruct->OutFilename[0]);
				break;
			case 'b':
				CopyString(&line[3], &ControlStruct->BootFilename[0]);
				break;

			case 'B':
				CopyString(&line[3], &ControlStruct->BootDesc[0]);
				break;

			case 'm':
				CopyString(&line[3], &ControlStruct->MFGTestFilename[0]);
				break;

			case 'M':
				CopyString(&line[3], &ControlStruct->MFGTestDesc[0]);
				break;

			case 'a':
				CopyString(&line[3], &ControlStruct->AppFilename[0]);
				break;
			case 'A':
				CopyString(&line[3], &ControlStruct->AppDesc[0]);
				break;

			// convert the address of the beginning of the boot table
			case 's':
				ControlStruct->BootAddress = ASCII2HEX(&line[3], 8);
				break;

			// convert the address of the beginning of the data
			case 'S':
				ControlStruct->DataAddress = ASCII2HEX(&line[3], 8);
				break;

			default:
				break;
		}

		
	}

	fclose (cmdfile);
	return (0);
}



/* 888888888888888888888888888888888888888888888888888888 */
/* 88 Converts all character in a string to lower case 88 */
/* 888888888888888888888888888888888888888888888888888888 */
void convert_to_lower (char *str_ptr)
	{
	while (*str_ptr != NULL)
		{
		str_ptr++;
		if ((*str_ptr >= 0x41) && (*str_ptr <= 0x5a))
			*str_ptr = *str_ptr | 0x20;
		}
	}

/* 888888888888888888888888888888888888888888888888888888 */
/* 88 Copies a string up to \n or \0                   88 */
/* 888888888888888888888888888888888888888888888888888888 */
void CopyString(char *pSrc, char *pDest)
{
	char *pStr2;
	pStr2 = pDest;
	if (pSrc != NULL)
	{
		do
		{
			*pDest++ = *pSrc;

		} while ((*pSrc != '\0') & (*pSrc++ != '\n'));
		*--pDest = '\0';
		*pDest++ = '\0';
		convert_to_lower (pStr2);
	}
}
