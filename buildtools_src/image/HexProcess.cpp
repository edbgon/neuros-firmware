/******************************************************************************
   Copyright (c) 2002 Digital Innovations Inc, All rights reserved.

    Digital Innovations, INC.
    7250 N. Cicero Avenue, Suite 100, 
    Lincolnwood, IL 60712 U.S.A.
-------------------------------------------------------------------------------
REVISIONS:



        2002/11/24		Sherine Zaky Johnson
						Converted app length into count of words instead of count of bytes

        2003/01/14		Sherine Zaky Johnson
						EncodeHEXLine-- checksum bug that include 0x04 type lines into checksum totals
*******************************************************************************/





#include "stdafx.h"
#include <stdlib.h>
#include <dos.h>
#include <io.h>
#include <stdio.h>
#include <conio.h>
#include <string.h>
#include "miscfunctions.h"
#include "readcmdfile.h"
#include "hexprocess.h"
#include "calcchecksum.h"
#include "image.h"

/* *************************************************************************
 *
 * int HEXProcess(CONTROL_STRUCT *pControlStruct);
 *
 * Processes a HEX file and places info to the output file.
 *
 *
 *
 *
 *
 *
 *
 *
 *************************************************************************
*/

int HEXProcess(CONTROL_STRUCT *pControlStruct, int Type)
{
	FILE *pFile;
	int TempData[2];
	BOOT_TABLE_ENTRY *pTableData;
	INTEL_LINE ReadLine, TempLine;
	int Exit = 0;
	int Ret = 0;
	unsigned long *pBytesWritten;
	int i;

	int ReadLineData[MAX_DATA_LEN];


	/* Section data variables for an input boot table */
	int SectionCount;			// number of sections in a boot table found
	int BootTableProcess;		// whether or not to process a boot table
	int BootTableFound;			// boot table found
	int BootTableHeader;		// first word of the boot table
	unsigned long BootBranch;	// address to branch to once boot table has been loaded
	SECTION_STRUCT Sections[MAX_SECTIONS];
	char LineBuffer[MAX_LINE_LEN];
	int SectionLengthCount;
	int GetSectionState;
	int WordsRemaining;
	unsigned long OldLastReadAddress;

	// Section processing
	SectionCount = 0;
	BootTableFound = 0;
	BootTableProcess = 1;		// if set to 1 and end of table has been found, it is set to -1


	pControlStruct->LastReadAddress = 0x0;
	BootBranch = 0x0;
	switch(Type)
	{
		case PROCESS_DATA:
			pFile = pControlStruct->appfile;
			pTableData = &pControlStruct->DataEntry;
			pBytesWritten = &pControlStruct->DataLength;
			pControlStruct->pCKSUM = &pControlStruct->DataCKSUM; 
			BootTableProcess = 0;		// no boot table processing in this mode
			break;
		case PROCESS_APP:
			pFile = pControlStruct->appfile;
			pTableData = &pControlStruct->AppEntry;
			pBytesWritten = &pControlStruct->AppLength;
			pControlStruct->pCKSUM = &pControlStruct->AppCKSUM;
			break;
		case PROCESS_BOOT:
			pFile = pControlStruct->bootfile;
			pTableData = &pControlStruct->BootEntry;
			pBytesWritten = &pControlStruct->BootLength;
			pControlStruct->pCKSUM = &pControlStruct->BootCKSUM;
			break;
		case PROCESS_MFG:
			pFile = pControlStruct->mfgfile;
			pTableData = &pControlStruct->MFGTestEntry;
			pBytesWritten = &pControlStruct->MFGLength;
			pControlStruct->pCKSUM = &pControlStruct->MFGCKSUM;
			break;
		default:
			return(-1);
			break;
	}
	fseek(pFile, 0L, SEEK_SET);		// point to beginning of file just in case it's processed more than once.


	while(!feof(pFile) && !Exit)		// for some reason we're experiencing an end of file
	{
		ReadLine.pData = &ReadLineData[0];
		if (!DecodeHEXLine( &ReadLine, pFile))		// read a line and decode.
		{

			switch(ReadLine.Type)
			{
					case 0x0:
						// update current read address for the line.
						pControlStruct->LastReadAddress = pControlStruct->LastReadAddress & 0xffff0000;
						pControlStruct->LastReadAddress |= ReadLine.Address;
		
						if (((pControlStruct->LastReadAddress >= pControlStruct->DataAddress) |
							(pControlStruct->LastReadAddress < pControlStruct->BootAddress )) &
							(Type == PROCESS_DATA))
						{
							// This line is a data line, part of the parameter table or the
							// boot block...convert address to physical address
							// if we get here and we're not in PROCESS_DATA mode, there's an error.
							
							OldLastReadAddress = pControlStruct->LastReadAddress;
							pControlStruct->LastReadAddress = Logical2Physical( pControlStruct->LastReadAddress );




							ReadLine.Address = pControlStruct->LastReadAddress & 0xffff;

#if 1			// 7/31/02, to add extended address record due to mix up with address translation
				// during processing of data
							if (!(OldLastReadAddress & 0xffff))
							{
								TempLine.Address = 0;
								TempLine.Length = 0x2;
								TempLine.pData = &TempData[0];
								TempLine.Type = 0x4;
								TempData[0] = (pControlStruct->LastReadAddress & 0xff000000)>>24;
								TempData[1] = (pControlStruct->LastReadAddress & 0x00ff0000)>>16;
								HEXLineChkSum( &TempLine );		// calculate checksum
								fprintf(pControlStruct->outfile, "%s", EncodeHEXLine(pControlStruct, &TempLine, &LineBuffer[0]));
								pControlStruct->LastPage = (pControlStruct->LastReadAddress & 0xffff0000)>>16;
							}
#endif
	
	
							
							WriteHEXLine( pControlStruct, &ReadLine);
							*pBytesWritten += ReadLine.Length;

							pControlStruct->LastReadAddress = OldLastReadAddress;

						}
						else if (((pControlStruct->LastReadAddress < pControlStruct->DataAddress) &
							(pControlStruct->LastReadAddress >= pControlStruct->BootAddress )) &
							(Type != PROCESS_DATA))

						{
							// This line is a boot table line...address translation required to fit within boot block
							if ((BootTableProcess == 1) & (!BootTableFound))
							{
							// look for header, get run address
								BootTableHeader = (ReadLineData[0] << 8) | ReadLineData[1];
								if (BootTableHeader != BOOT_TABLE_HEADER) fprintf(pControlStruct->mapfile, "Error: Not proper format.\n");
								else
								{
									BootTableFound = 1;
									BootBranch = (ReadLineData[6] << 24) | (ReadLineData[7] << 16) | (ReadLineData[8] << 8) | ReadLineData[9];

									// Extract Runtime address and length of the first section.
									ExtractSectionHeader ( &ReadLineData[10], &Sections[SectionCount] );
									// 8 includes 0x10aa, two words for register initialization,two words for branch
									// address, one word for section length and two words for sections runtime address
									Sections[SectionCount].LoadAddress = pControlStruct->LastBootAddress + 8;
									SectionLengthCount = Sections[SectionCount].Length + 8;
									GetSectionState = WAIT_FOR_END;
									if (++SectionCount >= MAX_SECTIONS) { printf("image: more than %d sections in a boot table\n", MAX_SECTIONS); exit(1); }

								}

							}
							pControlStruct->LastReadAddress = pControlStruct->LastBootAddress;
							ReadLine.Address = (pControlStruct->LastReadAddress & 0xffff);
							WriteHEXLine( pControlStruct, &ReadLine);
							pControlStruct->LastBootAddress += (ReadLine.Length/2);
							*pBytesWritten += (ReadLine.Length/2);			/* Divide by 2 to make into word length values --- sszj11/24/02 */
							if(*pBytesWritten >= 8240)
								*pBytesWritten = *pBytesWritten;
							WordsRemaining = ReadLine.Length/2;
							do
							{
								switch(GetSectionState)
								{
									case WAIT_FOR_END:
										SectionLengthCount -= (ReadLine.Length/2);
										if (SectionLengthCount < 0)
										{
											// now, at least the length is in this line and the
											// end of the section.
											WordsRemaining = -SectionLengthCount;
											GetSectionState++;
										}
										else if (SectionLengthCount == 0)
										{
											// line has just enough words to finish up the section
											// section begins on next line
											WordsRemaining = 0;
											GetSectionState++;
										}
										else
											WordsRemaining = 0;
										// if none of the above conditions are true, section is not complete
										// and we stay in the same state.
										break;
									case GET_LENGTH:
										// now, if we get here, the length is somewhere in the line...where???
										// WordsRemaining will tell us.
										// ReadLine.Length contains number of bytes in line.
										i = ReadLine.Length - 2*WordsRemaining;
										Sections[SectionCount].Length = (ReadLineData[i] << 8) | ReadLineData[i+1];
										Sections[SectionCount].RunAddress = 0;
										WordsRemaining--;
										GetSectionState++;
										if (Sections[SectionCount].Length == 0) GetSectionState = NO_MORE_SECTIONS;
										break;
	
									case GET_MSWORD:
									case GET_LSWORD:
										// If we get here, there is at least one word left in the current line.
										// WordsRemaining will tell us where this word starts.
										i = ReadLine.Length - 2*WordsRemaining;
										Sections[SectionCount].RunAddress = Sections[SectionCount].RunAddress << 16;
										Sections[SectionCount].RunAddress |= ((ReadLineData[i] << 8) | ReadLineData[i+1]);
										WordsRemaining--;
										GetSectionState++;
										break;
	
									case NEXT_SECTION:
										SectionLengthCount = Sections[SectionCount].Length + (ReadLine.Length/2 - WordsRemaining) - (ReadLine.Length/2);
										WordsRemaining = 0;
										Sections[SectionCount].LoadAddress = Sections[SectionCount-1].Length + Sections[SectionCount-1].LoadAddress + 3;
										if (++SectionCount >= MAX_SECTIONS) { printf("image: more than %d sections in a boot table\n", MAX_SECTIONS); exit(1); }
										GetSectionState = 0;
										
										break;
									case NO_MORE_SECTIONS:
									default:
										WordsRemaining = 0;
										break;
								}
							} while (WordsRemaining);


						}
						break;
					case 0x1:
						// End of file record
						Ret = 0;
						Exit = 1;
						break;
					case 0x4:
						pControlStruct->LastReadAddress = pControlStruct->LastReadAddress & 0x0000ffff;
						pControlStruct->LastReadAddress |= ((*ReadLine.pData<<24) | (*(ReadLine.pData+1)<<16));
						break;
					default:
						// error, exit immediately
						Exit = 1;
						Ret = -1;
						break;
			}
		}
	}

	if (Type != PROCESS_DATA)
	{
		/* Now, let's write the section data, if any, to the map file */
		fprintf(pControlStruct->mapfile,"                  Branch address: 0x%s\n", HEX2ASCII(&LineBuffer[0], BootBranch, 8));
		fprintf(pControlStruct->mapfile, "*** Section Data ***\n");
		for (i = 0; i < SectionCount; i++)
		{
			fprintf(pControlStruct->mapfile, "%3u\n", i+1);
			fprintf(pControlStruct->mapfile, "    Load Address: 0x%s\n",HEX2ASCII(&LineBuffer[0], Sections[i].LoadAddress, 8));
			fprintf(pControlStruct->mapfile, "     Run Address: 0x%s\n",HEX2ASCII(&LineBuffer[0], Sections[i].RunAddress, 8));
			fprintf(pControlStruct->mapfile, "          Length: 0x%s\n",HEX2ASCII(&LineBuffer[0], Sections[i].Length, 4));
	
	
		}
	}
	//fflush(pControlStruct->mapfile);
	return(Ret);
}

/* This function extracts section data using a data pointer passed down top the function */
void ExtractSectionHeader ( int *pData, SECTION_STRUCT *pSectionStruct )
{
	pSectionStruct->Length = (pData[0] << 8) | pData[1];
	pSectionStruct->RunAddress = (pData[2] << 24) | (pData[3] << 16) | (pData[4] << 8) | pData[5];


}

/* This function will write an intel line to the specified file */
void WriteHEXLine( CONTROL_STRUCT *pControlStruct, INTEL_LINE *pLine)
{
	char LineBuffer[MAX_LINE_LEN];
	int TempData[2];
	INTEL_LINE TempLine;
	int Length;
	int BytesLeft;
	int *pDataOld;
	int OldLength;
	unsigned long NextAddress;

	NextAddress = pControlStruct->LastReadAddress + (pLine->Length/2);

	pDataOld = pLine->pData;
	OldLength = pLine->Length;
	if (((pControlStruct->LastReadAddress & 0xffff0000) != (NextAddress & 0xffff0000)) & !(NextAddress & 0xffff))
	{
		// Need to break the line.
		// Now, how much data is remaining?
		Length = ((NextAddress & 0xffff0000) - pControlStruct->LastReadAddress)*2;
		BytesLeft = pLine->Length - Length;
		pLine->Length = Length;
		HEXLineChkSum( pLine );		// calculate checksum
		fprintf(pControlStruct->outfile, "%s", EncodeHEXLine(pControlStruct, pLine, &LineBuffer[0]));

		pLine->Address += (pLine->Length)/2;
		pLine->Length = BytesLeft;
		pLine->pData += Length;
		HEXLineChkSum( pLine );		// calculate checksum
	}
	if (pControlStruct->LastPage != (pControlStruct->LastReadAddress & 0xffff0000)>>16)
	{
		// output extended address record
		TempLine.Address = 0;
		//TempLine.Address = (pControlStruct->LastReadAddress & 0xffff0000)>>16;
		//TempLine.Length = 0x0;
		TempLine.Length = 0x2;
		//TempLine.pData = NULL;
		TempLine.pData = &TempData[0];
		TempLine.Type = 0x4;
		TempData[0] = (pControlStruct->LastReadAddress & 0xff000000)>>24;
		TempData[1] = (pControlStruct->LastReadAddress & 0x00ff0000)>>16;

		HEXLineChkSum( &TempLine );		// calculate checksum
		fprintf(pControlStruct->outfile, "%s", EncodeHEXLine(pControlStruct, &TempLine, &LineBuffer[0]));
		//printf("%s", &LineBuffer[0]);
		pControlStruct->LastPage = (pControlStruct->LastReadAddress & 0xffff0000)>>16;
	}
 	if ((pLine->Length) | (pLine->Type == 0x01)) fprintf(pControlStruct->outfile, "%s", EncodeHEXLine(pControlStruct, pLine, &LineBuffer[0]));
	pLine->pData = pDataOld;
	pLine->Length = OldLength;

}


/* This function will write the hex line specified by *pLine and
 * to file pFile.  If the upper 16 bits of LastAddress and the current
 * address are different, then an extended address record will be
 * written
	ORIGIN:         DATE    WHO		CHANGE NAME                      
					0//02	tmj		Baseline
					8/28/02	sszj	Changed function while debugging CRC calculation
 
*/
char *EncodeHEXLine( CONTROL_STRUCT *pControlStruct, INTEL_LINE *pLine, char *pStr)
{
	char LineBuffer[MAX_LINE_LEN];
	int j = 0;
	int i;

	HEXLineChkSum( pLine );		// calculate the checksum for the line, returns Checksum in structure
	j = sprintf(pStr + j,":");
	j+= sprintf(pStr + j, "%s", HEX2ASCII(&LineBuffer[0], pLine->Length , 2));		// print out length of zero in ASCII
	j+= sprintf(pStr + j, "%s", HEX2ASCII(&LineBuffer[0], (pLine->Address & 0xffff), 4));		// print out address, MSWord
	j+= sprintf(pStr + j, "%s", HEX2ASCII(&LineBuffer[0], pLine->Type, 2)); // print out type

	//	CalcCRC((char *)&LineBuffer[0], pLine->Length, pControlStruct->pCRC);

	//CalcCRC((char *)&*pLine->pData, pLine->Length, pControlStruct->pCKSUM);		/* szj */
	if(pLine->Type == 0x00)		/* This bug was including the 0x04 lines in the total checksum ---sszj 1-15-03 */
		CalcChecksum((unsigned int *)pLine->pData, pLine->Length, pControlStruct->pCKSUM);

	for (i = 0; i < pLine->Length; i++)
	{
		j+= sprintf(pStr + j, "%s", HEX2ASCII(&LineBuffer[0], *pLine->pData++ , 2)); // print out data
	}


	j+= sprintf(pStr + j, "%s\n", HEX2ASCII(&LineBuffer[0], pLine->Checksum , 2)); // print out type
	

	return(pStr);

}

/* This function will output a HEX file end of file line. */
int HEXOutputEOF(CONTROL_STRUCT *pControlStruct)
{
	INTEL_LINE TempLine;

	TempLine.Address = 0x0;
	TempLine.Length = 0x0;
	TempLine.pData = NULL;
	TempLine.Type = 0x01;
	TempLine.Checksum = 0xFF;
	WriteHEXLine( pControlStruct, &TempLine);
	return(0);
}

/* Converts FLASH logical address to physical address */
unsigned long Logical2Physical( unsigned long Logical )
{
	long MSWord;
	MSWord = (Logical & 0x7fff0000)>>4;
	return((Logical & 0x7fff) + MSWord);
}


/* This function calculates the CRC for the line specified by pLine */
void HEXLineChkSum( INTEL_LINE *pLine)
{
	int ChkSum;
	int i;
	int *pInt;

	pInt = pLine->pData;
	ChkSum = 0;
	ChkSum += pLine->Length;
	ChkSum += pLine->Type;
	ChkSum += pLine->Address&0xff;
	ChkSum += (pLine->Address&0xff00)>>8;
	for (i = 0; i < pLine->Length; i++)
	{
		ChkSum += (unsigned int)(*pInt++ & 0xff);
	}
	ChkSum = ~ChkSum;
	ChkSum++;
	pLine->Checksum = (ChkSum&0xff);
}

/* This function writes the 0x0000 at the end of the boot table */
void WriteBootTableEnd( CONTROL_STRUCT *pControlStruct)
{
	INTEL_LINE TempLine;
	int TempData[2];

	TempLine.Address = pControlStruct->LastBootAddress;
	TempLine.Length = 0x2;			// output a byte
	TempLine.Type = 0x0;			// output data
	TempLine.pData = &TempData[0];
	TempData[0] = 0;
	TempData[1] = 0;
	HEXLineChkSum( &TempLine );
	WriteHEXLine( pControlStruct, &TempLine);


}


/* This function outputs the boot header. 
	ORIGIN:         DATE    WHO		CHANGE NAME                      
					0//02	tmj		Baseline
					8/28/02	sszj	Changed function while debugging CRC calculation
					10/29/02sszj	Changed function while debugging CRC of parameter data
*/
void BootHeader( CONTROL_STRUCT *pControlStruct, int Address)
{
	int TempAddress;
	int TempData[2];
	int ParameterBlockFree;
	int i;
	INTEL_LINE TempLine;


	pControlStruct->pCKSUM = &pControlStruct->TableCKSUM;
	*pControlStruct->pCKSUM = 0;

	TempAddress = Address;
	pControlStruct->LastReadAddress = Address;		// physical address of the parameter block

	
	// Bootloader 1
	pControlStruct->LastReadAddress += BootTableEntryOut(pControlStruct, pControlStruct->LastReadAddress&0xffff,
														pControlStruct->Boot1Add, pControlStruct->BootLength,
														&pControlStruct->BootDesc[0], pControlStruct->BootCKSUM);/* szj */



	// Bootloader 2
	pControlStruct->LastReadAddress += BootTableEntryOut(pControlStruct, pControlStruct->LastReadAddress&0xffff,
														pControlStruct->Boot2Add, pControlStruct->BootLength,
														&pControlStruct->BootDesc[0], pControlStruct->BootCKSUM);/* szj */


	// Manufacturing Test
	pControlStruct->LastReadAddress += BootTableEntryOut(pControlStruct, pControlStruct->LastReadAddress&0xffff,
														pControlStruct->MFGAdd, pControlStruct->MFGLength,
														&pControlStruct->MFGTestDesc[0], pControlStruct->MFGCKSUM);/* szj */


	// Application Code
	pControlStruct->LastReadAddress += BootTableEntryOut(pControlStruct, pControlStruct->LastReadAddress&0xffff,
														pControlStruct->AppAdd, pControlStruct->AppLength,
 														&pControlStruct->AppDesc[0], pControlStruct->AppCKSUM);/* szj */


	// Data
	pControlStruct->LastReadAddress += BootTableEntryOut(pControlStruct, pControlStruct->LastReadAddress&0xffff,
														pControlStruct->DataAddress , 0x7fffff - pControlStruct->DataAddress,
														&pControlStruct->AppDesc[0], pControlStruct->DataCKSUM);/* szj */
	

	
	TempData[0] = 0xff;			// now, let's simulate calculating the checksum to the end of the block.
	TempData[1] = 0xff;
	ParameterBlockFree = PARAMETER_BLOCK_DATA_LENGTH - (pControlStruct->LastReadAddress - Address) - 2;		// Changed to PARAMETER_BLOCK_DATA_LENGTH sszj10/29/02
	for (i = 0; i < ParameterBlockFree; i++)
	{
		CalcChecksum((unsigned int *)&TempData[0], 1, pControlStruct->pCKSUM);
	}
	// Now we need to write the checksum for the parameter block.
	TempLine.Address = Address + PARAMETER_BLOCK_DATA_LENGTH - 2;		
	TempLine.Length = 0x2;			// output a word
	TempLine.Type = 0x0;			// output data
	TempLine.pData = &TempData[0];
	ConvertChecksum(pControlStruct->pCKSUM);
	TempData[0] = (*pControlStruct->pCKSUM>>8)&0xff;
	TempData[1] = *pControlStruct->pCKSUM&0xff;
	HEXLineChkSum( &TempLine );
	WriteHEXLine( pControlStruct, &TempLine);

}


int BootTableEntryOut( CONTROL_STRUCT *pControlStruct, int LineAdd, unsigned long Address, unsigned long Length, char *Desc, unsigned int CRC)
{
	INTEL_LINE OutputLine;
	int TempData[MAX_DATA_LEN];
	int i;
	int TotalLength;
	int StringLength;
	int DataIndex;

		// Output Address, length, CRC
	OutputLine.Address = LineAdd;
	OutputLine.pData = &TempData[0];
	OutputLine.Length = 12;		// four nubbles of address, 4 nybbles for length, 4 nybbles for CRC
	OutputLine.Type = 0x0;

	Long2Byte(&TempData[0], (unsigned long)Address);
	Long2Byte(&TempData[4], (unsigned long)Length);
	Long2Byte(&TempData[8], (unsigned long)CRC);		// CRC, add CRC calculate here
	HEXLineChkSum( &OutputLine );

	WriteHEXLine( pControlStruct, &OutputLine);
	OutputLine.Address += 6;
		// Output Description

	StringLength = strlen(Desc);

	//TotalLength = StringLength*2;
	TotalLength = StringLength;
	for (i = 0; i < StringLength; i++)
	{
	//	TempData[i*2] = 0;		// one bye per word, upper byte = 0x00
	//	TempData[(i*2)+1] = Desc[i];
		TempData[i] = Desc[i];
	}

	if (i & 1)	// if the length is odd, we need to finish out the word and add a single 0x0000 word to end record
	{
		TempData[i] = 0;
		TempData[i+1] = 0;
		TempData[i+2] = 0;
		TotalLength += 3;

	}
	else
	{
		TempData[i] = 0;
		TempData[i+1] = 0;
		TotalLength += 2;
	}

	/* Lines are at a maximum of 32 characters */
	DataIndex = 0;
	do
	{
		OutputLine.pData = &TempData[DataIndex];
		if (TotalLength > 32) OutputLine.Length = 32;
		else OutputLine.Length = TotalLength;
		HEXLineChkSum( &OutputLine );
		WriteHEXLine( pControlStruct, &OutputLine);

		OutputLine.Address += (OutputLine.Length/2);
		TotalLength -= OutputLine.Length;
	} while(TotalLength);

	return(OutputLine.Address - LineAdd);
}


/* This function will read a line from the specified file and decode it.
 * If the line is invalid or an EOF condition has been reached, it
 * returns -1.  Otherwise, it returns zero
 */
int DecodeHEXLine( INTEL_LINE *pDecodedLine, FILE *pFile)
{
	char LineBuffer[MAX_LINE_LEN];
	int i, j;
	int *pData;

	pData = pDecodedLine->pData;

	fgets(&LineBuffer[0], MAX_LINE_LEN, pFile);	// get a line
	if (feof(pFile)) return (-1);

	if (LineBuffer[0] != ':') return(-1);		// line must begin with a ':'
	pDecodedLine->Length = (int)(ASCII2HEX(&LineBuffer[1], 2)&0xff);
	pDecodedLine->Address = (int)(ASCII2HEX(&LineBuffer[3], 4)&0xffff);
	pDecodedLine->Type = (int)(ASCII2HEX(&LineBuffer[7], 2)&0xff);
	pDecodedLine->Checksum = (int)(ASCII2HEX(&LineBuffer[9 + (pDecodedLine->Length*2)], 2)&0xff);

	j = 9;
	for (i = 0; i < pDecodedLine->Length; i++)
	{
		*pData++ = (int)(ASCII2HEX(&LineBuffer[(i*2)+9], 2)&0xff);

	}
	return(0);


}
