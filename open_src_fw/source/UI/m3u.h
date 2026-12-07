/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2004 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// Neuros m3u playlist support module C header file.
///
/// <B>REVISION</B>
/// @li 04/27/2004 M.GAO	<br>
///     Initial creation.
///

#ifndef M3U__H
#define M3U__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"

/*-- SHARED DEFINITIONS -----------------------------------------------------*/
#define NM3U_HEADER_FOOTER_LEN 8

#define NM3U_NEW_ENTRY_HI 	(('#'<<8)|'#')
#define NM3U_NEW_ENTRY_LO 	(('!'<<8)|'!')
#define NM3U_NEW_ENTRY		(((ULONG)NM3U_NEW_ENTRY_HI<<16)|NM3U_NEW_ENTRY_HI)
#define NM3U_DELETED_ENTRY	(((ULONG)NM3U_NEW_ENTRY_HI<<16)|NM3U_NEW_ENTRY_LO)

#define NM3U_FOOTER_HI 	NM3U_NEW_ENTRY_HI
#define NM3U_FOOTER_LO 	NM3U_NEW_ENTRY_LO
#define NM3U_FOOTER		(((ULONG)NM3U_FOOTER_HI<<16)|NM3U_FOOTER_HI)

#define NM3U_TITLE			(((ULONG)'#'<<24)|((ULONG)'T'<<16)|('I'<<8)|'T')
#define NM3U_ARTIST			(((ULONG)'#'<<24)|((ULONG)'A'<<16)|('R'<<8)|'T')
#define NM3U_ALBUM			(((ULONG)'#'<<24)|((ULONG)'A'<<16)|('L'<<8)|'B')
#define NM3U_GENRE			(((ULONG)'#'<<24)|((ULONG)'G'<<16)|('E'<<8)|'N')
#define NM3U_SIZE			(((ULONG)'#'<<24)|((ULONG)'S'<<16)|('I'<<8)|'Z')
#define NM3U_DURATION		(((ULONG)'#'<<24)|((ULONG)'D'<<16)|('U'<<8)|'R')
					
#define NM3U_HEADER_LEN	9	// Neuros m3u header length.

#define MAX_CONCURRENT_M3U		1
#define MAX_M3U_ENTRY_LEN		512
#define MAX_M3U_ENTRY_BUF_LEN	1024


///
/// Neuros M3U queue index header structure definition.
typedef struct 
{
	unsigned char id[3];	/// play queue index ID. "NEUROS".
	unsigned char ver[2];	/// play queue index version string. "x.yy"
	unsigned char dummy[2];	/// reserved, all zero.
	unsigned int  entryNum; /// entry number.
} st_QHEADER;


/*-- GLOBAL DATA OBJECT REFERENCE -------------------------------------------*/

/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/

#ifdef M3U_SUPPORT
void		UI_m3uInit(void);
int 		UI_m3uOpen(const char *, int);
void 		UI_m3uClose(int);
BOOL 		UI_m3uGet(int, unsigned short, char *, char *, char *, char *, char *, ULONG *, ULONG *);
BOOL 		UI_m3uPut(int, char *, char *, char *, char *, char *, ULONG, ULONG);
int 		UI_m3uActvItem(int);
int	*		UI_m3uActvItemPtr(int);
void		UI_m3uClear(int);
void		UI_m3uRemove(int, int);
int			UI_m3uEntryNum(int);
#else
#define 	UI_m3uInit()	;
#define 	UI_m3uOpen(x)	;
#define 	UI_m3uClose(x)	;
#define		UI_m3uGet(a, b, c, d, e, f, g, h, i, j)	;
#define 	UI_m3uPut(a, b, c, d, e, f, g, h, i)	;
#define		UI_m3uActvItem(x) ;
#define		UI_m3uActvItemPtr(x) 	;
#define		UI_m3uClear(a)			;
#define		UI_m3uRemove(a, b)		;
#define		UI_m3uEntryNum(x) 		;
#endif

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* M3U__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

