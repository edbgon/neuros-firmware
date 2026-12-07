/******************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2002 Digital Innovations Inc, All rights reserved.

    Digital Innovations, INC.
    7250 N. Cicero Avenue, Suite 100, 
    Lincolnwood, IL 60712 U.S.A.
-------------------------------------------------------------------------------
REVISIONS:



         2002/06/14     Sherine Zaky Johnson
						Initial Creation.
		 2002/06/14		T. Johnson
						Adopted
         2002/08/28     Sherine Zaky Johnson
						Changed while debugging CRC algorithm

*******************************************************************************/
/*-- HEADER FILE INCLUDES ----------------------------------------------------*/
#include "stdafx.h"
#include "calccrc.h"

/*-- LOCAL DEFINITIONS -------------------------------------------------------*/


/*-- STATIC DATA -------------------------------------------------------------*/


/*-- GLOBAL DATA -------------------------------------------------------------*/




/*-- FUNCTIONS ---------------------------------------------------------------*/
static unsigned char __rotateright(unsigned char num, int shift);
static unsigned char __rotateleft(unsigned char num, int shift);

/*+***************************************************************************
FUNCTION NAME:  __rotateright

PURPOSE:        This function helps facilitate calculating a crc 

PROTOTYPE:      static unsigned char __rotateright(unsigned char num, int shift)

PARAMETERS:     unsigned char num-this input is the actual data in that memory location
                int shift-describes how many bits to shift.

RETURN VALUE:   static unsigned char tmp-this quantity is returned to CalcCRC();

LOGIC:

NOTES:          This function was written based on the IFC protocol.

ORIGIN:         DATE     WHO   CHANGE NAME                      
				06/14/02 sszj  Baseline
***************************************************************************+*/
static unsigned char __rotateright(unsigned char num, int shift)
{
	unsigned char tmp;

	tmp=(unsigned char) (num>>shift);
    if (num & LOWBIT)
       tmp^=HIGHBYTE;

	return(tmp);
}


/*+***************************************************************************
FUNCTION NAME:  __rotateleft

PURPOSE:        The purpose of this function is to check the crc of the flash
                ROM against the one in memory at power up.

PROTOTYPE:      static unsigned char __rotateleft(unsigned char num, int shift)

PARAMETERS:     unsigned char num-this input is the actual data in that memory location
                int shift-describes how many bits to shift.

RETURN VALUE:   static unsigned char tmp-this quantity is returned to CalcCRC();

LOGIC:

NOTES:          This function was written based on the IFC protocol.

ORIGIN:         DATE     WHO   CHANGE NAME                      
				06/14/02 sszj  Baseline
***************************************************************************+*/

static unsigned char __rotateleft(unsigned char num, int shift)
{
	unsigned char tmp;

	tmp=(unsigned char) (num<<shift);
    if (num & HIGHBIT)
       tmp ^= LOWBYTE;

	return(tmp);
}


/*+***************************************************************************
FUNCTION NAME:  SYS_calcCRC

PURPOSE:        The purpose of this function is to calculate the crc.

PROTOTYPE:      unsigned int SYS_calcCRC(char *data, long len)

PARAMETERS:     char *data--A pointer to the start of the file/chip etc.
				long len -- The length of data to crc.

RETURN VALUE:   unsigned int -- returns calculated crc 

LOGIC:

NOTES:         

ORIGIN:         DATE     WHO   CHANGE NAME                      
				06/14/02 sszj  Baseline
				6/18/02	 tmj	modified to be reentrent.
***************************************************************************+*/
void CalcCRC(char *data, int len, unsigned int *pCRC)
{
   long i, k;
   unsigned char hi=0, lo=0;
   unsigned char unReadData;

   
   hi = (*pCRC>>8 & 0xff);
   lo = (*pCRC & 0x00ff);

   for (i=0,k=0; i<len; i++,k+=4)
   {

      unReadData = data[k];
	  hi = __rotateright(hi^=data[k], 1);
      lo = (__rotateleft(lo^=data[k], 1)) & 0x00ff;

   }

   *pCRC = ((hi<<8) | (lo&0xff));
//   *pCRC = ((hi<<8) + lo);

}





/*******************************************************************************
           Digital Innovations, INC Confidential Proprietary
 *******************************************************************************/




