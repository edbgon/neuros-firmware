/******************************************************************************
emuflash tool
Tool to switch the linker command file between debug and release mode.

- v 1.0 2005-08-26 nerochiaro
  + received from Michael Gao at Neuros Technologies LLC
  ~ made output a little nice on the eyes
  + added actual return codes
*******************************************************************************/

#include "stdio.h"
#include "stdlib.h"
#include "string.h"

#define MAX_LINE_LEN 512

/* This project will provide a simple tool to modify the CCS linker command file, thus
** to easily switch between flashing mode and emulation mode. 
** 
** ALGORITHM:
**				Program reads cmd file line by line and check the first three characters
**				to detect special mark as "/*^". If mark is detected, program will then
**				modify characters right after the mark in the following rule,
**				1) if "*", then write two spaces.
**				2) if SPACE, then write "*" and "/".
*/

int main(int argc, char* argv[])
{
	
	FILE *		file;
	static		firstShot = 1;
	char		line[MAX_LINE_LEN];
	int			emulationMode = 0;


	if(argc != 2)
	{
		printf("usage emuflash *.cmd \n");
		
		return 1;
	}

	if( (file = fopen(argv[1], "r+b")) == NULL )
	{
		
		printf("Unable to open file %s \n", argv[1]);

		return 2;
	}


	while(fgets(line, MAX_LINE_LEN, file))
	{

		if( (line[0] == '/') && (line[1] == '*') && (line[2] == '^') ) 
		{
			if(firstShot == 1)
			{
				firstShot = 0;

				emulationMode = (line[3] == '*')? 1 : 0;
			}

			if(line[3] == '*')
			{

				line[3] = line[4] = ' ';
			}
			else
			{
				line[3] = '*';

				line[4] = '/';
			}


			fseek(file, -( (long)strlen(line) ), SEEK_CUR);

			fputs(line, file);

			fflush(file);

		}		
	}
		
	fclose(file);


	// Report result.
	if(emulationMode == 1)
		printf("\nEmulation Mode Ready!\n");

	else
		printf("\nFlashing Mode Ready!\n");

	return 0;
}
