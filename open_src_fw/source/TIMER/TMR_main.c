/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides timer support.
///
/// <B>REVISION</B>
/// @li 10/27/2003 M.GAO	<br>
///     Initial creation.
/// @li 04/06/2004 M.GAO	<br>
///		Make various TMR function reentrant.

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"
#include "timer.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
st_TMR Timer;

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(TMR_create, ".sram0_resident")
///
/// Function creates a timer.
/// @param eID
///			Timer ID.
/// @param iTimer
///			Timer period in 25ms.
/// @param msgD1
///			Timer message data1.
/// @param msgD2
///			Timer message data2.
/// @param flag
///			Timer control flag.
/// @return
///			TRUE if timer successfully created, otherwise FALSE.
///
BOOL TMR_create(
				TMR_ID eID, 
				UINT32 iTimer, 
				UINT16 msgD1,
				UINT16 msgD2,
				UINT16 flag	)
{	
	BOOL 		TimerRegistered;
	BOOL 		TimerAvailable;
	UINT16 		ii;
	st_TMRCTL * pCtl;
	TMR_REGIST *pReg;
	BOOL		ret;
	
	TSK_disable();
	TimerRegistered = FALSE;
	TimerAvailable = FALSE;
	pCtl = &Timer.Control[0];
	pReg = &Timer.Regist[0];
	
	for( ii = 0; ii < TMR_MAXNUM; ii++ ) 
	{
		if(*pReg == eID )
		{
		 	TimerRegistered = TRUE;
		 	break;
		}		
		pReg++;
	}


	if(TimerRegistered == FALSE)
	{
		pReg = &Timer.Regist[0];
		for( ii = 0; ii < TMR_MAXNUM; ii++ ) 
		{
			if( *pReg == TMR_NULL ) 
			{
				TimerAvailable = TRUE;             
				*pReg = eID;
			  	break;
			}
			pReg++;
		}
	}	

	if( (TimerAvailable == TRUE)||(TimerRegistered == TRUE) )
	{
		pCtl = &Timer.Control[0] + ii;

		pCtl->MsgD1 = msgD1;
		pCtl->MsgD2 = msgD2;
		pCtl->TimerCnst = pCtl->Counter = iTimer;
		pCtl->Flag = flag;
		ret = TRUE;
	}       
	else ret = FALSE;	
	
	TSK_enable();
	return ret;
}      	


#pragma CODE_SECTION(TMR_delete, ".sram0_resident")
///
/// Function deletes the specified timer.
///
/// @param eID
///			Timer ID.
///
void  TMR_delete( TMR_ID eID )
{  
	UINT16 ii;
	TMR_REGIST *pReg;
	
	TSK_disable();
	
	pReg = &Timer.Regist[0];
	
	for( ii = 0; ii < TMR_MAXNUM; ii++ )
	{	
		if(*pReg == eID ) 
		{ 	
			*pReg = TMR_NULL;			
			break;
		}
		pReg++;
	}	  
	
	TSK_enable();
	
	return;  
}		       



#pragma CODE_SECTION(TMR_reset, ".sram0_resident")   
///
/// Function resets the specified timer.
///
/// @param eID
///			Timer ID.
///
void TMR_reset( TMR_ID eID )
{  
	UINT16 ii;
	TMR_REGIST *pReg;
	st_TMRCTL * pCtl;
	
	TSK_disable();
	
	pReg = &Timer.Regist[0];
	pCtl = &Timer.Control[0];

	for( ii = 0; ii < TMR_MAXNUM; ii++ ) 
	{
		if(*pReg == eID )
		{ 
			pCtl->Counter = pCtl->TimerCnst;
			break;
		}
		pReg++;
		pCtl++;
	}	    
	
	TSK_enable();
	
	return;
}

#pragma CODE_SECTION(TMR_init, ".sram0_resident")
///
/// Function clears timer controls. 
///
void TMR_init( void )
{
	UINT16 ii;
	TMR_REGIST * pReg = &Timer.Regist[0];
	
	for( ii = 0; ii < TMR_MAXNUM; ii++ ) 
	{
		*pReg++ = TMR_NULL;
	}	    
}


#pragma CODE_SECTION(TMR_main, ".sram0_resident")
///
/// Function serves as the system tick handle. 
///
void TMR_main( void )
{	
	UINT16 			ii;
	st_TMRCTL * 	pCtl = &Timer.Control[0];
	TMR_REGIST * 	pReg = &Timer.Regist[0];
	st_MSG			msgOUT;
	
	msgOUT.id = TMR_MSG_ID;
	
	for( ii = 0; ii < TMR_MAXNUM; ii++ ) 
	{	
		if( *pReg != TMR_NULL )
		{
		 	if( pCtl->Counter-- == 0 )
		 	{	
		 		msgOUT.d1 = pCtl->MsgD1;
		 	 	msgOUT.d2 = pCtl->MsgD2;
		 	 		 	
		 	 	if( pCtl->Flag & AUTO_RELOAD )
		 	 	{ 
		 	 		pCtl->Counter = pCtl->TimerCnst;
		 	 		MSG_send( sysMsgQ, &msgOUT, 0);
		 	 	}
		 	 	else
		 	 	{ 
		 	 		*pReg = TMR_NULL;
		 	 		MSG_send( sysMsgQ, &msgOUT, SYS_FOREVER);
		 	 	}
		 	}   		
		}
		pReg++;
		pCtl++;
	}	    
}		   


#pragma CODE_SECTION(TMR_isActive, ".sram0_resident")
///
/// Function checks to see if specified timer is active.
///
/// @param eID
///			Timer ID.
///
BOOL TMR_isActive( TMR_ID eID )
{  
	UINT16 		ii;
	TMR_REGIST *pReg = &Timer.Regist[0];
	BOOL	    ret;
	
	TSK_disable();
	ret = FALSE;
	pReg = &Timer.Regist[0];
	
	for( ii = 0; ii < TMR_MAXNUM; ii++ ) 
	{
		if(*pReg++ == eID )
		{
		 	ret = TRUE;
		 	break;
		}
	}
		    
	TSK_enable();
	return ret;
}



/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
