/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides message support routines.
///
/// <B>REVISION</B>
/// @li 09/26/2003 M.GAO	<br>
///     Initial creation.
/// @li 03/23/2004 M.GAO	<br>
///		Initialize message queue handle to known state.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "message.h"
#include "../system/sys_main.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
MBX_Handle 		msgQ[MSGQ_MAX_HDL];
MSGQ_HDL		sysMsgQ;
MSGQ_HDL		uiChildMsgQ;
MSGQ_HDL		uiMsgQ;
MSGQ_HDL		uiParentMsgQ;
MSGQ_HDL		lcdMsgQ;
unsigned short 	msgSerID;

/*-- FUNCTIONS --------------------------------------------------------------*/
//#pragma CODE_SECTION(MSG_init, ".msg_code")
#pragma CODE_SECTION(MSG_init, ".sram0_resident")
///
/// Function initializes the message module.
///
void MSG_init( void )
{
	int ii = MSGQ_MAX_HDL;
	
	while(ii--)
	{
		msgQ[ii] = NULL;
	}
	
	sysMsgQ = uiChildMsgQ = uiMsgQ = uiParentMsgQ = lcdMsgQ = 0xffff;
	
	msgSerID = 0;	
}

/*
//#pragma CODE_SECTION(MSG_getSerialID, ".msg_code")
#pragma CODE_SECTION(MSG_getSerialID, ".sram0_resident")
/// 
/// Function returns run-time message serialization ID.
///
/// @return
///			Current serialization ID.
/// 
unsigned short MSG_getSerialID( void )
{
	if(msgSerID++ == (MSG_SERMASK>>8) ) msgSerID = 0;
	
	return msgSerID;
}
*/

//#pragma CODE_SECTION(MSG_createQ, ".msg_code")
#pragma CODE_SECTION(MSG_createQ, ".sram0_resident")
///
/// Function creates a message queue and return a queue handle.
///
/// @param length
///			Message queue length.
/// @return
///			A valid message queue handle if successfully created, otherwise
///			MSGQ_INVALID_HDL.
/// 
MSGQ_HDL MSG_createQ( int length )
{	
 	int ii = MSGQ_MAX_HDL;
	
	while(ii--)
	{
		if( NULL == msgQ[ii] ) break;
	}	
	
	if( -1 == ii ) return MSGQ_INVALID_HDL;
	
	msgQ[ii++] = MBX_create(sizeof(st_MSG), length, NULL);
	
	return( (MSGQ_HDL)ii | ((~ii+1)<< 8) );
}

//#pragma CODE_SECTION(MSG_deleteQ, ".msg_code")
#pragma CODE_SECTION(MSG_deleteQ, ".sram0_resident")
///
/// Function deletes a message queue specified by the queue handle.
///
/// @param q
///			Message queue handle.
void MSG_deleteQ( MSGQ_HDL q )
{
	unsigned char t = q&0x0ff;
	if( ((~t+1)<<8) == (q&0x0ff00) )
	{
		t--;
		MBX_delete(msgQ[t]);
		msgQ[t] = NULL;
	}
}

#pragma CODE_SECTION(MSG_send, ".msg_code")
///
/// Function sends message to the specified queue. If the queue is full, 
/// caller will get suspended by the operating system.
///
/// @param q
///			Message queue.
/// @param msg
///			Message pointer.
/// @param timeout
///			return after this many system clock ticks.
/// @param 
///			TRUE if message successfully sent, otherwise FALSE.
///
BOOL MSG_send( MSGQ_HDL q, st_MSG * msg, USHORT timeout )
{
	unsigned char t;
	
	if( (SYS_isWatchDogSlept(15))&&(0 == timeout)&&(lcdMsgQ != q) ) 
	{
		return FALSE;
	}
	
	t = q&0x0ff;
	if( ((~t+1)<<8) == (q&0x0ff00) )
	{
		t--;
		return MBX_post(msgQ[t], msg, timeout);
	}
	return FALSE;
}

#pragma CODE_SECTION(MSG_send2, ".msg_code")
///
/// Function sends message to the specified queue. If the queue is full, 
/// caller will get suspended by the operating system.
///
/// @param q
///			Message queue.
/// @param mID
///			Message ID.
/// @param mD1
///			Message data word 1.
/// @param mD2
///			Message data word 2.
/// @param timeout
///			return after this many system clock ticks.
/// @param 
///			TRUE if message successfully sent, otherwise FALSE.
///
BOOL MSG_send2(MSGQ_HDL q, MSG_ID mID, MSG_DATA d1, MSG_DATA d2, USHORT t)
{
	st_MSG msgOUT;
	msgOUT.id = mID;
	msgOUT.d1 = d1;
	msgOUT.d2 = d2;
	return MSG_send(q, &msgOUT, t);
}

#pragma CODE_SECTION(MSG_get, ".msg_code")
///
/// Function gets message out of the process queue. If the queue is empty, 
/// process will get suspended by the operating system.
///
/// @param q
///			Message queue.
/// @param msg
///			Message pointer.
/// @param timeout
///			return after this many system clock ticks.
///
void  MSG_get( MSGQ_HDL q, st_MSG * msg, USHORT timeout )
{
	unsigned char t = q&0x0ff;
	if( ((~t+1)<<8) == (q&0x0ff00) )
	{
		t--;
		MBX_pend(msgQ[t], msg, timeout);
	}
	else msg->id = INVALID_MSG_ID;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
