/******************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2002 Digital Innovations Inc, All rights reserved.

    Digital Innovations, INC.
    7250 N. Cicero Avenue, Suite 100, 
    Lincolnwood, IL 60712 U.S.A.
-------------------------------------------------------------------------------
REVISIONS:



         2002/11/13     Sherine Zaky Johnson
						Initial Creation.
*******************************************************************************/
/*-- HEADER FILE INCLUDES ----------------------------------------------------*/
#include "stdafx.h"


/*-- LOCAL DEFINITIONS -------------------------------------------------------*/


/*-- STATIC DATA -------------------------------------------------------------*/


/*-- GLOBAL DATA -------------------------------------------------------------*/




/*-- FUNCTIONS ---------------------------------------------------------------*/
/*+***************************************************************************
FUNCTION NAME:  CalcChecksum

PURPOSE:

PROTOTYPE:      void CalcChecksum(struct stParamHeader *pstPHeaderReader)

PARAMETERS:     punApp -- pointer to Application data
				ucLength -- length of app data to checksum
				punCalcChcksum -- Pointer to variable to save checksum

RETURN VALUE:   unsigned int - Returns True or False

LOGIC:


NOTES:          Please note, this file is debugged and integrated with BasicBoot
				Both programs must come up with the SAME checksum values.

ORIGIN:         DATE     WHO     CHANGENAME
                11/05/02 sszj    Baseline
***************************************************************************+*/
void CalcChecksum(unsigned int *punApp, unsigned char ucLength, unsigned int *punCalcChcksum)
{
   	unsigned char k;
	unsigned int Read;


   for (k=0; k < ucLength; k+=2)
	{
		Read = (*(punApp + k) << 8) + *(punApp + k + 1);
		*punCalcChcksum = ((*punCalcChcksum + Read) & 0xffff);	  	
	}
	  	

	
   
}


/*+***************************************************************************
FUNCTION NAME:  ConvertChecksum

PURPOSE:

PROTOTYPE:      void CalcChecksum(unsigned int *punCalcChcksum)

PARAMETERS:     unsigned int *punCalcChcksum -- Pointer to variable to save checksum

RETURN VALUE:   void

LOGIC:


NOTES:          Please note, this file is debugged and integrated with BasicBoot
				Both programs must come up with the SAME checksum values.

ORIGIN:         DATE     WHO     CHANGENAME
                11/19/02 sszj    Baseline
***************************************************************************+*/
void ConvertChecksum(unsigned int *punCalcChcksum)
{

	*punCalcChcksum = (((~*punCalcChcksum)  + 1) & 0xffff);

}

/*******************************************************************************
           Digital Innovations, INC Confidential Proprietary
 *******************************************************************************/
