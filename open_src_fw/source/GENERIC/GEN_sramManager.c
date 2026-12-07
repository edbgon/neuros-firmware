/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides generic function mannage the on board SRAM.
/// Note that APIs can not be called by software or hardware interrupt 
/// service routine.
///
/// <B>REVISION</B>
/// @li 10/07/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "generic.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
#define SRAM_MEMMASK 		0x8000
#define SRAM_SIZEMASK		0x7FFF

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/

#pragma CODE_SECTION(GEN_memInit, ".sram0_resident")
///
/// Function initializes the SRAM memory management module. 
///
void GEN_memInit( void ){

	unsigned short tmp;
	
	tmp = SRAM_MEMLENGTH -  1;	
	GEN_wrSRAM(SRAM_MEMSTART, &tmp, 1);	
}

#pragma CODE_SECTION(GEN_malloc, ".sram0_resident")
///
/// Function manages the SRAM as data memory.
///
/// @param size
///			number of words to be allocated.
/// @return
///			SRAM memroy pointer.
///
unsigned long GEN_malloc( unsigned short size)
{

	unsigned long		 	dptr;
	unsigned short 			tmp;
	unsigned short			header;
	
	TSK_disable();	
	dptr = SRAM_MEMSTART;
	
	// Search available memory.
	while(dptr < (SRAM_MEMSTART + SRAM_MEMLENGTH) )
	{	
		GEN_rdSRAM(dptr, &tmp, 1);		
		if( !(tmp & SRAM_MEMMASK) ) 
		{		
			// Free memory. 
			if( tmp >= size )
			{			
				// Memory found, mark it.
				header = size | SRAM_MEMMASK;				
				GEN_wrSRAM(dptr, &header, 1);				
				
				// check to split memory.
				if( tmp > size )
				{				
					header = (tmp - size - 1);					
					GEN_wrSRAM(dptr + size + 1, &header, 1);				
				}
				
				TSK_enable();				
				return (dptr + 1);
			}
			else dptr += (tmp+1);
		}
		else dptr += ( (tmp & SRAM_SIZEMASK) + 1);		
	}
	
	TSK_enable();	
	return 0L;
}

#pragma CODE_SECTION(GEN_free, ".sram0_resident")
///
/// Function frees the allocated SRAM data buffer.
///
/// @param dptr
///			SRAM data pointer.
///
void GEN_free( unsigned long dptr )
{
	unsigned long	ll1, ll2;
	unsigned short	tmp1, tmp2;
	
	if(0L == dptr) return;
	
	TSK_disable();
	
	// Read back curren block info. 
	GEN_rdSRAM(dptr - 1, &tmp1, 1);	
	tmp2 = tmp1 & SRAM_SIZEMASK;	
	ll2 = dptr - 1;	
	
	// Check to merge next block.
	ll1 = dptr + tmp2;	
	if( ll1 < (SRAM_MEMSTART + SRAM_MEMLENGTH) )
	{	
		GEN_rdSRAM(ll1, &tmp1, 1);		
		if( !(tmp1 & SRAM_MEMMASK) ) 
		{			
			// Concatenate.
			tmp2 += (tmp1 + 1);
		}	
	}
	
	// Check to merge previous block.
	ll1 = SRAM_MEMSTART;	
	tmp1 = SRAM_MEMMASK;
	
	// Search previous block. 
	while( ll1 != ll2 )
	{		
		GEN_rdSRAM(ll1, &tmp1, 1);		
		ll1 += ( (tmp1 & SRAM_SIZEMASK) + 1);
	}
	
	if( !( tmp1 & SRAM_MEMMASK ) ) 
	{	
		// Concatenate.
		tmp2 += tmp1 + 1;		
		ll2 -= (tmp1 + 1);	
	}
	
	// Mark block to be free.
	GEN_wrSRAM(ll2, &tmp2, 1);		
	TSK_enable();
}

#pragma CODE_SECTION(GEN_memsize, ".sram0_resident")
///
/// Function returns the allocated SRAM buffer size.
///
/// @param dptr
///			SRAM data pointer.
/// @return
///			number of words in buffer.
///
unsigned short GEN_memsize( unsigned long dptr)
{	
	unsigned short size;
	
	GEN_rdSRAM(dptr - 1, &size, 1);	
	return (size & SRAM_SIZEMASK);
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
