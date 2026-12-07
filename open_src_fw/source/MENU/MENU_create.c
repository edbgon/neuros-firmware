/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to create menu handle.
///
/// <B>REVISION</B>
/// @li 10/26/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/30/2004 M.GAO	<br>
///		Added media format display in play menu.
/// @li 03/29/2004 M.GAO	<br>
///		Added DJ menu support.
/// @li 06/01/2004 M.GAO	<br>
///		Added SRAM data pointer assertion.

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "menu.h"
#include "menu_assert.h"
#include "../timer/timer.h"
#include "../ui/ui.h"
#include "../audio/audio.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
#define MENU_DLMT_BRUSHCLR	3
#define MENU_DLMT_LEFTx 	0
#define MENU_DLMT_LEFTy 	13
#define MENU_DLMT_RIGHTx 	127
#define MENU_DLMT_RIGHTy 	14

static void _loadTmplt(st_MENUTMPLT *, DISPPATTERN, void *);
static void _loadListmenuTmplt(st_MENUTMPLT *, void *);
static void _loadMsgboxTmplt(st_MENUTMPLT *, void *);
static void _loadVolumeTmplt(st_MENUTMPLT *, void *);
static void _loadMyfiChannelTmplt(st_MENUTMPLT *, void *);
static void _loadXimTmplt(st_MENUTMPLT *, void *);
static void _loadPlayerTmplt(st_MENUTMPLT *, void *);
static void _loadRecorderTmplt(st_MENUTMPLT *, void *);
static void _loadRecorderDoneTmplt(st_MENUTMPLT *, void *);
static void _loadHisiTmplt(st_MENUTMPLT *, void *);
static void _loadHisiDoneTmplt(st_MENUTMPLT *, void *);
static void _loadContrastTmplt(st_MENUTMPLT *, void *);
static void _loadEqTmplt(st_MENUTMPLT *, void *);
static void _loadDatetimeTmplt(st_MENUTMPLT *, void *);
static void _loadMyfiGainTmplt(st_MENUTMPLT *, void *);
static void _loadDjTmplt(st_MENUTMPLT *, void *);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(MENU_create, ".menu_code")
///
/// Function creates a menu handle.
/// 
HMENU MENU_create( void * pData )
{	
	DISPPATTERN 	ePttn;
	st_MENUTMPLT * 	pTmplt;	
	st_MENU_REGIST *pReg;
	HMENU			menu;
	UINT *			pD;

	pD = (UINT *)pData;
	ePttn = (DISPPATTERN)*pD++;
	
	menu = ++Menu.level;
	if(menu >= MENU_MAXMENU) return INVALID_MENU_HDL;

	pReg = &MENU_regist[menu];
	pTmplt = &pReg->tmplt;
	pTmplt->sbar = INVALID_SBAR_HDL;


 	_loadTmplt(pTmplt, ePttn, pD);
	
	if(Menu.level != 0 )
	{
		/* Preserve previous leveled display. */
		pReg--;	
#ifndef LCD_USEXDATA
		/* Buffered data into SRAM. */	
		pD = (UINT *)LCD_rdRect(&pReg->tmplt.rect, NULL);
		if(!pData) pReg->dptr = 0;
		else
		{
			pReg->dptr = GEN_malloc(*pD + 1);
			MENU_assert(pReg->dptr != 0, MENU_CREATE);
			GEN_wrSRAM(pReg->dptr, (unsigned short *)pD, *pD + 1);
			free(pD);
		}	
#else
		pReg->dptr = (USHORT*)LCD_rdRect(&pReg->tmplt.rect, NULL);
#endif
	}

	LCD_OVLPENABLE(pTmplt);

	/* Clear the entrire MENU display area. */
	LCD_setBrush(NULL);
	LCD_setPen(NULL);	
	LCD_drawRect(&pTmplt->rect);
		
	pTmplt->create(menu);
	
	if(MENU_NOTASSERTED())
		MENU__refresh(menu);
	
	return MENU__createHdl(menu);
}


#pragma CODE_SECTION(MENU__create, ".menu_code")
///
/// Function creates a the generic menu.
/// 
/// @param menu
///			Active menu handle.
/// 
void MENU__create( HMENU menu )
{	
	st_MENUTMPLT * 	pTmplt;
	st_FIELD *		pFld;
	st_BRUSH		brush;
	st_RECT			rect = {{MENU_DLMT_LEFTx, 	MENU_DLMT_LEFTy},
							{MENU_DLMT_RIGHTx, 	MENU_DLMT_RIGHTy}};
	UINT			len, ii;	

	unsigned char * pC;
	unsigned char 	title[32];	// Title should not exceed 32 chars.
	
	pTmplt = &MENU_regist[menu].tmplt;
	
	brush.clr = MENU_DLMT_BRUSHCLR;
	LCD_setBrush(&brush);
	LCD_drawRect(&rect);
		
	pFld = &pTmplt->fld[0];

	// Check to capitalize the title.
	len = GEN_readXstr(pFld->dptr,	(USHORT*)title, 32);
	len = GEN_strUnpack((UINT16*)title, len);

	pC = &title[0];
	while(len--)
	{	
		*pC = toupper(*pC);
		pC++;
	}

	pFld->dptr = (long)title;
	
	for( ii = 0; ii < pTmplt->fldNum; ii++)	LCD_printFld(pFld++, NULL);

}


#pragma CODE_SECTION(_loadTmplt, ".menu_code")
// Function loads the template per to the display pattern. This function needs
// to be supported by the user interface.
static void _loadTmplt(st_MENUTMPLT* pTmplt, DISPPATTERN ePttn, void * pData ) 
{
	ULONG		dptr;
	UINT		ii;

	/* Fetch table start address. */
	dptr = (ULONG)TMPLT_TABLE;
	
	/* Load template start address. */
	GEN_readXdata((ULONG)(dptr + (ePttn<<1)), (USHORT *)&dptr, 2);
	
	/* Load MENU creation function. */
	GEN_readXdata(dptr, (USHORT *)&pTmplt->create, 2);
	
	dptr += 2;
	
	/* Load MENU action function. */
	GEN_readXdata(dptr, (USHORT *)&pTmplt->action, 2);
	
	dptr += 2;

	/* Load number of fields in current template. */
	GEN_readXdata(dptr++, (USHORT *)&pTmplt->fldNum, 1);	
	
	/* Load displayed fields number in current template. */
	GEN_readXdata(dptr++, (USHORT *)&ii, 1);	
	
	/* Read template envelope. */
	GEN_readXdata(dptr, (USHORT *)&pTmplt->rect, sizeof(st_RECT) );
	
	dptr += sizeof(st_RECT);
	
	/* Read template fields. */
	if(pTmplt->fldNum)
	{		
		/* Load field templates if field num is non-zero. */
		GEN_readXdata(dptr, (USHORT *)pTmplt->fld, sizeof(st_FIELD) * pTmplt->fldNum );
	}
	
	/* Reset field num to the one that is going to be displayed. */
	pTmplt->fldNum = ii;	
	
	pTmplt->pattern = ePttn;	
	
	/* Set up pattern dependent data. */
	switch ( ePttn ) 
	{
		case DP_HISI:
			_loadHisiTmplt(pTmplt, pData);			break;
		case DP_HISIDONE:
			_loadHisiDoneTmplt(pTmplt, pData);		break;
		case DP_LISTMENU:
			_loadListmenuTmplt(pTmplt, pData);		break;
		case DP_MSGBOX:
			_loadMsgboxTmplt(pTmplt, pData);		break;
		case DP_RECORDER:
			_loadRecorderTmplt(pTmplt, pData);		break;
		case DP_RECORDERDONE:
			_loadRecorderDoneTmplt(pTmplt, pData);	break;
		case DP_VOLUME:
			_loadVolumeTmplt(pTmplt, pData);		break;
		case DP_XIMTXT:
			_loadXimTmplt(pTmplt, pData);			break;
		case DP_PLAYER:
			_loadPlayerTmplt(pTmplt, pData);		break;
		case DP_CONTRAST:
			_loadContrastTmplt(pTmplt, pData);		break;
		case DP_EQ:
			_loadEqTmplt(pTmplt, pData);			break;
		case DP_DATETIME:
			_loadDatetimeTmplt(pTmplt, pData);		break;
		case DP_MYFICHANNEL:
			_loadMyfiChannelTmplt(pTmplt, pData);	break;
		case DP_MYFIGAIN:
			_loadMyfiGainTmplt(pTmplt, pData);		break;
		#ifdef DJ_SUPPORT
		case DP_DJ:
			_loadDjTmplt(pTmplt, pData);			break;
		#endif
	}
}

#pragma CODE_SECTION(_loadEqTmplt, ".menu_code")
static void _loadEqTmplt(st_MENUTMPLT * pTmplt, void * pData)
{
		// pData structure
		//  0:		current EQ selection.
		//	1:		EQ value buffer pointer.
		st_EQMENU * pEqMenu;
		
		pEqMenu = (st_EQMENU*)&pTmplt->share;
		
		pEqMenu->curEqIdx  = (int)(*((UINT *)pData));	
		pEqMenu->pEq       = (int *)(*((UINT *)pData+1));	
		pEqMenu->curBarIdx = 0;
}


#pragma CODE_SECTION(_loadContrastTmplt, ".menu_code")
static void _loadContrastTmplt(st_MENUTMPLT * pTmplt, void * pData)
{
		// pData structure
		// 0:		contrast value.
		//	1:		contrast value pointer.
		st_CONTRAST * 	pCont;
		pCont = (st_CONTRAST*)&pTmplt->share;
		
		// Read value pointer.
		pCont->pContrast = (int *)(*((UINT *)pData));		
		pCont->contrast  = *(pCont->pContrast);
}


#pragma CODE_SECTION(_loadListmenuTmplt, ".menu_code")
static void _loadListmenuTmplt(st_MENUTMPLT * pTmplt, void * pData)
{
			st_RECT *		pRect;
			st_RECT *		pRect2;
			ULONG			dptr;
			UINT			ii;
			st_LISTMENU * 	pList;
			// pData structure.
			// 0: 		itemNum
			// 1:		actvItem
			// 2:		topItem
			// 3:		itemIcon
			// 4, 5:	PF_GETDPTR
			// 6, 7:	GETDPTR controls
			// 8:		pValue 
			pList = (st_LISTMENU*)&pTmplt->share;
			
			pList->itemNum = *((UINT *)pData);			
			pList->actvItem = *((UINT *)pData + 1);;	
			pList->topItem = *((UINT *)pData + 2);			
			pList->itemicon = *((UINT *)pData + 3);
	
			/* Read getDptr. */
			dptr = *((UINT *)pData + 4);			
			dptr <<= 16;			
			dptr |= *((UINT *)pData + 5);
			
			pList->getDptr = (PF_GETDPTR)dptr;
			
			/* read getDptr controls. */
			dptr = *((UINT *)pData + 6);			
			dptr <<= 16;			
			dptr |= *((UINT *)pData + 7);
			
			pList->getDptrCtl = dptr;
			
			/* Read value pointer. */
			pList->pValue = (UINT *)(*((UINT *)pData + 8));
			MENU_assert((UINT)pList->pValue, MENU__LOADLISTMENUTMPLT);
			
			/* Read pActvItem. */
			pList->pActvItem = (UINT *)(*((UINT *)pData + 9));
			//MENU_assert((UINT)pList->pActvItem, MENU__LOADLISTMENUTMPLT2);
			if(pList->pActvItem == NULL)
			{
				static UINT actvItem;
				pList->pActvItem = &actvItem;
			}			
			
			pList->btmItem = ( (pList->itemNum - 1) > MENU_MAXITEMPERSCREEN )?
					pList->topItem + MENU_MAXITEMPERSCREEN - 1 : 
					pList->itemNum - 1;					
			
			/* Set up menu display rectangle. */
			/* Check to see if scroll bar is present, set offset. */
			ii = ((pList->itemNum-1)>MENU_MAXITEMPERSCREEN)? SB_DEFAULTWIDTH + 1 : 0;
			pRect  = &pList->rect;
			pRect2 = &pTmplt->rect;
			
			pRect->ul.x = 0;
			pRect->ul.y = pRect2->ul.y + 16;
			pRect->br.x = pRect2->br.x - ii;
			pRect->br.y = pRect2->br.y - 1;
}

#pragma CODE_SECTION(_loadMsgboxTmplt, ".msgbox_code")
static void _loadMsgboxTmplt(st_MENUTMPLT * pTmplt, void * pData)
{
			st_FIELD * 		pFld;
			USHORT			ii;
			ULONG			ulTmp;
			st_MSGBOX * 	pMbx;			
			// pData structure.
			// 0: message box template ID, which references a pointer to
			//		0,1: title
			//		2,3: icon
			//		4,5: text
			//		6:	 button enumeration
			//		7:	 autoback control timer.
	
			pMbx = (st_MSGBOX*)&pTmplt->share;
			
			// Get tmplt pointer.
			GEN_readXdata((ULONG)MSGBX_TABLE+(*(UINT*)pData)*2, (USHORT *)&ulTmp, 2);
			
			/* Points to title field. */
			pFld = &pTmplt->fld[0];
			for(ii = 0; ii < 3; ii++)
			{			
				GEN_readXdata(ulTmp, (USHORT*)&pFld->dptr, 2);
				ulTmp += 2;
				pFld++;
			}
			
			GEN_readXdata(ulTmp++, (USHORT*)&pMbx->button, 1);
			GEN_readXdata(ulTmp, (USHORT*)&ii, 1);
			if(ii) TMR_create(TMR_MSGBOXCANCEL, ii, TMSGBOX_CANCEL, 0, NO_RELOAD);

			switch(pMbx->button)
			{			
   			case MBX_BTN_NULL:
				// Special NULL message box.
				// pTmplt->fld[0].dptr points to menu tmplt.
				break;

			case MBX_BTN_OK:				
				pMbx->value = 0;				
				pFld = &pTmplt->fld[5];
				pFld->dptr = (long)mbx_btn_ok;
				break;
	
			case MBX_BTN_OKCANCEL:
				pMbx->value = 1;
				pFld = &pTmplt->fld[4];
				pFld->dptr = (long)mbx_btn_ok;
				pFld++;
				pFld->dptr = (long)mbx_btn_cancel;
				break;
			
			case MBX_BTN_YESNO:
				pMbx->value = 1;
				pFld = &pTmplt->fld[4];
				pFld->dptr = (long)mbx_btn_yes;
				pFld++;
				pFld->dptr = (long)mbx_btn_no;
				break;
	
			case MBX_BTN_PCCANCEL:
				pMbx->value = 1;
				pFld = &pTmplt->fld[4];
				pFld->dptr = (long)mbx_btn_pcdelete;
				pFld++;
				pFld->dptr = (long)mbx_btn_cancel;
				break;
	
			case MBX_BTN_NEUROSCANCELPC:
				pMbx->value = 1;
				pFld = &pTmplt->fld[3];
				pFld->dptr = (long)mbx_btn_neuros;
				pFld++;
				pFld->dptr = (long)mbx_btn_cancel;
				pFld++;
				pFld->dptr = (long)mbx_btn_pcdelete;
				break;
			}		
}


#pragma CODE_SECTION(_loadMyfiGainTmplt, ".myfimenu_code")
static void _loadMyfiGainTmplt(st_MENUTMPLT * pTmplt, void * pData)
{
			st_MYFIGAINMENU * pGainMenu;
			// pData structure.
			// 0:		pGain
			// 1:		maximum gain.
			// 2:		minimum gain.
			pGainMenu = (st_MYFIGAINMENU*)&pTmplt->share;	
			
			pGainMenu->pGain = (int *)(*(UINT*)pData);
			pGainMenu->maxGain = *((int*)pData + 1);
			pGainMenu->minGain = *((int*)pData + 2);
}


#pragma CODE_SECTION(_loadVolumeTmplt, ".volume_code")
static void _loadVolumeTmplt(st_MENUTMPLT * pTmplt, void * pData)
{
			st_VOLUMEMENU * pVolMenu;
			// pData structure.
			// 0:		pVolume
			// 1:		maximum volume.
			pVolMenu = (st_VOLUMEMENU*)&pTmplt->share;	
			
			pVolMenu->pVolume = (int *)(*(UINT*)pData);
			pVolMenu->maxVolume = *((UINT*)pData + 1);
}


#pragma CODE_SECTION(_loadMyfiChannelTmplt, ".myfichannel_code")
static void _loadMyfiChannelTmplt(st_MENUTMPLT * pTmplt, void * pData)
{
			st_MYFICHANNELMENU * pChannelMenu;
			// pData structure.
			// 0:		pChannel
			// 1:		maximum channel.
			// 2:		minimum channel.
			pChannelMenu = (st_MYFICHANNELMENU*)&pTmplt->share;	
			
			pChannelMenu->pChannel = (int *)(*(UINT*)pData);
			pChannelMenu->maxChannel = *((UINT*)pData + 1);
			pChannelMenu->minChannel = *((UINT*)pData + 2);
}


#pragma CODE_SECTION(_loadXimTmplt, ".xim_code")
static void _loadXimTmplt(st_MENUTMPLT * pTmplt, void * pData)
{
			ULONG		dptr;
			st_XIMENU * pXim;
					
			// pData structure.
			// 0:		actvItem
			// 1:		topItem
			// 2, 3:	XIM data pointer 
			// 4:		pValue.
			pXim = (st_XIMENU*)&pTmplt->share;	
			
			pXim->actvItem = *((UINT *)pData);	
			pXim->topItem = *((UINT *)pData + 1);
	
			/* Read XIM data pointer. */
			dptr = *((UINT *)pData + 2);			
			dptr <<= 16;			
			dptr |= *((UINT *)pData + 3);			
			pXim->dptr = dptr;
			
			// pValue pointer.
			pXim->pValue = (UINT*)(*((UINT *)pData + 4));
			
			/* Skip the reserved word. */
			dptr++;
	
			/* Read XIM itemNum. */
			GEN_readXdata(dptr, (USHORT *)&pXim->itemNum, 1);	
			
			// Adjust actvItem and topItem.
			if( pXim->actvItem + pXim->topItem > pXim->itemNum )
			{
				pXim->topItem =
				pXim->actvItem = 0;
			}
			
			pXim->btmItem = (pXim->itemNum > XIM_MAXITEMPERSCREEN )?
					pXim->topItem + XIM_MAXITEMPERSCREEN - 1 : pXim->itemNum - 1;
	
			/* Set up XIM display rectangle. */
			pXim->rect.ul.x = pTmplt->rect.ul.x + SHADOW_BGD_SPACE;			
			pXim->rect.ul.y = pTmplt->rect.ul.y + SHADOW_BGD_SPACE + 2;			
			pXim->rect.br.x = pTmplt->rect.br.x - SHADOW_BGD_SPACE - 
							SHADOW_WIDTH - SHADOW_SPACE;			
			pXim->rect.br.y = pTmplt->rect.br.y - SHADOW_BGD_SPACE - 
							SHADOW_WIDTH - SHADOW_SPACE;

			// Automatically adjust the XIM template based on item number.
			if(pXim->itemNum < XIM_MAXITEMPERSCREEN)
			{
				st_RECT * 	pRect;
				int			brYoffset;
				
	 			brYoffset = 16 *(XIM_MAXITEMPERSCREEN - pXim->itemNum);
				
				pRect = &pTmplt->rect;
				pRect->ul.y += brYoffset/2;
				pRect->br.y -= brYoffset/2;
				
				pRect = &pXim->rect;
				pRect->ul.y += brYoffset/2;
				pRect->br.y -= brYoffset/2;
			}
}

//#pragma CODE_SECTION(_loadPlayerTmplt, ".play_code")
#pragma CODE_SECTION(_loadPlayerTmplt, ".sram3_resident")
static void _loadPlayerTmplt(st_MENUTMPLT * pTmplt, void * pData)
{
			st_FIELD * 		pFld;
			UINT			ii;
			st_PLAYMENU * 	pPlay;
			// pData structure.
			// 0,1: 	artist display data pointer.
			// 2,3:		title display data pointer.
			// 4,5:		album display data pointer.
			// 6,7:		bps display data pointer.
			// 8,9:		genre/playlist display data pointer.
			// 10,11:	total time in seconds.
			// 12:		repeat control.
			// 13:		shuffle mode control.
			// 14:		media format.
			// 14:		A/B repeat control.
			pPlay = (st_PLAYMENU*)&pTmplt->share;	
			
			/* Points to artist field. */
			pFld = &pTmplt->fld[2];			
			pFld->dptr = (long)(*((UINT*)pData))<<16;			
			pFld->dptr|= (long)(*((UINT*)pData+1));			
			pFld++;
			
			pFld->dptr = (long)(*((UINT*)pData+2))<<16;			
			pFld->dptr|= (long)(*((UINT*)pData+3));			
			pFld++;
			
			pFld->dptr = (long)(*((UINT*)pData+4))<<16;			
			pFld->dptr|= (long)(*((UINT*)pData+5));			
			pFld += 3;
			
			pFld->dptr = (*((UINT*)pData + 13) == 1)?
							(long)text_sequentialCAP : (long)text_randomCAP;	
			pFld++;
			
			pFld->dptr = (long)(*((UINT*)pData+6))<<16;			
			pFld->dptr|= (long)(*((UINT*)pData+7));			
	
			/* Point to genre_playlist field. */
			pFld = &pTmplt->fld[12]; 
			pFld->dptr = (long)(*((UINT*)pData+8))<<16;			
			pFld->dptr|= (long)(*((UINT*)pData+9));			
			
			pPlay->time = (long)(*((UINT*)pData+10))<<16;			
			pPlay->time|= (long)(*((UINT*)pData+11));
	
			/* Point to repeat icon field. */
			pFld = &pTmplt->fld[11]; 
					
			ii = *((UINT*)pData + 12);
			if( ii == 1) 	 pFld->dptr = (long)graf_icon_repeatoff;
			else if(ii == 2) pFld->dptr = (long)graf_icon_repeatone;
			else 			 pFld->dptr = (long)graf_icon_repeatall;
			
			/* Point to format field. */
			pFld = &pTmplt->fld[13];
			switch(*((UINT*)pData + 14))
			{
				case AF_MP3: pFld->dptr = (long)strMP3EXT+1;	break;
				case AF_WMA: pFld->dptr = (long)strWMAEXT+1;	break;
				case AF_WAV: pFld->dptr = (long)strWAVEXT+1;	break;
				case AF_OGG: pFld->dptr = (long)strOGGEXT+1;	break;
				case AF_FLAC: pFld->dptr = (long)strFLACEXT+1;	break;
			}
			
			#ifdef DJ_SUPPORT
			/* Point to A/B field. */
			pFld = &pTmplt->fld[16];
			if(*((UINT*)pData + 15)) pFld->dptr = (ULONG)text_ab;
			else                     pFld->dptr = (ULONG)text_null;
			#endif
}


#pragma CODE_SECTION(_loadRecorderTmplt, ".record_code")
#include "../encoder/encoder.h"
static void _loadRecorderTmplt(st_MENUTMPLT * pTmplt, void * pData)
{
			st_FIELD * 		pFld;
			// pData structure.
			// 0: 	file name data pointer.
			// 1:	source.
			
			// Points to file name field. 
			pFld = &pTmplt->fld[1];
			pFld->dptr = (long)(*((UINT*)pData));
			
			pFld++;
			     if( *((UINT*)pData + 1 ) == ES_MIC )	pFld->dptr = (long)text_mic;			
			else if( *((UINT*)pData + 1 ) == ES_RADIO ) pFld->dptr = (long)text_FM;
			else 										pFld->dptr = (long)text_line;
}	


#pragma CODE_SECTION(_loadRecorderDoneTmplt, ".recorddone_code")
#include "../encoder/encoder.h"
static void _loadRecorderDoneTmplt(st_MENUTMPLT * pTmplt, void * pData)
{
			st_FIELD * 		pFld;
			// pData structure.
			// 0: 	file name data pointer.
			// 1:	source.
			
			// Points to file name field. 
			pFld = &pTmplt->fld[1];
			pFld->dptr = (long)(*((UINT*)pData));
			
			pFld++;
			     if( *((UINT*)pData + 1 ) == ES_MIC )	pFld->dptr = (long)text_mic;			
			else if( *((UINT*)pData + 1 ) == ES_RADIO ) pFld->dptr = (long)text_FM;
			else 										pFld->dptr = (long)text_line;
}	


#pragma CODE_SECTION(_loadHisiTmplt, ".hisi_code")
static void _loadHisiTmplt(st_MENUTMPLT * pTmplt, void * pData)
{
			st_FIELD * 		pFld;
			// pData structure.
			// 0: 	file name data pointer.
			// 1:	source.
					
			// Points to file name field.
			pFld = &pTmplt->fld[1];
			pFld->dptr = (long)(*((UINT*)pData));
			
			pFld++;
			     if( *((UINT*)pData + 1 ) == ES_MIC )	pFld->dptr = (long)text_mic;			
			else if( *((UINT*)pData + 1 ) == ES_RADIO ) pFld->dptr = (long)text_FM;
			else 										pFld->dptr = (long)text_line;
}


#pragma CODE_SECTION(_loadHisiDoneTmplt, ".hisidone_code")
static void _loadHisiDoneTmplt(st_MENUTMPLT * pTmplt, void * pData)
{
			st_FIELD * 		pFld;
			// pData structure.
			// 0: 	file name data pointer.
		
			// Points to file name field.
			pFld = &pTmplt->fld[1];
			pFld->dptr = (long)(*((UINT*)pData));
}

#pragma CODE_SECTION(_loadDatetimeTmplt, ".datetime_code")
static void _loadDatetimeTmplt(st_MENUTMPLT * pTmplt, void * pData)
{		
		// pData structure
		// 0:		month.
		// 1:		day.
		// 2:		year.
		// 3:		hour.
		// 4:		minute.
		// 5:		am/pm.
		// 6:		actvItem;
		st_DATETIMEMENU * pDT;
		
		pDT = (st_DATETIMEMENU*)&pTmplt->share;	
		
		pDT->month = *((UINT *)pData);		
		pDT->day = *((UINT *)pData + 1);		
		pDT->year = *((UINT *)pData + 2);		
		pDT->hour = *((UINT *)pData + 3);		
		pDT->minute = *((UINT *)pData + 4);		
		pDT->am = *((UINT *)pData + 5);
		pDT->actvItem = *((UINT *)pData + 6);
}

#ifdef DJ_SUPPORT
#pragma CODE_SECTION(_loadDjTmplt, ".djmenu_code")
static void _loadDjTmplt(st_MENUTMPLT * pTmplt, void * pData)
{
			st_DJMENU * pDjMenu;
			// pData structure.
			// 0:		pDjSpeed
			// 1:		maximum speed.
			// 2:		minimum speed.
			pDjMenu = (st_DJMENU*)&pTmplt->share;	
			
			pDjMenu->pSpeed   = (int *)(*(UINT*)pData);
			pDjMenu->maxSpeed = *((int*)pData + 1);
			pDjMenu->minSpeed = *((int*)pData + 2);
			pDjMenu->normalSpeed = *((int*)pData + 3);
			pDjMenu->pActvItem   = (int *)(*((UINT*)pData + 4));
}
#endif

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
