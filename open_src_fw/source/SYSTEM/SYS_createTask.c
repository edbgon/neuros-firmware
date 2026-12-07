/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module creates all resident tasks.
///
/// <B>REVISION</B>
/// @li 11/07/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/13/2004 M.GAO	<br>
///		Added assert code.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../battery/battery.h"
#include "../audio/audio.h"
#include "../keyboard/keyboard.h"
#include "../lcd/lcd.h"
#include "../ui/ui.h"
#include "../coder/coder.h"
#include "sys_hardware.h"
#include "sys_main.h"
#include "sys_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
//#define STK_SYS			1024
#define STK_BATTERY			256
#define STK_KBD				512
#define STK_LCD				512
#define STK_UI				4096
#define STK_UICHILD			1024
#define STK_UIPARENT		4096

#define STK_DEC_MEDIA		768
#define STK_DEC_CACHE		896
#define STK_DEC_CODER		1536
#define STK_DEC_SUBCODER	384

#define STK_ENC_MEDIA		768
#define STK_ENC_CACHE		640
#define STK_ENC_CODER		3224

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

///
/// These semaphores are used to sync UI and Audio system, they have to sit in
/// internal memory.
#pragma DATA_SECTION (SEM_coder, 	"idata_resident")
#pragma DATA_SECTION (SEM_subcoder, "idata_resident")
#pragma DATA_SECTION (SEM_media, 	"idata_resident")
#pragma DATA_SECTION (SEM_cache, 	"idata_resident")
#pragma DATA_SECTION (SEM_coderIdle, "idata_resident")
#pragma DATA_SECTION (SEM_subcoderIdle, "idata_resident")
#pragma DATA_SECTION (SEM_mediaIdle, "idata_resident")
#pragma DATA_SECTION (SEM_cacheIdle, "idata_resident")
SEM_Handle	SEM_coder;
SEM_Handle	SEM_subcoder;
SEM_Handle	SEM_media;
SEM_Handle	SEM_cache;
SEM_Handle	SEM_coderIdle;
SEM_Handle	SEM_subcoderIdle;
SEM_Handle	SEM_mediaIdle;
SEM_Handle 	SEM_cacheIdle;

//#pragma DATA_SECTION(STK_sys, 	  ".stk_sys")
//#pragma DATA_SECTION(STK_battery, ".stk_battery")
#pragma DATA_SECTION(STK_kbd, 	  ".stk_kbd")
#pragma DATA_SECTION(STK_lcd, 	  ".stk_lcd")
#pragma DATA_SECTION(STK_ui,      ".stk_ui")
#pragma DATA_SECTION(STK_uichild, ".stk_uichild")
#pragma DATA_SECTION(STK_uiparent,".stk_uiparent")

#pragma DATA_SECTION(STK_dec_media,   ".decoder_stk")
#pragma DATA_SECTION(STK_dec_cache,   ".decoder_stk")
#pragma DATA_SECTION(STK_dec_coder,   ".decoder_stk")
#pragma DATA_SECTION(STK_dec_subcoder,".decoder_stk")

#pragma DATA_SECTION(STK_enc_media,   ".encoder_stk")
#pragma DATA_SECTION(STK_enc_cache,   ".encoder_stk")
#pragma DATA_SECTION(STK_enc_coder,   ".encoder_stk")

//TSK_Handle TSK_sys;	 int STK_sys	 [STK_SYS];
//TSK_Handle TSK_battery; int STK_battery [STK_BATTERY];
TSK_Handle TSK_kbd;	    int STK_kbd	    [STK_KBD];
TSK_Handle TSK_lcd;	    int STK_lcd	    [STK_LCD];
TSK_Handle TSK_ui;		int STK_ui		[STK_UI];
TSK_Handle TSK_uichild; int STK_uichild [STK_UICHILD];
TSK_Handle TSK_uiparent;int STK_uiparent[STK_UIPARENT];

TSK_Handle TSK_cache;	
TSK_Handle TSK_media;	
TSK_Handle TSK_coder;	
TSK_Handle TSK_subcoder;

int STK_dec_cache	[STK_DEC_CACHE];
int STK_dec_media	[STK_DEC_MEDIA];
int STK_dec_coder   [STK_DEC_CODER];
int STK_dec_subcoder[STK_DEC_SUBCODER];

int STK_enc_cache	[STK_ENC_CACHE];
int STK_enc_media	[STK_ENC_MEDIA];
int STK_enc_coder   [STK_ENC_CODER];


/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(SYS_createResidentTask, ".sram0_resident")
///
/// Function creates all resident tasks. 
///
void SYS_createResidentTask(void)
{
	TSK_Attrs tskAttr = TSK_ATTRS;
	
	tskAttr.priority = -1;

	DROM_SWITCH(ENV_xdata);
	tskAttr.environ 	= &ENV_xdata;

	tskAttr.stack   	= &STK_kbd[0];
	SYS_initStack(STK_kbd, STK_KBD);
	tskAttr.stacksize	= STK_KBD;
	TSK_kbd 			= TSK_create((Fxn)KBD_main, &tskAttr);

	tskAttr.stack   	= &STK_lcd[0];
	SYS_initStack(STK_lcd, STK_LCD);
	tskAttr.stacksize	= STK_LCD;
	TSK_lcd 			= TSK_create((Fxn)LCD_main, &tskAttr);

	//tskAttr.stack   	= &STK_sys[0];
	//SYS_initStack(STK_sys, STK_SYS);
	//tskAttr.stacksize	= STK_SYS;
	//TSK_sys 			= TSK_create((Fxn)SYS_main, &tskAttr);

	tskAttr.stack   	= &STK_ui[0];
	SYS_initStack(STK_ui, STK_UI);
	tskAttr.stacksize	= STK_UI;
	TSK_ui 				= TSK_create((Fxn)UI_main, &tskAttr);

	tskAttr.stack   	= &STK_uichild[0];
	SYS_initStack(STK_uichild, STK_UICHILD);
	tskAttr.stacksize	= STK_UICHILD;
	TSK_uichild 		= TSK_create((Fxn)UI_child, &tskAttr);

	tskAttr.stack   	= &STK_uiparent[0];
	SYS_initStack(STK_uiparent, STK_UIPARENT);
	tskAttr.stacksize	= STK_UIPARENT;
	TSK_uiparent 		= TSK_create((Fxn)UI_parent, &tskAttr);
	
	//SYS_initStack(STK_battery, STK_BATTERY);
	//tskAttr.stack   	= &STK_battery[0];
	//tskAttr.stacksize	= STK_BATTERY;
	//TSK_battery 		= TSK_create((Fxn)BAT_main, &tskAttr);

	// Following tasks use internal stack.
	DROM_SWITCH(ENV_idata);
}


#pragma CODE_SECTION(SYS_createDecoderTask, ".sram0_resident")
///
/// Function creates Decoder, Subdecoder, Media and Cache tasks.
///
void SYS_createDecoderTask(void)
{
	TSK_Attrs tskAttr = TSK_ATTRS;
	
	SEM_coder    = SEM_create(0, &SEM_ATTRS);
	SEM_subcoder = SEM_create(0, &SEM_ATTRS);
	SEM_media    = SEM_create(0, &SEM_ATTRS);
	SEM_cache    = SEM_create(0, &SEM_ATTRS);
	SEM_mediaIdle    = SEM_create(0, &SEM_ATTRS);
	SEM_coderIdle    = SEM_create(0, &SEM_ATTRS);
	SEM_subcoderIdle = SEM_create(0, &SEM_ATTRS);
	SEM_cacheIdle    = SEM_create(0, &SEM_ATTRS);
	if(NULL == SEM_cacheIdle)SYS_die(SYS_CREATE_DECODERTASK);
	
	tskAttr.environ 	= &ENV_idata;
	
	//if(SYS_isHDDpresent())
	{
		tskAttr.stack   	= &STK_dec_cache[0];	
		SYS_initStack(STK_dec_cache, STK_DEC_CACHE);	
		tskAttr.stacksize	= STK_DEC_CACHE;
		tskAttr.priority    = 7;
		TSK_cache 			= TSK_create((Fxn)CODER_cache, &tskAttr);
		if(NULL == TSK_cache)SYS_die(SYS_CREATE_DECODERTASK1);
		// Priority shall be the lowest.
		TSK_setpri(TSK_cache, 1);
	}
		
	tskAttr.stack   	= &STK_dec_media[0];
	SYS_initStack(STK_dec_media, STK_DEC_MEDIA);
	tskAttr.stacksize	= STK_DEC_MEDIA;
	// Priority shall be no higher than OS.
	tskAttr.priority    = 6;
	TSK_media 			= TSK_create((Fxn)CODER_media, &tskAttr);
	if(NULL == TSK_media)SYS_die(SYS_CREATE_DECODERTASK2);
	
	tskAttr.stack   	= &STK_dec_coder[0];
	SYS_initStack(STK_dec_coder, STK_DEC_CODER);
	tskAttr.stacksize	= STK_DEC_CODER;
	// Priority shall be higher than media.
	tskAttr.priority    = 7;
	TSK_coder 			= TSK_create((Fxn)CODER_main, &tskAttr);
	if(NULL == TSK_coder)SYS_die(SYS_CREATE_DECODERTASK3);
	
	tskAttr.stack   	= &STK_dec_subcoder[0];
	SYS_initStack(STK_dec_subcoder, STK_DEC_SUBCODER);
	tskAttr.stacksize	= STK_DEC_SUBCODER;
	// Priority shall be no higher than media.
	tskAttr.priority    = 6;
	TSK_subcoder 		= TSK_create((Fxn)CODER_submain, &tskAttr);
	if(NULL == TSK_subcoder)SYS_die(SYS_CREATE_DECODERTASK4);
}


#pragma CODE_SECTION(SYS_createEncoderTask, ".sram0_resident")
///
/// Function creates Encoder, Media and Cache tasks.
///
void SYS_createEncoderTask(void)
{
	TSK_Attrs tskAttr = TSK_ATTRS;
	
	SEM_coder    = SEM_create(0, &SEM_ATTRS);
	SEM_media    = SEM_create(0, &SEM_ATTRS);
	SEM_cache    = SEM_create(0, &SEM_ATTRS);
	SEM_mediaIdle    = SEM_create(0, &SEM_ATTRS);
	SEM_coderIdle    = SEM_create(0, &SEM_ATTRS);
	SEM_cacheIdle    = SEM_create(0, &SEM_ATTRS);
	if(NULL == SEM_cacheIdle)SYS_die(SYS_CREATE_ENCODERTASK);
	
	tskAttr.environ 	= &ENV_idata;
	
	//if(SYS_isHDDpresent())
	{
		tskAttr.stack   	= &STK_enc_cache[0];	
		SYS_initStack(STK_enc_cache, STK_ENC_CACHE);	
		tskAttr.stacksize	= STK_ENC_CACHE;
		tskAttr.priority    = 7;
		TSK_cache 			= TSK_create((Fxn)CODER_cache, &tskAttr);
		if(NULL == TSK_cache)SYS_die(SYS_CREATE_ENCODERTASK1);
		// Priority shall be the lowest.
		TSK_setpri(TSK_cache, 1);
	}
		
	tskAttr.stack   	= &STK_enc_media[0];
	SYS_initStack(STK_enc_media, STK_ENC_MEDIA);
	tskAttr.stacksize	= STK_ENC_MEDIA;
	// Priority shall be no higher than OS.
	tskAttr.priority    = 6;
	TSK_media 			= TSK_create((Fxn)CODER_media, &tskAttr);
	if(NULL == TSK_media)SYS_die(SYS_CREATE_ENCODERTASK2);
	
	tskAttr.stack   	= &STK_enc_coder[0];
	SYS_initStack(STK_enc_coder, STK_ENC_CODER);
	tskAttr.stacksize	= STK_ENC_CODER;
	// Priority shall be higher than media.
	tskAttr.priority    = 7;
	TSK_coder 			= TSK_create((Fxn)CODER_main, &tskAttr);	
	if(NULL == TSK_coder)SYS_die(SYS_CREATE_ENCODERTASK3);
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
