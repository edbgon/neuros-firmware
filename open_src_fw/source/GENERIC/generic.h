/*****************************************************************************
                           C   H E A D E R   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// Generic module C header file.
///
/// <B>REVISION</B>
/// @li 09/26/2003 M.GAO	<br>
///     Initial creation.
/// @li 02/09/2004 M.GAO	<br>
///		Added hex/ascii API function definitions.
/// @li 03/11/2004 M.GAO	<br>
///		Union IPROG code for MyFi and normal playback.
/// @li 03/29/2004 M.GAO	<br>
///		Added DJ support.

#ifndef GENERIC__H
#define GENERIC__H

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
extern "C" {
#endif

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../feature.h"


/*-- SHARED DEFINITIONS -----------------------------------------------------*/

#define SRAM_MEMSTART 		0x7A000L
#define SRAM_MEMLENGTH		0x05C00L	
#define DB_SRAM_BUF			0x7FC00L	// Reserved for DB.
#define M3U_SRAM_BUF		0x7FE00L	// Reserved for m3u playlist support.

///
/// Code section enumeration definitions. 
/// NOTE:This has to match definitions in GEN_load.asm.
typedef enum 
{
	SYNC_CODE,
	SYNC_CONST,
	USB_CODE,
	USB_CONST,
	DISKDB_CODE,
	DISKDB_CONST,
	MP3_CODE,
	MP3_CONST,
	PLAY_CODE,
	PLAY_IPROG_CODE,
	MYFI_IPROG_CODE,
	SLEEP_CODE,
	VOLUME_CODE,
	MYFICHANNEL_CODE,
	MSGBOX_CODE,
	XIM_CODE,	
	DBMENU_CODE,
	SMENU_CODE,
#ifdef SP_SUPPORT
	AUDIOMENU_CODE,
#endif
	AUTOSCAN_CODE,
	DECODER_CODE,
	RADIO_CODE,
	TUNER_CODE,
#ifdef WAV_SUPPORT
	WAV_CODE,
	WAV_CONST,
#endif
#ifdef WMA_SUPPORT
	WMA_CODE,
	WMA_CONST,
#endif
#ifdef OGG_SUPPORT
	OGG_CODE,
	OGG_CONST,
#endif
#ifdef FLAC_SUPPORT
	FLAC_CODE,
#endif
	ENCODER_CODE,
	ENCODERINIT_CODE,
	RECORD_CODE,
	RECORDDONE_CODE,
	HISI_CODE,
	HISIDONE_CODE,
	MPR_CODE,
	MPR_CONST,
	WAVR_CODE,	
	POWERUP_CODE,
	
	AUTOFF_CODE,
	BACKLIGHT_CODE,
	BKPKSWAP_CODE,
	CONTRAST_CODE,
	DATETIME_CODE,
	DBRECORDINFO_CODE,
	#ifdef DJ_SUPPORT
	DJMENU_CODE,
	#endif
	#ifdef M3U_SUPPORT
	PLAYQMENU_CODE,
	#endif
	EQMENU_CODE,
	HISIMENU_CODE,
	MAINMENU_CODE,
	MYFIMENU_CODE,
	PRESETREVIEW_CODE,
	PROPERTIES_CODE,
	RECQUALITY_CODE,
	REPEAT_CODE,
	SETTINGS_CODE,
	SHUFFLE_CODE,
	SYNCLOG_CODE,	
	
	DIAGNOSIS_CODE,
	DIAG_HDD_CODE,
	DIAG_NAND_CODE,
	Invalid_Code
} CODE_CONST;


///
/// Object ID enumerations. 
/// NOTE: THIS DEFINITION MUST MATCH THE ONE IN GEN_reinit.asm. 
typedef enum 
{
	SYNC_OBJ,
	USB_OBJ,
	DISKDB_OBJ,
	DB_OBJ,
	
	MP3_DECODER_OBJ,
	LCD_OBJ,
	MENU_OBJ,
	UI_OBJ,
	
	#ifdef WAV_SUPPORT
	WAV_DECODER_OBJ,
	#endif
	
	#ifdef WMA_SUPPORT
	WMA_DECODER_OBJ,
	#endif
	
	#ifdef OGG_SUPPORT
	OGG_DECODER_OBJ,
	#endif
	
	ENCODER_OBJ,
	MP3_ENCODER_OBJ,
	#ifdef WAV_SUPPORT
	WAV_ENCODER_OBJ,
	#endif
	
	Invalid_Object
	
} OBJ_ID;


/*-- FUNCTION PROTOTYPES ----------------------------------------------------*/
USHORT 			GEN_int2ASCII(ULONG, char *, BOOL, USHORT);
void 			GEN_zeroOut(UINT16 *, UINT16);
extern USHORT 	GEN_readXdata(ULONG, USHORT *, USHORT);
extern USHORT	GEN_readXstr(ULONG, USHORT *, USHORT);
extern USHORT	GEN_xStrLen(ULONG);
extern void		GEN_writeXdata(ULONG, USHORT *, USHORT);
extern void 	GEN_load(CODE_CONST);
extern void 	GEN_reinit(OBJ_ID);
extern void 	GEN_reboot(void);
extern void		GEN_getXgbl(void *, void *, int);
extern void 	GEN_getIgbl(void *, void *, int);
#define GEN_rdSRAM(dptr, p, num) GEN_readXdata(dptr, p, num)
#define GEN_wrSRAM(dptr, p, num) GEN_writeXdata(dptr, p, num)

extern void 	GEN_rdSRAMandDeinterleave(ULONG, USHORT *, USHORT);
USHORT			GEN_createTimeString(ULONG, char *);
USHORT			GEN_createSizeString(ULONG, char *);
void 			GEN_memInit(void);
unsigned long 	GEN_malloc(unsigned short);
void 			GEN_free(unsigned long);
unsigned short 	GEN_memsize(unsigned long);

void 			GEN_pushStack(UINT16); 
void 			GEN_flushStack(UINT16);
UINT16 			GEN_popStack(void);
UINT16 			GEN_stackDepth(void);

UINT 			GEN_strUnpack(UINT16 *, UINT16);
UINT 			GEN_strPack(char *,const char *,UINT);
int 			GEN_ascii2hex(long);
long 			GEN_hex2ascii(int);

int 			GEN_eepromFormat(int);
int 			GEN_eepromWrite(int, int, int*);
int 			GEN_eepromRead(int, int, int*);

USHORT			GEN_checksum(USHORT *, USHORT);

/*---------------------------------------------------------------------------*/
#ifdef __cplusplus
}
#endif

/*---------------------------------------------------------------------------*/
#endif /* GENERIC__H */

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/

