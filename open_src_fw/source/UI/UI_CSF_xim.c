/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides child XIM window state handle.
///
/// <B>REVISION</B>
/// @li 10/27/2003 M.GAO	<br>
///     Initial creation.
/// @li 03/05/2004 M.GAO	<br>
///		Pass through ENDOFMUSIC message to switch track after XIM is closed.
/// @li 04/05/2004 M.GAO	<br>
///		Pop window should not pass over SBROWSE message.
/// @li 04/27/2004 M.GAO	<br>
///		End of music shall completely shut down XIM and return to C_NULL state.
/// @li 04/30/2004 M.GAO	<br>
///		Added play queue support.
/// @li 05/15/2004 M.GAO	<br>
///		Filtered text scrolling control message.
/// @li 06/29/2004 M.GAO	<br>
///		Add2MyMix support from playback menu. Also added generic function to 
///		support dynamic XIM item removal.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "ui.h"
#include "ui_assert.h"
#include "../db/db.h"
#include "xim.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
static void _loadXIMmenu(ULONG);
static void _ximAction(UINT, st_XIMENU *);

/*-- STATIC DATA ------------------------------------------------------------*/
static HMENU	menu;
static UINT		actvItem = 0;
static short	prevXIM  = -1;
		
/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_CSF_xim, ".sram3_resident")
///
/// Function serves as the child XIM state handle.
/// 
/// @param msgIN
///			Input message.
/// @return
///			Next state.
///
CHILD_STATE UI_CSF_xim( st_MSG * msgIN )
{	
	ULONG			dptr = 0L;
	MSG_ID      	id = msgIN->id;     
    MSG_DATA		d1 = msgIN->d1; 
    MSG_DATA		d2 = msgIN->d2;
	st_XIMENU *		pXim;
	
	if(SYS_MSG_ID == id)
    {
		switch(d1)
		{
			case SSTATE_START:
			{
				switch(d2&0xff00)
				{
				case XIMWIN_DB: 			dptr = DB_SRAM_BUF;				break;
				case XIMWIN_HISIDONE:		dptr = (ULONG)XIM_HISI_DONE; 	break;
				case XIMWIN_RADIO:			dptr = (ULONG)XIM_RADIO;		break;
				case XIMWIN_PLAYER:			dptr = (ULONG)XIM_PLAYER;		break;
				case XIMWIN_PLAYERQ:		dptr = (ULONG)XIM_PLAYERQ;		break;
				case XIMWIN_PLAYER_ADD2MYMIX: 		dptr = (ULONG)XIM_PLAYER_ADD2MYMIX; 		break;
				case XIMWIN_PLAYER_MYFI_ADD2MYMIX: 	dptr = (ULONG)XIM_PLAYER_MYFI_ADD2MYMIX; 	break;
				case XIMWIN_PLAYER_MYFI:	dptr = (ULONG)XIM_PLAYER_MYFI;	break;
				case XIMWIN_PLAYER_MYFIQ:	dptr = (ULONG)XIM_PLAYER_MYFIQ;	break;
				case XIMWIN_RECORDDONE: 	dptr = (ULONG)XIM_RECORD_DONE;	break;
				#ifdef M3U_SUPPORT
				case XIMWIN_PLAYQ:			dptr = (ULONG)XIM_PLAYQ;		break;
				#endif
				}
				
				if(dptr == 0L)
				{
					mMSG_send(uiMsgQ, SYS_MSG_ID, SXIM_EXIT, 0xffff, SYS_FOREVER);
					return C_NULL;
				}
				
				if( (d2&0xff00) != prevXIM )
				{
					prevXIM = (d2&0xff00);
					actvItem = 0;
				}
				_loadXIMmenu(dptr);
		   		menu = mMENU_create((void*)&MENU_buf[0]);
				return C_XIM;			
			}
			case SBROWSE:
			case SAUDIOTIME_UPDT: return C_XIM;
			case SSTATE_END:
			{
				mMENU_action(menu, MENU_CLOSE);
    			mMSG_send(uiMsgQ, SYS_MSG_ID, SXIM_EXIT, 0xffff, SYS_FOREVER);
				return C_NULL;
			}
			case SENDOFMUSIC:
			{
				mMENU_action(menu, MENU_CLOSE);
    			mMSG_send(uiMsgQ, SYS_MSG_ID, SXIM_EXIT, 0xffff, SYS_FOREVER);
				MSG_send(uiMsgQ, msgIN, SYS_FOREVER);    
				return C_NULL;
			}
		}
    }
    else if(KBD_MSG_ID == id)
    {
    	switch(d1)
    	{
		case KEY_SELECT:
			mMENU_action(menu, MENU_SELECT);
			pXim = (st_XIMENU*)mMENU_getObj(menu);
			if(pXim) _ximAction(actvItem, pXim);
			mMENU_action(menu, MENU_CLOSE);
	    	return C_NULL;
		
		case KEY_UP:
			mMENU_action(menu, MENU_2PREV);
			return C_XIM;
			
		case KEY_DOWN:	
			mMENU_action(menu, MENU_2NEXT);
			return C_XIM;
		
		case KEY_FORWARD:	
		case KEY_REWIND:
		case KEY_BACK:
			mMENU_action(menu, MENU_CLOSE);
			mMSG_send(uiMsgQ, SYS_MSG_ID, SXIM_EXIT, 0xffff, SYS_FOREVER);
			return C_NULL;
		}
    }
    else if (TMR_MSG_ID == id)
    {
    	switch(d1)
    	{
    		case TTXTSCROLL: return C_XIM;
    	}
    }
   	
   	// Pass the rest of the message to UI_main.
	MSG_send(uiMsgQ, msgIN, SYS_FOREVER);    
	 
    return C_XIM;
}

#define XIM_ITEM_HEADER_LEN 6
#pragma CODE_SECTION(UI_removeXIM, ".sram3_resident")
///
/// Function removes specified XIM item from XIM buffer. 
///
/// @param pXIMbuf
///			XIM data buffer.
/// @param item
///			item specifier.
///
void UI_removeXIM(	int * pXIMbuf, int item )
{
	int * 	pData;
	int		len, tmp, itemNum;
	ULONG	dptr;
	
	len = *pXIMbuf;
	
	if(len == 0) return;
	else
	{	
		/* Get itemNum. */
		itemNum = pXIMbuf[1] & 0x007F;
	
		if(itemNum <= item) return;
		
		/* Decrease item number. */
		pXIMbuf[1] = itemNum - 1;
		
		if(pXIMbuf[1] == 0)
		{		
			pXIMbuf[0] = 0;
			return;
		}
			
		/* Adjustify pDspData and pActionData for all items */
		
		/* Points to first XIM item data pointer. */
		pData = pXIMbuf + 4;
		
		for( tmp = 0; tmp < itemNum; tmp++ )
		{	
			dptr = ((unsigned long)(*pData)<<16)|((unsigned short)*(pData+1));
			
			/* If NULL, no data associated. */
			if(dptr)
			{			
				dptr -= XIM_ITEM_HEADER_LEN;
		
				*pData++ = dptr >> 16;
			
				*pData++ = dptr & 0xFFFF;
			}
			else pData += 2;
			
	
			dptr = ((unsigned long)(*pData)<<16)|((unsigned short)*(pData+1));
			
			/* If NULL, no data associated. */
			if(dptr)
			{			
				dptr -= XIM_ITEM_HEADER_LEN;
		
				*pData++ = dptr >> 16;
			
				*pData++ = dptr & 0xFFFF;
			}
			else pData += 2;
		
			/* Points to next XIM item. */
			pData += 2;
		}
		
		
		/* Release removed item header. */
		pData = pXIMbuf + 2 + (item*XIM_ITEM_HEADER_LEN);
		
		memmove(	pData, 
					pData + XIM_ITEM_HEADER_LEN, 
					len - ((item+1)*XIM_ITEM_HEADER_LEN) - 2 );
	}
	
	/* Update XIM data len. */
	pXIMbuf[0] = len - XIM_ITEM_HEADER_LEN;
}

#pragma CODE_SECTION(UI_addXIM, ".sram3_resident")
///
/// Function adds specified XIM tem to XIM buffer. It is the caller's 
/// responsibility to make sure XIM buffer is big enough.
/// @param pXIMbuf
///			XIM data buffer.
/// @param pXIM_DEF
///			XIM definition data pointer.
/// @param position
///			position specifier, if == -1, add it one item before EXIT.
///
void UI_addXIM(	int * pXIMbuf, long pXIM_DEF, int position )
{
	int * 	pData;
	int *	pStart;
	int		len, tmp, itemNum;
	ULONG	dptr;
	
	len = *pXIMbuf;
	
	if(len == 0) pStart = pXIMbuf;
	else
	{	
		/* Get itemNum. */
		itemNum = pXIMbuf[1] & 0x007F;
	
		/* Increase item number. */
		pXIMbuf[1] = itemNum + 1;
		
		if(position == -1)
		{		
			position = itemNum - 1;
		}
			
		/* Adjustify pDspData and pActionData for all items */
		
		/* Points to first XIM item data pointer. */
		pData = pXIMbuf + 4;
		
		for( tmp = 0; tmp < itemNum; tmp++ )
		{	
			dptr = ((unsigned long)(*pData)<<16)|((unsigned short)*(pData+1));
			
			/* If NULL, no data associated. */
			if(dptr)
			{			
				dptr += XIM_ITEM_HEADER_LEN;
		
				*pData++ = dptr >> 16;
			
				*pData++ = dptr & 0xFFFF;
			}
			else pData += 2;
			
	
			dptr = ((unsigned long)(*pData)<<16)|((unsigned short)*(pData+1));
			
			/* If NULL, no data associated. */
			if(dptr)
			{			
				dptr += XIM_ITEM_HEADER_LEN;
		
				*pData++ = dptr >> 16;
			
				*pData++ = dptr & 0xFFFF;
			}
			else pData += 2;
		
			/* Points to next XIM item. */
			pData += 2;
		}
		
		
		/* Make room for new item header. */
		pStart =
		pData = pXIMbuf + 2 + (position*XIM_ITEM_HEADER_LEN);
		
		memmove(	pData + XIM_ITEM_HEADER_LEN, 
					pData, 
					len - (position*XIM_ITEM_HEADER_LEN) - 2 );
	}
	
	/* Set up pointer to where dspData starts. */
	pData = pXIMbuf + len + XIM_ITEM_HEADER_LEN;
	
	
	/* Insert new header. */
	GEN_readXdata(pXIM_DEF, (USHORT *)pStart, XIM_ITEM_HEADER_LEN);
	
	/* Preserve pDspData, then modify it. */
	dptr = (((unsigned long)pStart[2])<<16)|(unsigned short)pStart[3];
	
	pStart[2] = 0;
	//pStart[3] = (int)pData;
	pStart[3] = (int)(pData - pXIMbuf);
	
	/* Load dspData. */
	GEN_readXdata(dptr, (USHORT *)&tmp, 1);
	
	GEN_readXdata(dptr, (USHORT *)pData, tmp + 1);
	
	/* Set up pointer to where actionData starts. */
	pData += (tmp + 1);
	
	len += (tmp + 1);
	
	/* Preserve pActionData, then modify it. */
	dptr = ((unsigned long)pStart[4]<<16)|(unsigned short)pStart[5];
	
	if(dptr)
	{	
		pStart[4] = 0;
		//pStart[5] = (int)pData;
		pStart[5] = (int)(pData - pXIMbuf);
		
		/* Load actionData. */
		GEN_readXdata(dptr, (USHORT *)&tmp, 1);
		
		GEN_readXdata(dptr, (USHORT *)pData, tmp + 1);
		
		len += (tmp + 1);
	}
	
	/* Update XIM data len. */
	pXIMbuf[0] = len + XIM_ITEM_HEADER_LEN;
}


#pragma CODE_SECTION(_ximAction, ".sram3_resident")
// Function fetches XIM ID and sends message back to initiator. Real XIM
// function will then be carried out at the position where XIM got 
// called, except for generic ones such as "EXIT" etc.
static void _ximAction( UINT selectedItem, st_XIMENU * pXim )
{
	ULONG				dptr;
	int					tmp;

	/* Locate XIM header. */
	dptr = pXim->dptr + selectedItem*6 + 2;
		
	/* Fetch action type/ID. */
	GEN_readXdata(dptr, (USHORT *)&tmp, 1);	
	
	// Default to send message out to UI, where XIM message will 
	// be picked up and interpreted.
	mMSG_send(uiMsgQ, SYS_MSG_ID, SXIM_EXIT, tmp, SYS_FOREVER);
}			


#pragma CODE_SECTION(_loadXIMmenu, ".sram3_resident")
// Function sets up XIM menu buffer.
void _loadXIMmenu( ULONG tmpltStart )
{
	UINT * 		pD = &MENU_buf[0];
	UINT		topItem = 0;
	
	while(actvItem>=XIM_MAXITEMPERSCREEN) 
	{
		topItem++;
		actvItem--;
	}

	*pD++ = DP_XIMTXT;
	*pD++ = actvItem; 					//	actvItem
	*pD++ = topItem;					//	topItem
	*pD++ = (UINT)(tmpltStart >> 16); 
	*pD++ = (UINT)(tmpltStart & 0xFFFF);// XIM data pointer
	*pD   = (UINT)&actvItem;
}				

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
