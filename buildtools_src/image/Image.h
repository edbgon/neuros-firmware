/******************************************************************************
   Copyright (c) 2002 Digital Innovations Inc, All rights reserved.

    Digital Innovations, INC.
    7250 N. Cicero Avenue, Suite 100, 
    Lincolnwood, IL 60712 U.S.A.
-------------------------------------------------------------------------------
REVISIONS:



        2002/10/29		Sherine Zaky Johnson
						Added PARAMETER_BLOCK_DATA_LENGTH

*******************************************************************************/

#if !defined(Image_Inc)
#define Image_inc


#define LINE_BUF_LEN						256
#define PARAMETER_BLOCK_LENGTH				0x1000
#define PARAMETER_BLOCK_DATA_LENGTH			0x100
#define FIRST_PARAMETER_BLOCK				0x2000
#define SECOND_PARAMETER_BLOCK				0x3000

int ArgCheck(int);
void WriteMapfileHeader( CONTROL_STRUCT *,char * );


#endif
