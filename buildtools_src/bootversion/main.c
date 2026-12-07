/******************************************************************************
bootversion tool
Append BasicBoot version to the end of the release hex.

- v 1.0 2005-08-26 nerochiaro
  + received from Michael Gao at Neuros Technologies LLC 
  ~ used ftell instead of fgetpos since gcc doesn'l like casting fpos_t to int
  + added actual return codes
*******************************************************************************/

#include "stdio.h"
#include "stdlib.h"
#include "string.h"

#define MAX_PATH_LEN 260
#define MAX_LINE_LEN 256

int on8Kboundary( char * linebuf);
char hex2int(char c);

/**
 * This project processes the firmware hex file to make it release ready. 
 * 
 * @param argv[1]
 *			input hex file name.
 *
 */

int main(int argc, char* argv[])
{
	
	FILE *			ifile;
	char			fname[MAX_PATH_LEN];
	char			linebuf[MAX_LINE_LEN];
	char			version[8];
	//fpos_t		pos;
	long			pos;
	int				ii;
	char			ch1, ch2;

	/* Validate the input fields. */
	if( argc == 2)
	{
		strcpy(fname, argv[1]);
	}

	else 
	{
		printf("\n btHEX inputFileName \n");
		printf("---------------------------------------\n\n");

		printf(" Usage examples, btHEX input.hex \n\n");

		return 1;
	}

    /* Check to open input file. */
	if( (ifile = fopen(fname, "r+b")) == NULL )
	{		
		printf("Unable to open file %s \n", fname);

		return 2;
	}

	/* A more robust algorithm might be necessary, here just shows something
	 * that is workable.
	 */

	// Seek for the special record in HEX file.
	// The record should be data type at address 0x1f7c.
	// :061F7C00322E303000009F
	while(fgets(linebuf, MAX_LINE_LEN, ifile))
	{
		if(linebuf[0] == ':')
		{
			if('1' == linebuf[3])
			{
				if('F' == linebuf[4])
				{
					if('7' == linebuf[5])
					{
						if('C' == linebuf[6])
						{
							if('0' == linebuf[7])
							{
								if('0' == linebuf[8])
								{
									// Record found!
									// fetch version number.
									for( ii = 0; ii < 16; ii += 2 )
									{
										ch1 = hex2int(linebuf[9+ii]);
										ch2 = hex2int(linebuf[10+ii]);
										version[ii>>1] = (ch1 << 4) | ch2;
									}

									// Skip for 8 lines of vector table.
									for( ii = 0; ii < 8; ii++ )	fgets(linebuf, MAX_LINE_LEN, ifile);
									
									// Double check to make sure last basicboot entry is on 8K boundary.
									if( on8Kboundary(linebuf) == 0 )
									{
										printf("\nBasicboot is not on 8K boundary!\n");
										break;
									}


									//fgetpos(ifile, &pos);
									pos = ftell(ifile);

									fseek(ifile, 0, SEEK_END);
									
									// Put the comment line to specify the offet and version.
									fputc('%', ifile);

									// To big endian.									
									ii =  (int)pos;

									ii = 	((ii >> 24) & 0x00ff) | 
											((ii >> 8) & 0xff00) |
											((ii << 8) & 0x00ff0000) |
											((ii << 24) & 0x0ff000000);

									fwrite(&ii, sizeof(unsigned int), 1, ifile);
									fputs(version, ifile);	
									
									// write the NULL terminator.
									fputc(0, ifile);

									fclose(ifile);

									printf("\nBasicboot version number found \nand successfully processed!\n");

									return 0;
								}
							}
						}
					}
				}
			}
		}
	}
	
	fclose(ifile);
	printf("\n########## ERROR! not a valid input! ############\n");
	
	return 3;
}


char hex2int(char c)
{
	if( ('9' >= c) &&
		('0' <= c) )
		return c - '0';
	
	else if ( ('F' >= c) &&
				('A' <= c) )
		return c - 55;
	
	printf("\n############ Invalid HEX file! ############\n");

	return 0;
}

// Double check to make sure last basicboot entry is on 8K boundary.
//:201FF000F8809C76F495F495F8809C76F495F495F8809C76F495F495F8809C76F495F49561
int on8Kboundary( char * linebuf)
{
	int recordLen;
	int recordAddr;

	if( ('0' == linebuf[7]) && 
		('0' == linebuf[8]) )
	{
		recordLen = (hex2int(linebuf[1])<<4) | hex2int(linebuf[2]);

		recordAddr =	(hex2int(linebuf[3])<<12) | 
						(hex2int(linebuf[4])<<8) | 
						(hex2int(linebuf[5])<<4) | 
						hex2int(linebuf[6]);
		if( 0x2000 == (recordAddr + recordLen/2) ) return 1;
	}

	return 0;
}
