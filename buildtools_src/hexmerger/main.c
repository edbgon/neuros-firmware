/******************************************************************************
hexmerger tool
Tool to merge the app and bootloader hex.

- v 1.0 2005-08-26 nerochiaro
  + received from Michael Gao at Neuros Technologies LLC
  ~ made output a little nice on the eyes
  + added actual return codes
*******************************************************************************/

#include "stdio.h"
#include "stdlib.h"
#include "string.h"

#define MAX_LINE_LEN 512

/* This project will merge two hex files. */

int main(int argc, char* argv[])
{
	
	FILE *		infile1;
	FILE *		infile2;
	FILE *		outfile;
	char		line1[MAX_LINE_LEN];
	char		line2[MAX_LINE_LEN];
	int			toggle = 1;


	if(argc != 4)
	{
		printf("usage hexmerger inputfile1.hex infile2.hex output.hex \n");
		
		return 1;
	}

	if( (infile1 = fopen(argv[1], "rb")) == NULL )
	{
		
		printf("Unable to open file %s \n", argv[1]);

		return 2;
	}

	if( (infile2 = fopen(argv[2], "rb")) == NULL )
	{
		
		fclose(infile1);

		printf("Unable to open file %s \n", argv[2]);

		return 2;
	}

	if( (outfile = fopen(argv[3], "wb")) == NULL )
	{
		
		fclose(infile1);

		fclose(infile2);

		printf("Unable to create file %s \n", argv[3]);

		return 2;
	}

	
	if(fgets(line1, MAX_LINE_LEN, infile1) == NULL) {
		
		// File shall at least have one line
		printf("\nFatal error!\n");

		return 3;
	}

	/* Copy file1. */
	while(1)
	{

		if( toggle == 1 )
		{

			if((fgets(line2, MAX_LINE_LEN, infile1)) == NULL ) break;

			else fputs(line1, outfile);
		}
		else
		{
			if((fgets(line1, MAX_LINE_LEN, infile1)) == NULL ) break;

			else fputs(line2, outfile);
		}

		toggle ^= 1;
	}
	
	fclose(infile1);

	/* Copy file2 */
	while(fgets(line1, MAX_LINE_LEN, infile2))
	{
		fputs(line1, outfile);
	}

	fclose(infile2);

	fclose(outfile);

	printf("\nDone merging!\n");

	return 0;
}
