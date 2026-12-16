/*
 *######################################################################
 *##-------------------------------NOTE-------------------------------##
 *## 1.	"/*^" is reserved as a mark to switch between flashing and    ##
 *## 	 emulation mode, no other comment shall start with this.      ##
 *######################################################################
 */

/* WMA Support. */ 
_optiTableMono =   _optiTableMono_ROM; 
_optiTableDiff =   _optiTableDiff_ROM;
/**/
	
/* Include encoder/decoder/utility linker command file. */
 -l private_source/neuros200edu.cmd

/* Include the CCS generated linker command file. */
-l ccs_auto_source/neuros200cfg.cmd    

SECTIONS
{          
	.text:				{} > IPROG		PAGE 0
	.iprog_resident: 	{} > IPROG 		PAGE 0
	.hack_stk:  		{} > IDATA	PAGE 1	/* bobris: 256 words, see SYS_biosHack.asm */
	.idata_resident: 	{} > IDATA 		PAGE 1
}

/* Following to support SRAM page to be mapped as DATA space. */
MEMORY 
{
	PAGE 2:  SRAMDATA:		origin = 0x8000,   	len = 0x8000
}
/*~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~*/        

SECTIONS
{       
	/* bobris: DSP/BIOS's .printf would otherwise land in MEMP_CONST, which is
	** the same on-chip RAM as MEMD_CONST (both at 0x75d0, program and data
	** view): its 78 words overwrote the start of .const at load time (the
	** sample-rate converter's kernel table, before that TI's SRC tables). */
	.printf:	{} > SARAM0_3 PAGE 0

/***************************************/
/***********  data section  ************/
/***************************************/
	UNION: run = DARAM4_7 PAGE 1 align(2048)
	{
		GROUP:
		{
			UNION:
			{
				GROUP: /* start of all encoders data */
				{
					UNION:
					{
						.mpr_data
						{
							.\LIBs\mpr_far.lib (.bss)
							* (.mpr_global)
						}		
				
						.wavr_data
						{
							* (.wavr_global)
						}
					}
					.encoder_shared_data
					{
						* (.encoder_stk)
					}
				} /* end of encoder group. */

				GROUP:  /* start of all decoders data */
				{
					/* union different decoder data together */
					UNION:
					{
						.mp3_data /* start of mp3 data */
					 	{			
					 		/*!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
						     !!!needs to be aligned on a 2048 boundary!!! 
						     !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
						     These stuff is here as a reminder only.
							subbandWorkspace1 align(2048) : {} > DARAM4_7 PAGE 1  
							subbandWorkspace2 align(2048) : {} > DARAM4_7 PAGE 1  
							*/
					 		.\LIBs\mp3_far.lib  (subbandWorkspace2)
					 		DECODER__mp3.obj (mp3_dummy_pad)
					 		.\LIBs\mp3_far.lib  (subbandWorkspace1)
					 		
				    		.\LIBs\mp3_far.lib (.bss, mdctWorkspace, fastData)					 		
					 		DECODER__mp3FindSync.obj (.bss)
					 		DECODER__mp3.obj (.bss, mp3_bitstream_data)
					 		DECODER__mp3media.obj (.bss)
						} /* end of mp3 data */
						
						.wav_data /* start of wav data */
					 	{
					 		DECODER__wav.obj (.bss, wav_bitstream_data)
					 	} /* end of wav data */
					 	
						GROUP: /* start of WMA data */
						{						
							/* Unioned with WMA outbuf !!! */
							leftrightsect (DSECT)
							.wma_data_sect0
						 	{
						 		/* daWkBuf and daWkBuf2 need to be aligned at 1024,
						 		   since outbuf's length is 1000h, it is OK to put dawkbuf and dawkbuf2
						 		   behind outbuf. Because outbuf must union with leftrightsect, so outbuf
						 		   must be put at the first place.
						 		*/
						 		/* bobris: one statement each. Neuros's linker kept the listed order;
						 		** TI CGT 4.2 uses the library's own order, which put daWkBuf2 at
						 		** 0x8000 under leftrightsect and broke the right channel. */
						 		.\LIBs\wma_tni_abr_ndrm_far_rel.l54 (outbuf)
						 		.\LIBs\wma_tni_abr_ndrm_far_rel.l54 (daWkBuf)
						 		.\LIBs\wma_tni_abr_ndrm_far_rel.l54 (daWkBuf2)
								.\LIBs\wma_tni_abr_ndrm_far_rel.l54 (huffEntry2LevelSection)
								.\LIBs\wma_tni_abr_ndrm_far_rel.l54 (PrevSubFrameStoreSection)
								.\LIBs\wma_tni_abr_ndrm_far_rel.l54 (asfParse)
								.\LIBs\wma_tni_abr_ndrm_far_rel.l54 (.bss)
								
								/* these are for DRM, no need now
								.\LIBs\wma_tni_abr_ndrm_far_rel.l54 (DCT_data)
								.\LIBs\wma_tni_abr_ndrm_far_rel.l54 (LBR_PARAM_SECTION)
								.\LIBs\wma_tni_abr_ndrm_far_rel.l54 (DecoderStructureSection)
								*/
								
						 		WMA_glue.obj (.bss)
						 		* (.wma_data)
							}
							
							UNION:
							{								
								hufframsection3
								hufframsection1
								hufframsection2								
							}						
						} /* end of WMA data */
						
						.flac_data /* bobris: FLAC data */
						{
							DECODER__flac.obj (.bss)
							FLAC_dec.obj (.bss)
							* (flac_dec_data)
							* (flac_bitstream_data)
						}

						.ogg_data /* start of OGG data */
					 	{
						 		* (.ogg_heap)	/* bobris: our Vorbis decoder's heap (OGGV_misc.c) */
						 		OGGV_bitwise.obj (.bss)
						 		OGGV_codebook.obj (.bss)
						 		OGGV_dsp.obj (.bss)
						 		OGGV_floor0.obj (.bss)
						 		OGGV_floor1.obj (.bss)
						 		OGGV_info.obj (.bss)
						 		OGGV_mapping0.obj (.bss)
						 		OGGV_mdct.obj (.bss)
						 		OGGV_misc.obj (.bss)
						 		OGGV_res012.obj (.bss)
						 		OGGV_tables.obj (.bss)
					 		OGGV_neuros.obj (.bss)
					 		OGGV_stream.obj (.bss)	/* bobris: streaming Ogg framing */
						} /* end of OGG data */
					} /* end of decoder union */
					
					.decoder_shared_data
					{
						DECODER_getData.obj (.bss)
						DECODER_config.obj (decoder_global)
						* (.decoder_stk)
					}
				} /* end of decoder group. */
			}			
		}/* end of all coders data */

	  	.usb_data
		{
			USB_ch9.obj (.bss)		/* bobris: replaces USB_control, USB_enum, USB_fxn */
			USB_D12.obj (.bss)
			USB_main.obj (.bss)
			USB_msc.obj (.bss)	
			USB_traffic.obj (.bss)	
			USB_d12drv.obj (.bss)		/* bobris: replaces usb54x.lib */			
		}
		
		.diskdb_data
		{
			* (.stk_diskdb)
			* (.pflash_global)
		}
	}	

	UNION: run = SRAMDATA PAGE 2
	{
		GROUP:
		{
			.com_sramdata
			{
			 	LCD_main.obj (.bss)
			 	LCD_globals.obj (.bss)
	 		 	MENU_globals.obj (.bss)	 		 
    			UI_globals.obj (.bss)
		 	 	UI_playQueue.obj (.bss)	
		 	 	UI_SF_dbmenu.obj (.bss)
		 	 	GEN_stack.obj (.bss)			
		 	 	UI_m3u.obj (.bss)
				* (.stk_lcd, .stk_kbd)
				* (.stk_ui, .stk_uichild, .stk_uiparent)
		 	}
		 	UNION:
			{
			 	.autosync_sramdata
			 	{
			 		UI_PSF_autosync.obj (.bss)
			 	}
				/* bobris: the guitar tuner's and the spectrum analyzer's
				** tables (UI task only, each only while its screen is open). */
				.gtu_sramdata
				{
					* (.gtu_sram)
				}
				.spa_sramdata
				{
					* (.spa_sram)
				}
				/* bobris: the Lyrics screen's line table and rows (UI task,
				** only while it is open; music plays then, but none of the
				** others here is in use). */
				.lyr_sramdata
				{
					* (.lyr_sram)
				}
			}	
		 }		 
	} > SRAMDATA PAGE 2	

	.cirbuf:			{} > IDATA	PAGE 1 ALIGN(512)

	/* needs to be aligned on 08h boundary, should be DARAM */
	SRCL            	align(32)   : {} > IDATA PAGE 1
	SRCR            	align(32)   : {} > IDATA PAGE 1
	EQL             	align( 8)  	: {} > IDATA PAGE 1  
	EQR             	align( 8)  	: {} > IDATA PAGE 1     

    /* Alignment of SRC buffers */
	lqb             	align(32)   : {} > IDATA PAGE 1
	llb            		align(8)    : {} > IDATA PAGE 1
	rqb             	align(32)   : {} > IDATA PAGE 1
	rlb             	align(8)    : {} > IDATA PAGE 1

	/*~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~*/  	

	/* sections from wma lib */
	UNION: run = IDATA PAGE 1
	{
		.wma_data_sect1
		{   
			.\LIBs\wma_tni_abr_ndrm_far_rel.l54 (acelpDataConst)
			.\LIBs\wma_tni_abr_ndrm_far_rel.l54 (acelpData) 
		}
		dabuf
	   	HuffDecSampleSection
	   	
	   	/* union encoder global data with WMA data */
	   	GROUP:
	   	{
	   		.encoder_global	   	
	   	}
	   	
	   	.autoscan_sect0
	   	{
	   		.\LIBS\autoscan.lib (.autoscan_global)
	   	}

	   	/* bobris: the guitar tuner's window (AUDIO_gtuner.c), used only
	   	** while no codec runs. Below 8000h: the mic interrupt writes it
	   	** whatever task it interrupts (their DROM settings differ). */
	   	.gtu_data
	   	{
	   		* (.gtu_global)
	   	}
	   	/* bobris: the metronome's state (AUDIO_metro.c), the same way. */
	   	.met_data
	   	{
	   		* (.met_global)
	   	}
	   	/* bobris: the spectrum analyzer's window (AUDIO_spa.c), the same way. */
	   	.spa_data
	   	{
	   		* (.spa_global)
	   	}
	}

	UNION: run = IDATA PAGE 1
	{
		.myfi_idata_sect
		{
			.\LIBS\myfi.lib (.bss)
		}
		.speed_idata_sect
		{
			AUDIO_speed.obj (.idata_speed)
		}		
	}
/***************************************/
/************ code section  ************/
/***************************************/
	/* Text, font, constants in program space. */
	.tmplt_volatile:	{} > SRAM1 PAGE 0

/*^                                                   
	.mbr_table:			{} > PFLASH0 PAGE 0 	
	.tmplt_table: 		{} > PFLASH2 PAGE 0 	
	.tmplt_player2:		{} > PFLASH2 PAGE 0
	.tmplt_player:		{} > PFLASH0 PAGE 0
	.tmplt_diagnosis:	{} > PFLASH0 PAGE 0
	.tmplt_autosync:	{} > PFLASH1 PAGE 0 	
	.tmplt_tuner:		{} > PFLASH2 PAGE 0 	
	.tmplt_recorder:	{} > PFLASH2 PAGE 0 	
	.tmplt_msgbox:		{} > PFLASH2 PAGE 0 	
	.tmplt_volume: 		{} > PFLASH2 PAGE 0 	
	.tmplt_ximtxt: 		{} > PFLASH3 PAGE 0 	/* bobris: PFLASH2 is full */
	.tmplt_hisi:		{} > PFLASH2 PAGE 0 
	.tmplt_bobris:		{} > PFLASH3 PAGE 0 	/* bobris: PFLASH0/2 are full */
	.font_table:		{} > PFLASH3 PAGE 0	
	.font_sect:			{} > PFLASH3 PAGE 0	
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
	.mbr_table:			{} > PFLASH0 PAGE 0 (NOLOAD)	
	.tmplt_table: 		{} > PFLASH2 PAGE 0 (NOLOAD)	
	.tmplt_player2:		{} > PFLASH2 PAGE 0 (NOLOAD)
	.tmplt_player:		{} > PFLASH0 PAGE 0 (NOLOAD)	
	.tmplt_diagnosis:	{} > PFLASH0 PAGE 0 (NOLOAD)
	.tmplt_autosync:	{} > PFLASH1 PAGE 0 (NOLOAD)	
	.tmplt_tuner:		{} > PFLASH2 PAGE 0 (NOLOAD)	
	.tmplt_recorder:	{} > PFLASH2 PAGE 0 (NOLOAD)	
	.tmplt_msgbox:		{} > PFLASH2 PAGE 0 (NOLOAD)	
	.tmplt_volume: 		{} > PFLASH2 PAGE 0 (NOLOAD)	
	.tmplt_ximtxt: 		{} > PFLASH3 PAGE 0 (NOLOAD)	
	.tmplt_hisi:		{} > PFLASH2 PAGE 0 (NOLOAD)	
	.tmplt_bobris:		{} > PFLASH3 PAGE 0 (NOLOAD)	
	.font_table:		{} > PFLASH3 PAGE 0	(NOLOAD)
	.font_sect:			{} > PFLASH3 PAGE 0	(NOLOAD)

/* END OF EMULATION SUPPORT MARK. */


/*^  
 	huffromsection1mono		> PFLASH6 PAGE 0 
    huffromsection1diff		> PFLASH7 PAGE 0
    huffromsection2mono		> PFLASH7 PAGE 0
    huffromsection2diff		> PFLASH9 PAGE 0
    huffromsection3			> PFLASH7 PAGE 0	
/* END OF FLASHING SUPPORT MARK. */

/*^*/  
	huffromsection1mono		> PFLASH6 PAGE 0 (NOLOAD) 
    huffromsection1diff		> PFLASH7 PAGE 0 (NOLOAD) 
    huffromsection2mono		> PFLASH7 PAGE 0 (NOLOAD)
    huffromsection2diff		> PFLASH9 PAGE 0 (NOLOAD)
    huffromsection3			> PFLASH7 PAGE 0 (NOLOAD)

/* END OF EMULATION SUPPORT MARK. */

	/* bobris: hot UI drawing code in on-chip SARAM: 1 cycle per instruction
	** word instead of ~15 from external SRAM (7 wait states, doubled by
	** SWCR = 1). Must come before .sram0_sect, whose *(.lcd_code) and
	** *(.menu_code) would otherwise take these. All of them only touch the
	** frame buffer in RAM; LCD_refresh (display controller) stays in SRAM0. */
	.saram_ui_hot
	{
		MENU__listMenu.obj (.menu_code)
		LCD_printFld.obj (.lcd_code)
		LCD_scroll.obj (.lcd_code)
		LCD__wrRect.obj (.lcd_code)
		LCD__paintRect.obj (.lcd_code)
		LCD_invRect.obj (.lcd_code)
		LCD_drawRect.obj (.lcd_code)
		LCD__copyChar.obj (.lcd_code)
		LCD__charWidth.obj (.lcd_code)
		LCD__loadData.obj (.lcd_code)
		LCD__copyBmp.obj (.lcd_code)
		LCD_loadGraph.obj (.lcd_code)
		LCD_rdRect.obj (.lcd_code)
	} > SARAM0_3 PAGE 0

	/* Code resident in SRAM0. */
	.sram0_sect
	{
		* (.sram0_resident)
		* (.audio_code)
		* (.kbdinit_code)
		* (.lcd_code)
		* (.menu_code)
		* (.pflash_code)
		/**************************/

	} > SRAM0 PAGE 0
	
	/* Code resident in SRAM1. */
	.sram1_sect
	{
		* (.sram1_resident)
		/**************************/
		
	} > SRAM1 PAGE 0

	/* bobris: disk sector cache store (uninitialised, 40 x 256 words + table),
	** accessed with READA/WRITA. See source/DCACHE. */
	.diskcache:	{} > SRAM3 PAGE 0 (HIGH)	/* bobris: 40 lines + table, see DCACHE */
	
	/* Code resident in SRAM3. */
	.sram3_sect
	{
		* (.sram3_resident)
		/**************************/
		
		* (.profiler_code)
		* (.ndb_code)
		* (.tag_code)
		
		SYS_diskdb.obj (.diskdb_code)

		/* bobris: rarely used code moved out of on-chip SARAM to make room
		** for the UI drawing code (.saram_ui_hot): database editing (only
		** when the player changes its own database: recording, delete) and
		** file creation. Pure logic, no device access. */
		DB__insert2leaf.obj (.db_code)
		DB_insertRecord.obj (.db_code)
		DB_deleteRecord.obj (.db_code)
		DB_add2child.obj (.db_code)
		DB__removePAIentry.obj (.db_code)
		DB_removeRecord.obj (.db_code)
		DB__addChildIdx.obj (.db_code)
		FAT__createFile.obj (.fat_code)

	} > SRAM3 PAGE 0
	
	/* Code resident in SARAM0_3. All code resident here shall
	** be speed-wise critical one.
	*/
	.saram0_3_sect
	{
		.\LIBs\utils_far.lib (.text)
		* (.saram0_3_resident)
		* (.coder_code)
		* (.db_code)
		* (.fat_code)
		* (.hdd_code)
		* (.kbd_code)
		* (.msg_code)
		* (.nand_code)	
		* (.tuner_code)		
		/**************************************/
		
	} 	> SARAM0_3 PAGE 0

/*****************************/
/******* IPROG_SHARED ********/
/*****************************/
	UNION: run = IPROG PAGE 0
	{
		.myfi_iprog_sect
		{
			_MYFI_IPROG_CODE_RUN = .;		*(.myfi_iprog_mark)   		
			.\LIBS\myfi.lib (.myfi_iprog_code)
			_MYFI_IPROG_CODE_LENGTH = . - _MYFI_IPROG_CODE_RUN;
		} > SRAM1 PAGE 0, LOAD_START(_MYFI_IPROG_CODE_LOAD)
		.play_iprog_sect
		{
			_PLAY_IPROG_CODE_RUN = .;		*(.play_iprog_mark)   		
			* (.play_iprog_code)
			_PLAY_IPROG_CODE_LENGTH = . - _PLAY_IPROG_CODE_RUN;
		} > SRAM1 PAGE 0, LOAD_START(_PLAY_IPROG_CODE_LOAD)
	}
	

/*****************************/
/***** SARAM0_3SHARED ********/
/* This unions all UI code.  */
/*****************************/
	UNION: run = SARAM0_3SHARED PAGE 0 { GROUP: 
	{
		UNION: /* Parent UI code. */
		{
			.sync_code_sect
			{
				_SYNC_CODE_RUN = .;			*(.sync_mark)   		
					* (.sync_code)
				_SYNC_CODE_LENGTH = . - _SYNC_CODE_RUN;
/*^           
				} load = PFLASH8 PAGE 0, LOAD_START(_SYNC_CODE_LOAD)	/* bobris: PFLASH9 is full (USB driver) */
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
				} load = PFLASH8 PAGE 0 (NOLOAD), LOAD_START(_SYNC_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */
			
			.play_code_sect
			{
				_PLAY_CODE_RUN = .; 		*(.play_mark)
					* (.play_code)		
				_PLAY_CODE_LENGTH = . - _PLAY_CODE_RUN;	
/*^           
			} load = FLASH32K_5 PAGE 0, LOAD_START(_PLAY_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
			} load = FLASH32K_5 PAGE 0 (NOLOAD), LOAD_START(_PLAY_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */
			
			.radio_code_sect
			{
				_RADIO_CODE_RUN = .;		*(.radio_mark)
					* (.radio_code)
				_RADIO_CODE_LENGTH = . - _RADIO_CODE_RUN;
/*^           
			} load = FLASH32K_4 PAGE 0, LOAD_START(_RADIO_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
			} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_RADIO_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */
						
			.sleep_code_sect
			{
				_SLEEP_CODE_RUN = .; 		*(.sleep_mark)
					* (.sleep_code)
				_SLEEP_CODE_LENGTH = . - _SLEEP_CODE_RUN;
/*^           
			} load = FLASH32K_4 PAGE 0, LOAD_START(_SLEEP_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
			} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_SLEEP_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */

			GROUP:
			{
				.encoder_init_code_sect
				{
					_ENCODERINIT_CODE_RUN = .;		*(.encoderinit_mark)
						* (.encoder_init_code)
						ENCODER_putData.obj (.encoder_code)
					_ENCODERINIT_CODE_LENGTH = . - _ENCODERINIT_CODE_RUN;			
/*^           
				} load = FLASH32K_4 PAGE 0, LOAD_START(_ENCODERINIT_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
				} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_ENCODERINIT_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */

				UNION:
				{
					.record_code_sect
					{
						_RECORD_CODE_RUN = .;		*(.record_mark)
							* (.record_code)
						_RECORD_CODE_LENGTH = . - _RECORD_CODE_RUN;			
/*^           
					} load = FLASH32K_4 PAGE 0, LOAD_START(_RECORD_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
					} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_RECORD_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */
			
					.recorddone_code_sect
					{
						_RECORDDONE_CODE_RUN = .;	*(.recorddone_mark)
							* (.recorddone_code)
						_RECORDDONE_CODE_LENGTH = . - _RECORDDONE_CODE_RUN;			
/*^           
					} load = FLASH32K_4 PAGE 0, LOAD_START(_RECORDDONE_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
					} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_RECORDDONE_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */

					.hisi_code_sect
					{			
						_HISI_CODE_RUN = .;			*(.hisi_mark)   			
							* (.hisi_code)
						_HISI_CODE_LENGTH = . - _HISI_CODE_RUN;			
/*^           
					} load = FLASH32K_4 PAGE 0, LOAD_START(_HISI_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
					} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_HISI_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */

					.hisidone_code_sect
					{			
						_HISIDONE_CODE_RUN = .;		*(.hisidone_mark)   			
							* (.hisidone_code)
						_HISIDONE_CODE_LENGTH = . - _HISIDONE_CODE_RUN;			
/*^           
					} load = FLASH32K_4 PAGE 0, LOAD_START(_HISIDONE_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
					} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_HISIDONE_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */
				}
			}
		}
		
		UNION: /* UI code. */
		{
			.autoscan_code_sect
			{
				_AUTOSCAN_CODE_RUN = .;		*(.autoscan_mark)
					* (.autoscan_code)
				_AUTOSCAN_CODE_LENGTH = . - _AUTOSCAN_CODE_RUN;
/*^           
			} load = FLASH32K_4 PAGE 0, LOAD_START(_AUTOSCAN_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
			} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_AUTOSCAN_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */
			
			.dbmenu_code_sect
			{
				_DBMENU_CODE_RUN = .;		*(.dbmenu_mark)
					* (.dbmenu_code)
				_DBMENU_CODE_LENGTH = . - _DBMENU_CODE_RUN;				
/*^           
			} load = FLASH32K_4 PAGE 0, LOAD_START(_DBMENU_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
			} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_DBMENU_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */

			.powerup_code_sect
			{
				_POWERUP_CODE_RUN = .;		*(.powerup_mark)
					* (.powerup_code)
				_POWERUP_CODE_LENGTH = . - _POWERUP_CODE_RUN;				
/*^           
			} load = FLASH32K_4 PAGE 0, LOAD_START(_POWERUP_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
			} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_POWERUP_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */

			GROUP:
			{
				.smenu_code_sect
				{
					_SMENU_CODE_RUN = .;		*(.smenu_mark)
						* (.smenu_code)
					_SMENU_CODE_LENGTH = . - _SMENU_CODE_RUN;				
/*^           
				} load = FLASH32K_4 PAGE 0, LOAD_START(_SMENU_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
				} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_SMENU_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */

				UNION: /* All shared menu code. */
				{
					.autoff_code_sect
					{
						_AUTOFF_CODE_RUN = .;		*(.autoff_mark)
							* (.autoff_code)
						_AUTOFF_CODE_LENGTH = . - _AUTOFF_CODE_RUN;				
/*^           
					} load = FLASH32K_4 PAGE 0, LOAD_START(_AUTOFF_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
					} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_AUTOFF_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */
					
					.backlight_code_sect
					{
						_BACKLIGHT_CODE_RUN = .;		*(.backlight_mark)
							* (.backlight_code)
						_BACKLIGHT_CODE_LENGTH = . - _BACKLIGHT_CODE_RUN;				
/*^           
					} load = FLASH32K_4 PAGE 0, LOAD_START(_BACKLIGHT_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
					} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_BACKLIGHT_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */
					
					.bkpkswap_code_sect
					{
						_BKPKSWAP_CODE_RUN = .;		*(.bkpkswap_mark)
							* (.bkpkswap_code)
						_BKPKSWAP_CODE_LENGTH = . - _BKPKSWAP_CODE_RUN;				
/*^           
					} load = FLASH32K_4 PAGE 0, LOAD_START(_BKPKSWAP_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
					} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_BKPKSWAP_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */

					.contrast_code_sect
					{
						_CONTRAST_CODE_RUN = .;		*(.contrast_mark)
							* (.contrast_code)
						_CONTRAST_CODE_LENGTH = . - _CONTRAST_CODE_RUN;				
/*^           
					} load = FLASH32K_4 PAGE 0, LOAD_START(_CONTRAST_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
					} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_CONTRAST_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */

					.datetime_code_sect
					{
						_DATETIME_CODE_RUN = .;		*(.datetime_mark)
							* (.datetime_code)
						_DATETIME_CODE_LENGTH = . - _DATETIME_CODE_RUN;				
/*^           
					} load = FLASH32K_4 PAGE 0, LOAD_START(_DATETIME_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
					} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_DATETIME_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */

					.dbrecordinfo_code_sect
					{
						_DBRECORDINFO_CODE_RUN = .;		*(.dbrecordinfo_mark)
							* (.dbrecordinfo_code)
						_DBRECORDINFO_CODE_LENGTH = . - _DBRECORDINFO_CODE_RUN;				
/*^           
					} load = FLASH32K_4 PAGE 0, LOAD_START(_DBRECORDINFO_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
					} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_DBRECORDINFO_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */

					.diaghdd_code_sect
					{
						_DIAG_HDD_CODE_RUN = .;		*(.diaghdd_mark)
							* (.diaghdd_code)
						_DIAG_HDD_CODE_LENGTH = . - _DIAG_HDD_CODE_RUN;				
/*^           
					} load = FLASH32K_4 PAGE 0, LOAD_START(_DIAG_HDD_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
					} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_DIAG_HDD_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */

					.diagnand_code_sect
					{
						_DIAG_NAND_CODE_RUN = .;		*(.diagnand_mark)
							* (.diagnand_code)
						_DIAG_NAND_CODE_LENGTH = . - _DIAG_NAND_CODE_RUN;				
/*^           
					} load = FLASH32K_4 PAGE 0, LOAD_START(_DIAG_NAND_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
					} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_DIAG_NAND_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */

					.diagnosis_code_sect
					{
						_DIAGNOSIS_CODE_RUN = .;		*(.diagnosis_mark)
							* (.diagnosis_code)
						_DIAGNOSIS_CODE_LENGTH = . - _DIAGNOSIS_CODE_RUN;				
/*^           
					} load = FLASH32K_4 PAGE 0, LOAD_START(_DIAGNOSIS_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
					} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_DIAGNOSIS_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */

					.audiomenu_code_sect
					{
						_AUDIOMENU_CODE_RUN = .;		*(.audiomenu_mark)
							* (.audiomenu_code)
						_AUDIOMENU_CODE_LENGTH = . - _AUDIOMENU_CODE_RUN;				
/*^           
					} load = FLASH32K_4 PAGE 0, LOAD_START(_AUDIOMENU_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
					} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_AUDIOMENU_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */

					.djmenu_code_sect
					{
						_DJMENU_CODE_RUN = .;		*(.djmenu_mark)
							* (.djmenu_code)
						_DJMENU_CODE_LENGTH = . - _DJMENU_CODE_RUN;				
/*^           
					} load = FLASH32K_4 PAGE 0, LOAD_START(_DJMENU_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
					} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_DJMENU_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */


					.playqmenu_code_sect
					{
						_PLAYQMENU_CODE_RUN = .;		*(.playqmenu_mark)
							* (.playqmenu_code)
						_PLAYQMENU_CODE_LENGTH = . - _PLAYQMENU_CODE_RUN;				
/*^           
					} load = FLASH32K_4 PAGE 0, LOAD_START(_PLAYQMENU_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
					} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_PLAYQMENU_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */

					.eqmenu_code_sect
					{
						_EQMENU_CODE_RUN = .;		*(.eqmenu_mark)
							* (.eqmenu_code)
						_EQMENU_CODE_LENGTH = . - _EQMENU_CODE_RUN;				
/*^           
					} load = FLASH32K_4 PAGE 0, LOAD_START(_EQMENU_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
					} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_EQMENU_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */

					.hisimenu_code_sect
					{
						_HISIMENU_CODE_RUN = .;		*(.hisimenu_mark)
							* (.hisimenu_code)
						_HISIMENU_CODE_LENGTH = . - _HISIMENU_CODE_RUN;				
/*^           
					} load = FLASH32K_4 PAGE 0, LOAD_START(_HISIMENU_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
					} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_HISIMENU_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */

					.mainmenu_code_sect
					{
						_MAINMENU_CODE_RUN = .;		*(.mainmenu_mark)
							* (.mainmenu_code)
						_MAINMENU_CODE_LENGTH = . - _MAINMENU_CODE_RUN;				
/*^           
					} load = FLASH32K_4 PAGE 0, LOAD_START(_MAINMENU_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
					} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_MAINMENU_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */

					.myfimenu_code_sect
					{
						_MYFIMENU_CODE_RUN = .;		*(.myfimenu_mark)
							* (.myfimenu_code)
						_MYFIMENU_CODE_LENGTH = . - _MYFIMENU_CODE_RUN;				
/*^           
					} load = FLASH32K_4 PAGE 0, LOAD_START(_MYFIMENU_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
					} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_MYFIMENU_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */

					.presetreview_code_sect
					{
						_PRESETREVIEW_CODE_RUN = .;		*(.presetreview_mark)
							* (.presetreview_code)
						_PRESETREVIEW_CODE_LENGTH = . - _PRESETREVIEW_CODE_RUN;				
/*^           
					} load = FLASH32K_4 PAGE 0, LOAD_START(_PRESETREVIEW_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
					} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_PRESETREVIEW_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */

					.properties_code_sect
					{
						_PROPERTIES_CODE_RUN = .;		*(.properties_mark)
							* (.properties_code)
						_PROPERTIES_CODE_LENGTH = . - _PROPERTIES_CODE_RUN;				
/*^           
					} load = FLASH32K_4 PAGE 0, LOAD_START(_PROPERTIES_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
					} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_PROPERTIES_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */

					.recquality_code_sect
					{
						_RECQUALITY_CODE_RUN = .;		*(.recquality_mark)
							* (.recquality_code)
						_RECQUALITY_CODE_LENGTH = . - _RECQUALITY_CODE_RUN;				
/*^           
					} load = FLASH32K_4 PAGE 0, LOAD_START(_RECQUALITY_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
					} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_RECQUALITY_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */

					.repeat_code_sect
					{
						_REPEAT_CODE_RUN = .;		*(.repeat_mark)
							* (.repeat_code)
						_REPEAT_CODE_LENGTH = . - _REPEAT_CODE_RUN;				
/*^           
					} load = FLASH32K_4 PAGE 0, LOAD_START(_REPEAT_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
					} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_REPEAT_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */

					.settings_code_sect
					{
						_SETTINGS_CODE_RUN = .;		*(.settings_mark)
							* (.settings_code)
						_SETTINGS_CODE_LENGTH = . - _SETTINGS_CODE_RUN;				
/*^           
					} load = FLASH32K_4 PAGE 0, LOAD_START(_SETTINGS_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
					} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_SETTINGS_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */

					.shuffle_code_sect
					{
						_SHUFFLE_CODE_RUN = .;		*(.shuffle_mark)
							* (.shuffle_code)
						_SHUFFLE_CODE_LENGTH = . - _SHUFFLE_CODE_RUN;				
/*^           
					} load = FLASH32K_4 PAGE 0, LOAD_START(_SHUFFLE_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
					} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_SHUFFLE_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */

					.synclog_code_sect
					{
						_SYNCLOG_CODE_RUN = .;		*(.synclog_mark)
							* (.synclog_code)
						_SYNCLOG_CODE_LENGTH = . - _SYNCLOG_CODE_RUN;				
/*^           
					} load = FLASH32K_4 PAGE 0, LOAD_START(_SYNCLOG_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
					} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_SYNCLOG_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */
				}					
			}
		}
		
		UNION: /* Child UI code. */
		{
			.myfichannel_code_sect
			{
				_MYFICHANNEL_CODE_RUN = .; 		*(.myfichannel_mark)
					* (.myfichannel_code)
				_MYFICHANNEL_CODE_LENGTH = . - _MYFICHANNEL_CODE_RUN;				
/*^           
			} load = FLASH32K_4 PAGE 0, LOAD_START(_MYFICHANNEL_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
			} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_MYFICHANNEL_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */

			.volume_code_sect
			{
				_VOLUME_CODE_RUN = .; 		*(.volume_mark)
					* (.volume_code)
				_VOLUME_CODE_LENGTH = . - _VOLUME_CODE_RUN;				
/*^           
			} load = FLASH32K_4 PAGE 0, LOAD_START(_VOLUME_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
			} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_VOLUME_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */
			
			.msgbox_code_sect
			{
				_MSGBOX_CODE_RUN = .; 		*(.msgbox_mark)
					* (.msgbox_code)
				_MSGBOX_CODE_LENGTH = . - _MSGBOX_CODE_RUN;				
/*^           
			} load = FLASH32K_4 PAGE 0, LOAD_START(_MSGBOX_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
			} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_MSGBOX_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */
			
			.xim_code_sect
			{
				_XIM_CODE_RUN = .;			*(.xim_mark)
					* (.xim_code)
				_XIM_CODE_LENGTH = . - _XIM_CODE_RUN;				
/*^           
			} load = FLASH32K_4 PAGE 0, LOAD_START(_XIM_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
			} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_XIM_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */				
		}
	}}

/*****************************/
/*** shared code union 2 *****/
/******* MEMP_SHARED *********/
/*****************************/
	UNION: run = MEMP_SHARED PAGE 0
	{
		.diskdb_code_sect
		{					
			_DISKDB_CODE_RUN = .;	*(.diskdb_mark)						
				*(.dbinit_code)
				*(.fatinit_code)
				*(.hddinit_code)
				*(.nandinit_code)
				*(.diskdb_code)
			_DISKDB_CODE_LENGTH = . - _DISKDB_CODE_RUN;
/*^           
		} load = FLASH32K_4 PAGE 0, LOAD_START(_DISKDB_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
		} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_DISKDB_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */

		.usb_code_sect:
		{
			_USB_CODE_RUN = .;	*(.usb_mark)
				*(.usb_code)
			_USB_CODE_LENGTH = . - _USB_CODE_RUN;					
/*^           
		} load = PFLASH9 PAGE 0, LOAD_START(_USB_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
		} load = PFLASH9 PAGE 0 (NOLOAD), LOAD_START(_USB_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */
		GROUP: 	
		{ 
			.tuner_code_sect
			{
				_TUNER_CODE_RUN = .;		*(.tuner_mark)
					* (.tuner_code)
				_TUNER_CODE_LENGTH = . - _TUNER_CODE_RUN;
/*^           
			} load = FLASH32K_4 PAGE 0, LOAD_START(_TUNER_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
			} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_TUNER_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */
			
			.encoder_code_sect
			{
				_ENCODER_CODE_RUN = .;		*(.encoder_mark)
					* (.encoder_code)
				_ENCODER_CODE_LENGTH = . - _ENCODER_CODE_RUN;
/*^           
			} load = FLASH32K_4 PAGE 0, LOAD_START(_ENCODER_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
			} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_ENCODER_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */
				
			UNION:
			{
				.mpr_code_sect
				{
					_MPR_CODE_RUN = .;			*(.mpr_mark)				
						.\LIBs\mpr_far.lib	(.text, PAGE2P) 				
						* (.mpr_code)				
					_MPR_CODE_LENGTH = . - _MPR_CODE_RUN;			
/*^           
				} load = FLASH32K_3 PAGE 0, LOAD_START(_MPR_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
				} load = FLASH32K_3 PAGE 0 (NOLOAD), LOAD_START(_MPR_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */

				.wavr_code_sect
				{
					_WAVR_CODE_RUN = .;			*(.wavr_mark)				
						* (.wavr_code)				
					_WAVR_CODE_LENGTH = . - _WAVR_CODE_RUN;			
/*^           
			} load = FLASH32K_4 PAGE 0, LOAD_START(_WAVR_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
			} load = FLASH32K_4 PAGE 0 (NOLOAD), LOAD_START(_WAVR_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */
			}
		}		

		GROUP: 	
		{ 
			.decoder_code_sect
			{
				_DECODER_CODE_RUN = .;		*(.decoder_mark)
					.\LIBS\myfi.lib (.decoder_code)
					* (.decoder_code)	
				_DECODER_CODE_LENGTH = . - _DECODER_CODE_RUN;
/*^           
			} load = FLASH32K_5 PAGE 0, LOAD_START(_DECODER_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
			} load = FLASH32K_5 PAGE 0 (NOLOAD), LOAD_START(_DECODER_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */
			
			UNION: 
			{
				.ogg_code_sect
				{
					_OGG_CODE_RUN = .;		*(.ogg_mark)
						OGGV_bitwise.obj (.text)
						OGGV_codebook.obj (.text)
						OGGV_dsp.obj (.text)
						OGGV_floor0.obj (.text)
						OGGV_floor1.obj (.text)
						OGGV_info.obj (.text)
						OGGV_mapping0.obj (.text)
						OGGV_mdct.obj (.text)
						OGGV_misc.obj (.text)
						OGGV_res012.obj (.text)
						OGGV_tables.obj (.text)
						OGGV_neuros.obj (.text) 
						OGGV_stream.obj (.text)	/* bobris: replaces ogg.lib framing */
						* (.ogg_code)
					_OGG_CODE_LENGTH = . - _OGG_CODE_RUN;	
/*^           
				} load = FLASH32K_2 PAGE 0, LOAD_START(_OGG_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
				} load = FLASH32K_2 PAGE 0 (NOLOAD), LOAD_START(_OGG_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */

				.wma_code_sect
				{
					_WMA_CODE_RUN = .;		*(.wma_mark)				
					.\LIBs\wma_tni_abr_ndrm_far_rel.l54 (acelpCode)
					.\LIBs\wma_tni_abr_ndrm_far_rel.l54 (decinit)
					.\LIBs\wma_tni_abr_ndrm_far_rel.l54 (.text)
					.\LIBs\wma_tni_abr_ndrm_far_rel.l54 (msApiText)						
					* (.wma_code)
					WMA_glue.obj (.text)
					_WMA_CODE_LENGTH = . - _WMA_CODE_RUN;
/*^           
				} load = FLASH32K_1 PAGE 0, LOAD_START(_WMA_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
				} load = FLASH32K_1 PAGE 0 (NOLOAD), LOAD_START(_WMA_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */

				/* bobris: FLAC decoder */
				.flac_code_sect
				{
					_FLAC_CODE_RUN = .;		*(.flac_mark)
					FLAC_dec.obj (.text)
					* (.flac_code)
					_FLAC_CODE_LENGTH = . - _FLAC_CODE_RUN;	
/*^           
				} load = FLASH32K_5 PAGE 0, LOAD_START(_FLAC_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
				} load = FLASH32K_5 PAGE 0 (NOLOAD), LOAD_START(_FLAC_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */

				.wav_code_sect
				{
					_WAV_CODE_RUN = .;		*(.wav_mark)
					* (.wav_code)
					_WAV_CODE_LENGTH = . - _WAV_CODE_RUN;	
/*^           
				} load = FLASH32K_5 PAGE 0, LOAD_START(_WAV_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
				} load = FLASH32K_5 PAGE 0 (NOLOAD), LOAD_START(_WAV_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */

				.mp3_code_sect
				{
					_MP3_CODE_RUN = .;		*(.mp3_mark)
					.\LIBs\mp3_far.lib (.text)
					* (.mp3_code)
					_MP3_CODE_LENGTH = . - _MP3_CODE_RUN;	
/*^           
				} load = FLASH32K_5 PAGE 0, LOAD_START(_MP3_CODE_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
				} load = FLASH32K_5 PAGE 0 (NOLOAD), LOAD_START(_MP3_CODE_LOAD)
/* END OF EMULATION SUPPORT MARK. */
			} 
		} /* end of decoder code group */
	} /* end of MEMP_SHARED union */


/***************************************/
/*** .const, .cinit, .data section   ***/
/***************************************/

	/*~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~*/        
	/*
	** BIOS Section.
	*/	
	.switch:		{} > SRAM0		PAGE 0
	
	/*
	** Following individually defined cinit sections are to initialize
	** all those unioned data objects at run time.
	*/
	.wav_cinit
	{
		*(.wav_init_start_mark)
			DECODER__wavfirst.obj (.cinit)
		 	DECODER__wav.obj (.cinit)
		 	DECODER__wavmedia.obj (.cinit)
	 	*(.wav_init_end_mark)
/*^           
	} load = PFLASH8 PAGE 0
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
	} load = PFLASH8 PAGE 0 (NOLOAD)
/* END OF EMULATION SUPPORT MARK. */
	 
	.mp3_cinit
	{
		*(.mp3_init_start_mark)
			.\LIBs\mp3_far.lib	(.cinit)
			DECODER__mp3FindSync.obj (.cinit)
		 	DECODER__mp3.obj (.cinit)
	 	*(.mp3_init_end_mark)
/*^           
	} load = PFLASH8 PAGE 0
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
	} load = PFLASH8 PAGE 0 (NOLOAD)
/* END OF EMULATION SUPPORT MARK. */

	.wma_cinit
	{ 
		*(.wma_init_start_mark)
			.\LIBs\wma_tni_abr_ndrm_far_rel.l54 (.cinit)
			WMA_glue.obj (.cinit)
		 	DECODER__wma.obj (.cinit)
		 	DECODER__wmafirst.obj (.cinit)
		 	DECODER__wmamedia.obj (.cinit)
	 	*(.wma_init_end_mark)
/*^           
	} load = PFLASH7 PAGE 0
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
	} load = PFLASH7 PAGE 0 (NOLOAD)
/* END OF EMULATION SUPPORT MARK. */

	.ogg_cinit
	{
		*(.ogg_init_start_mark)		
			OGGV_neuros.obj (.cinit)
			OGGV_bitwise.obj (.cinit)
			OGGV_codebook.obj (.cinit)
			OGGV_dsp.obj (.cinit)
			OGGV_floor0.obj (.cinit)
			OGGV_floor1.obj (.cinit)
			OGGV_info.obj (.cinit)
			OGGV_mapping0.obj (.cinit)
			OGGV_mdct.obj (.cinit)
			OGGV_misc.obj (.cinit)
			OGGV_res012.obj (.cinit)
			OGGV_tables.obj (.cinit)
	 	*(.ogg_init_end_mark)
/*^           
	} load = PFLASH3 PAGE 0
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
	} load = PFLASH3 PAGE 0 (NOLOAD)
/* END OF EMULATION SUPPORT MARK. */

	.mpr_cinit
	{
		*(.mpr_init_start_mark)
			.\LIBs\mpr_far.lib	(.cinit)
 		*(.mpr_init_end_mark)
/*^           
	} load = PFLASH6 PAGE 0
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
	} load = PFLASH6 PAGE 0 (NOLOAD)
/* END OF EMULATION SUPPORT MARK. */

	.wavr_cinit
	{
		*(.wavr_init_start_mark)
 		*(.wav_init_end_mark)
/*^           
	} load = PFLASH3 PAGE 0
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
	} load = PFLASH3 PAGE 0 (NOLOAD)
/* END OF EMULATION SUPPORT MARK. */

	.encoder_cinit
	{
		*(.encoder_init_start_mark)
	 		ENCODER_config.obj (.cinit) 
 		*(.encoder_init_end_mark)
/*^           
	} load = PFLASH6 PAGE 0
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
	} load = PFLASH6 PAGE 0 (NOLOAD)
/* END OF EMULATION SUPPORT MARK. */
		 
	.lcd_cinit
	{
		*(.lcd_init_start_mark)
	 	 	LCD_globals.obj (.cinit)
 		*(.lcd_init_end_mark)
	} > SRAM0 PAGE 0
	
	.menu_cinit
	{
		*(.menu_init_start_mark)
	 	 	MENU_globals.obj (.cinit)
 		*(.menu_init_end_mark)
	} > SRAM0 PAGE 0
	
	.ui_cinit
	{
		*(.ui_init_start_mark)
			UI_playQueue.obj (.cinit)
	 	 	UI_globals.obj (.cinit)
	 	 	UI_SF_dbmenu.obj (.cinit)
 		*(.ui_init_end_mark)
	} > SRAM0 PAGE 0

	.disk_cinit
	{
		*(.disk_init_start_mark)		
			FAT_globals.obj (.cinit)
			HDD_globals.obj (.cinit)
			NAND_globals.obj (.cinit)
		*(.disk_init_end_mark)
	} load = SRAM0 PAGE 0	 
	 
	.diskdb_cinit
	{
		*(.diskdb_init_start_mark)
			SYS_diskDb.obj (.cinit)
		*(.diskdb_init_end_mark)
	} load = SRAM0 PAGE 0	 
	
	.db_cinit
	{
		*(.db_init_start_mark)
			DB_globals.obj (.cinit)
		*(.db_init_end_mark)
	} load = SRAM0 PAGE 0	 

	.sync_cinit
	{
		*(.sync_init_start_mark)		
			UI_PSF_autosync.obj (.cinit)
		*(.sync_init_end_mark)
/*^           
	} load = PFLASH8 PAGE 0
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
	} load = PFLASH8 PAGE 0 (NOLOAD)
/* END OF EMULATION SUPPORT MARK. */
	
	.usb_cinit
	{
		*(.usb_init_start_mark)
			USB_ch9.obj (.cinit)
			USB_D12.obj (.cinit)
			USB_main.obj (.cinit)
			USB_msc.obj (.cinit)	
			USB_traffic.obj (.cinit)	
			USB_d12drv.obj (.cinit)
		*(.usb_init_end_mark)
/*^           
	} load = PFLASH9 PAGE 0
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
	} load = PFLASH9 PAGE 0 (NOLOAD)
/* END OF EMULATION SUPPORT MARK. */

	
	.cinit:		{} > SRAM1		PAGE 0	
	.pinit:		{} > SRAM1		PAGE 0

	/*
	** Following to union the constants of MP3 encoder and decoder, 
	** they will be loaded separately at run time.
	*/
	UNION: run = IDATA PAGE 1
	{		
		GROUP: /* constant group */
		{
			UNION:
			{
				.wav_const
				{
					_WAV_CONST_RUN = .;		*(.wav_const_mark)
						DECODER__wav.obj (.const)
						DECODER__wavmedia.obj (.const)
						DECODER__wavfirst.obj (.const)
					_WAV_CONST_LENGTH = . - _WAV_CONST_RUN;	
/*^           
				} load = PFLASH8 PAGE 0, LOAD_START(_WAV_CONST_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
				} load = PFLASH8 PAGE 0 (NOLOAD), LOAD_START(_WAV_CONST_LOAD)
/* END OF EMULATION SUPPORT MARK. */
				
				.mp3_const
				{
					_MP3_CONST_RUN = .;		*(.mp3_const_mark)
						.\LIBs\mp3_far.lib (.const)
						.\LIBs\mp3_far.lib	(.data)
						DECODER__mp3FindSync.obj (.const)
						DECODER__mp3.obj (.const)
						DECODER__mp3media.obj (.const)
						DECODER__mp3first.obj (.const)
					_MP3_CONST_LENGTH = . - _MP3_CONST_RUN;	
/*^           
				} load = PFLASH8 PAGE 0, LOAD_START(_MP3_CONST_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
				} load = PFLASH8 PAGE 0 (NOLOAD), LOAD_START(_MP3_CONST_LOAD)
/* END OF EMULATION SUPPORT MARK. */

				.wma_const
				{
					_WMA_CONST_RUN = .;		*(.wma_const_mark)
					.\LIBs\wma_tni_abr_ndrm_far_rel.l54 (.const)
					.\LIBs\wma_tni_abr_ndrm_far_rel.l54 (sintab)
					.\LIBs\wma_tni_abr_ndrm_far_rel.l54 (sin32TableSection)
					.\LIBs\wma_tni_abr_ndrm_far_rel.l54 (huff_lbr)
					WMA_glue.obj (.const)
				 	DECODER__wma.obj (.const)
				 	DECODER__wmafirst.obj (.const)
				 	DECODER__wmamedia.obj (.const)
					_WMA_CONST_LENGTH = . - _WMA_CONST_RUN;						
/*^           
				} load = PFLASH5 PAGE 0, LOAD_START(_WMA_CONST_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
				} load = PFLASH5 PAGE 0 (NOLOAD), LOAD_START(_WMA_CONST_LOAD)
/* END OF EMULATION SUPPORT MARK. */
		
				.ogg_const
				{
					_OGG_CONST_RUN = .;		*(.ogg_const_mark)
						* (.ogg_tables)
						OGGV_bitwise.obj (.const)
						OGGV_codebook.obj (.const)
						OGGV_dsp.obj (.const)
						OGGV_floor0.obj (.const)
						OGGV_floor1.obj (.const)
						OGGV_info.obj (.const)
						OGGV_mapping0.obj (.const)
						OGGV_mdct.obj (.const)
						OGGV_misc.obj (.const)
						OGGV_res012.obj (.const)
						OGGV_tables.obj (.const)
						OGGV_neuros.obj (.const)
					_OGG_CONST_LENGTH = . - _OGG_CONST_RUN;		
/*^           
				} load = PFLASH4 PAGE 0, LOAD_START(_OGG_CONST_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
				} load = PFLASH4 PAGE 0 (NOLOAD), LOAD_START(_OGG_CONST_LOAD)
/* END OF EMULATION SUPPORT MARK. */
		
				.mpr_const
				{			
					_MPR_CONST_RUN = .;		*(.mpr_const_mark)
						.\LIBs\mpr_far.lib (.const)
						.\LIBs\mpr_far.lib (.data) 
					_MPR_CONST_LENGTH = . - _MPR_CONST_RUN;
/*^           
				} load = PFLASH3 PAGE 0, LOAD_START(_MPR_CONST_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
				} load = PFLASH3 PAGE 0 (NOLOAD), LOAD_START(_MPR_CONST_LOAD)
/* END OF EMULATION SUPPORT MARK. */
			}		
		} /* End of constant group. */
		
		GROUP: /* sync + usb */
		{
			.usb_const
			{			
				_USB_CONST_RUN = .;		*(.usb_const_mark)
					USB_ch9.obj (.const)
					USB_D12.obj (.const)
					USB_main.obj (.const)
					USB_msc.obj (.const)	
					USB_traffic.obj (.const)	
					USB_d12drv.obj (.const)
				_USB_CONST_LENGTH = . - _USB_CONST_RUN;					
/*^           
			} load = PFLASH9 PAGE 0, LOAD_START(_USB_CONST_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
			} load = PFLASH9 PAGE 0 (NOLOAD), LOAD_START(_USB_CONST_LOAD)
/* END OF EMULATION SUPPORT MARK. */

			.sync_const
			{			
				_SYNC_CONST_RUN = .;	*(.sync_const_mark)
					UI_PSF_autosync.obj (.const)
				_SYNC_CONST_LENGTH = . - _SYNC_CONST_RUN;					
/*^           
			} load = PFLASH9 PAGE 0, LOAD_START(_SYNC_CONST_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
			} load = PFLASH9 PAGE 0 (NOLOAD), LOAD_START(_SYNC_CONST_LOAD)
/* END OF EMULATION SUPPORT MARK. */
		}
		
		.diskdb_const
		{			
			_DISKDB_CONST_RUN = .;		*(.diskdb_const_mark)
				SYS_diskDB.obj (.const)
			_DISKDB_CONST_LENGTH = . - _DISKDB_CONST_RUN;					
/*^           
		} load = PFLASH9 PAGE 0, LOAD_START(_DISKDB_CONST_LOAD)
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
		} load = PFLASH9 PAGE 0 (NOLOAD), LOAD_START(_DISKDB_CONST_LOAD)
/* END OF EMULATION SUPPORT MARK. */
	} 

/*^           
	.const: 	{} run = MEMD_CONST PAGE 1, load = MEMP_CONST PAGE 0
	.data:		{} run = MEMD_DATA PAGE 1,  load = MEMP_DATA PAGE 0
/* END OF FLASHING SUPPORT MARK. */

/*^*/           
	.const:		{} > MEMD_CONST	PAGE 1      
	.data:		{} > MEMD_DATA 	PAGE 1
/* END OF EMULATION SUPPORT MARK. */
	
	.bss:			{} > IDATA 	PAGE 1
	.cio:			{} > IDATA	PAGE 1

	/*~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~*/        
}

