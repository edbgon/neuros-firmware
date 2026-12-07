#include "stdafx.h"
#include "miscfunctions.h"
#include "readcmdfile.h"
#include <stdlib.h>
#include <dos.h>
#include <io.h>
#include <stdio.h>
#include <conio.h>
#include <time.h>

void GenerateHeader(char *pHeader, char *pOutput, char SurroundChar)
{
	int MaxLen = 0;
	int i;
	char *pStr, *pOut;

	pStr = pHeader;
	pOut = pOutput;
	*pOut = '\0';

	// Find maximum line length
	do
	{
		i = 0;
		while ((*pStr != '\n') & (*pStr++ != '\0')) i++;
		if (i>MaxLen)
		{
			MaxLen = i;
			i = 0;
		}
	} while ((*pStr-- != '\0') & (*pStr++ != '\0'));

	for (i = 0; i < (MaxLen+4); i++) *pOut++ = SurroundChar;
	*pOut++ = '\n';
	pStr = pHeader;
	do
	{
		*pOut++ = SurroundChar;
		*pOut++ = ' ';
		i = 0;

		while ((*pStr != '\n') & (*pStr != '\0'))
		{
			*pOut++ = *pStr++;
			i++;
		}
		for (i = (MaxLen - i); i >= 0; i--) *pOut++ = ' ';
		*pOut++ = SurroundChar;
		*pOut++ = '\n';

	} while (*++pStr != '\0');
	for (i = 0; i < (MaxLen+4); i++) *pOut++ = SurroundChar;
	*pOut++ = '\n';
	*pOut = '\0';

}

/* ASCII2HEX
 * This function takes a character * to ASCII represented HEX (one character per nybble).
 * It converts the number of Nybbles specified (up to 4),
 * and returns the number.
 *
 *
*/
long ASCII2HEX(char *pStr, int Nybbles)
{
	int i=0;
	long Result = 0;

	while ((*pStr != NULL) & (i < Nybbles) & (*pStr != '\n') & (*pStr != ' '))
	{
		// convert everything to lower case
		if ((*pStr >= 'A') && (*pStr <= 'F'))
			*pStr = *pStr | 0x20;
		Result = Result << 4;

		if ((*pStr >= 'a') && (*pStr <= 'f')) Result |= (*pStr - 'a' + 10);
		else Result |= (*pStr - '0');
		*pStr++;
		i++;
	}
	return(Result);
}

/* Converts a long value to 4 bytes */
void Long2Byte(int *pData, long InputData)
{
	int i;
	unsigned long Data;
	int *pOutput;

	Data = InputData;
	pOutput = pData;
	
	for (i = 0; i < 4; i++)
	{
		*pOutput++ = (Data>>24)& 0xff;
		Data = Data << 8;
	}
}


/* HEX2ASCII
 * Converts Num into an ascii number.  If Nybbles is
 * non-zero, then all leading zeroes are surpressed.
 * If specified, at least that many characters will
 * be generated
 *
*/
char *HEX2ASCII(char *pStr, long Num, int Nybbles)
{
	int i;
	int Nybble;
	char ch;
	char *pString;
	char NonZero = 0;

	pString = pStr;

	if (Nybbles != 0) for (i = 0; i < (8-Nybbles); i++) Num = Num << 4;

	for (i = 0; i < Nybbles; i++)
	{
		Nybble = (Num & 0xf0000000) >> 28;
		Num = Num << 4;
		if ((Nybble >= 0) & (Nybble <= 9)) ch = Nybble + '0';
		else ch = Nybble + 'A' - 10;
		if ((Nybbles != 0) & (NonZero == 0)) *pStr++ = ch;
		else NonZero = 1;
	}
	*pStr++ = '\0';
	return(pString);
}



void CloseFiles(CONTROL_STRUCT *pControlStruct)
{
	fflush(pControlStruct->appfile);
	fflush(pControlStruct->bootfile);
	fflush(pControlStruct->mapfile);
	fflush(pControlStruct->outfile);
	fflush(pControlStruct->mfgfile);



	fclose(pControlStruct->appfile);
	fclose(pControlStruct->bootfile);
	fclose(pControlStruct->mapfile);
	fclose(pControlStruct->outfile);
	fclose(pControlStruct->mfgfile);


}


int OpenFiles(CONTROL_STRUCT *pControlStruct)
{


	if (NULL == (pControlStruct->outfile = fopen (pControlStruct->OutFilename, "wtc+")))
	{
		printf ("Failed to open Out file: %s\n", pControlStruct->OutFilename);
		return(-1);
	}
		
	if (NULL == (pControlStruct->mapfile = fopen (pControlStruct->MAPFilename, "wtc+")))
	{
		printf ("Failed to open Map file: %s\n", pControlStruct->MAPFilename);
		return(-1);
	}

	
	if (NULL == (pControlStruct->appfile = fopen (pControlStruct->AppFilename, "rt")))
	{
		printf ("Failed to open App file: %s\n", pControlStruct->AppFilename);
		return(-1);
	}

	if (NULL == (pControlStruct->mfgfile = fopen (pControlStruct->MFGTestFilename, "rt")))
	{
		printf ("Failed to open MFG file: %s\n", pControlStruct->MFGTestFilename);
		return(-1);
	}


	if (NULL == (pControlStruct->bootfile = fopen (pControlStruct->BootFilename, "rt")))
	{
		printf ("Failed to open BOOT file: %s\n", pControlStruct->BootFilename);
		return(-1);
	}

	if (0 != (setvbuf (pControlStruct->outfile, &pControlStruct->outfilebuf[0], _IOFBF, FILE_BUF_LEN_LARGE)))
	{
		printf ("Failed to buffer file: %s\n", pControlStruct->OutFilename);
		return(-1);
	}

	if (0 != (setvbuf (pControlStruct->mapfile, &pControlStruct->mapfilebuf[0], _IOFBF, FILE_BUF_LEN_SMALL)))
	{
		printf ("Failed to buffer file: %s\n", pControlStruct->MAPFilename);
		return(-1);
	}

	if (0 != (setvbuf (pControlStruct->appfile, &pControlStruct->appfilebuf[0], _IOFBF, FILE_BUF_LEN_LARGE)))
	{
		printf ("Failed to buffer file: %s\n", pControlStruct->AppFilename);
		return(-1);
	}

	if (0 != (setvbuf (pControlStruct->mfgfile, &pControlStruct->mfgfilebuf[0], _IOFBF, FILE_BUF_LEN_LARGE)))
	{
		printf ("Failed to buffer file: %s\n", pControlStruct->MFGTestFilename);
		return(-1);
	}

	if (0 != (setvbuf (pControlStruct->bootfile, &pControlStruct->bootfilebuf[0], _IOFBF, FILE_BUF_LEN_SMALL)))
	{
		printf ("Failed to buffer file: %s\n", pControlStruct->BootFilename);
		return(-1);
	}

	return(0);
}
