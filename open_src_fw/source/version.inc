;******************************************************************************
;                 A S M   H E A D E R    M O D U L E   F I L E
;
;    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.
;
;-------------------------------------------------------------------------------
;REVISIONS:
;2.00		09/26/2003      Michael Gao
;			Initial Creation.
;
;2.01		01/12/2004		Michael Gao
;			Re-release with latest bootloader 3.08.
;
;2.02		01/12/2004		Michael Gao
;			AUDIO_control.c
;			CODEC_config.c, coder.h, encoder.h
;			HDD_bkpkIsr.c, hdd.h
;			SYS_diskDb.c, SYS_hwInit.c. SYS_main.c, SYS_kickoff.c, SYS_main.h
;			UI_parent.c, UI_PSF_play.c, UI_PSF_radio.c.
;			UI_PSF_hisiDone.c
;			USB_cableDetec.c.
;
;2.03		01/14/2004		Michael Gao
;			AUDIO_control.c, CODEC_config.c
;			feature.h, main.c
;			SYS_kickoff.c, SYS_main.h.
;			UI_SF_null.c, UI_PSF_play.c, UI_PSF_recorddone.c, UI_PSF_hisidone.c
;			UI_playQueue.c
;
;2.04		01/14/2004		Michael Gao
;			AUDIO_control.c, DECODER_main.c, DB_deleteRecord.c, FAT_delete.c
;			SYS_diskDB.c, SYS_main.c, SYS_params.c, sys_main.h
;			UI_PSF_play.c, UI_SF_dbmenu.c, UI_CSF_null.c, UI_ear.c
;			UI_playQueue.c
;
;2.05		01/20/2004		Michael Gao
;			AUDIO_control.c, SYS_main.h, SYS_hwiInit.c, SYS_params.c
;			UI_insertRecord.c, UI_SF_menu.c, UI_SF_dbmenu.c, UI_playQueue.c
;			UI_MSF_shuffle.c
;
;2.06		01/26/2004		Michael Gao
;			audio.h, AUDIO_control.c, DECODER_getData.c, ENCODER_config.c
;			fat_mbr.inc, timer.h, message.h
;			SYS_hardware.h, SYS_clock.h, SYS_main.c, SYS_kickoff.c
;			UI_PSF_hisi.c, UI_PSF_record.c, UI_PSF_sleep.c, UI_parent.c, UI_PSF_null.c
;			wma_ti.c
;
;2.07		01/30/2004		Michael Gao
;			AUDIO_control.c, AUDIO_interface.c, coder.h, 
;			BAT_main.c, 
;			decoder.h, DECODER_getData.c, DECODER_config.c, 
;			encoder.h, ENCODER_config.c, ENCODER_putData.c, 
;			HDD_setPowerMode.c, MENU_statusBar.c, MENU_create.c, MENU__playMenu.c
;			KBD_main.c, LCD_main.c
;			SYS_autoff.c, SYS_diskDb.c, SYS_hiddenfeature.h, SYS_main.c
;			tmplt_player.inc, ui.h, UI_CSF_msgbox.c, UI_globals.c, UI_playQueue.c, 
;			UI_PSF_play.c, UI_MSF_eq.c, UI_PSF_sleep.c, UI_playQueue.c, 
;			UI_PSF_hisi.c, UI_PSF_recording.c
;
;2.08		02/09/2004		Michael Gao
;			audio.h, AUDIO_interface.c, BAT_main.c, DECODER_getData.c, DECODER__mp3.c
;			DB__insert2leaf.c
;			fat.h, FAT__flush.c, FAT_mountdisk.c
;			keyboard.h, KBD_main.c
;			playQ.h
;			SYS_mian.c, SYS_params.c, sys_main.h, timer.h,
;			UI_child.c, UI_CSF_null.c, UI_parent.c, US_SF_dbmenu.c
;			UI_playQueue.c, UI_PSF_play.c, UI_PSF_sleep.c, UI_SF_menu.c
;			UI_parent.c
;
;2.09		02/13/2004		Michael Gao
;			audio.h, AUDIO_control.c, 
;			codec.h, CODEC_config.c, CODEC_playHdl.c, CODEC_data.c
;			DECODER_config.c, DECODER_getData.c, eeprom.h, 
;			generic.h, GEN_string.c, GEN_createSizeString.c, KBD_main.c, 
;			menu.h, MENU__properties.c, MENU_statusBar.c
;			PIPE_manager.c
;			sys_main.h, SYS_diskDb.c, SYS_registration.c, SYS_serialNumber.c
;			SYS_param.c SYS_main.c
;			tmplt.h, tmplt_player.inc, tmplt_tuner.inc,
;			UI_MSF_main.c, UI_PSF_NULL.c, UI_PSF_play.c, UI_PSF_radio.c, UI_SF_menu.c
;			wma_ti.c

;			( I actually am not sure what I did to the following files makes 
;				sense or not, all out of my wild guess to fix the long
;				OGG fast/forward and time display bug ).
;			OGGV_floor0.c, OGGV_floor1.c, OGGV_info.c, OGGV_res012.c
;			OGGV_neuros.c 
;
;2.10		02/20/2004		Michael Gao
;			audio.h, AUDIO_control.c, DECODER_getData.c, DECODER__mp3.c
;			hdd.h, HDD_flush.c, HDD_readSec.c, HDD_setPowerMode.c, HDD_writeSec.c
;			menu.h MENU_action.c, MENU__listMenu.c
;			nand.h, NAND_flush.c, NAND_readSec.c, NAND_writeSec.c
;			SYS_main.c
;			UI_MSF_eq.c, UI_SF_dbMenu.c, UI_PSF_play.c,
;
;2.11		02/27/2004		Michael Gao
;			AUTOSCAN_main.c, AUTOSCAN_genMetrics.asm, AUDIO_energy.asm,
;			AUDIO_control.c,
;			DECODER_getData.c, FMXMIT module (with enhanced MyFi support).
;			SYS_biosHack.asm, SYS_hardware.h, SYS_serialNumber.c
;			UI_PSF_play.c, UI_SF_menu.c
;
;2.12		03/12/2004		Michael Gao
;			AUDIO_control.c,
;			battery.h, BAT_main.c
;			coder.h, CODEC_playHdl.c, CODEC_config.c, 
;			decoder.h, DECODER_getData.c, DECODER_main.c, DECODER__mp3.c
;			ENCODER__wav.c, ENCODER__mp3.c,
;			FAT_fclose.c,
;			generic.h, GEN_mark.asm
;			hdd.h, HDD_setPowerMode.c, HDD_readSec.c, HDD_writeSec.c
;			message.h
;			nand.h, NAND_mount.c
;			OGGV_neuros.c
;			sys_main.h, SYS_main.c, SYS_param.c, SYS_diskDb.c
;			timer.h,
;			UI_CSF_myfiChannel.c, UI_CSF_xim.c, UI_PSF_null.c, UI_PSF_play.c, 
;			UI_PSF_radio.c,
;			UI_PSF_record.c, UI_SF_menu.c, UI_SF_autoscan.c
;			wma_ti.c
;			carriergen.asm
;			xmit_modulator.asm, xmit_modulator_2.asm,xmit_preemphasisfir.asm
;			
;2.13		03/26/2004		Michael Gao
;			audio.h, AUDIO_control.c, AUDIO_speed.c, AUDIO_speedFIR.asm
;			AUDIO_interface.c
;			CODEC_init.c
;			DB_insertRecord.c,
;			FAT__freeClusNum.c, FAT_mountDisk.c
;			HDD_setPowerMode.c, HDD_format.c
;			MSG_main.c
;			sys_main.h, SYS_diskDb.c, SYS_main.c, SYS_params.c, sys_param.h
;			SYS_hwInit.c
;			ui.h, UI_PSF_hisi.c, UI_PSF_hisidone.c, UI_PSF_record.c, 
;			UI_PSF_play.c, UI_insertRecord.c, UI_playQueue.c
;			UI_PSF_recorddone.c, UI_playQueue.c, UI_generic.c, UI_presetMgmt.c
;			xmit_modulator_2.asm,
;
;2.14		04/09/2004		Michael Gao
;			audio.h, AUDIO_speed.c, AUDIO_speedFIR.asm, AUDIO_control.c
;			BAT_main.c
;			decoder.h, DECODER__mp3.c, DECODER__wav.c, DECODER__wma.c
;			DB_add2child.c
;			FAT_fread.c, FAT_fseek.c
;			generic.h, GEN_mark.asm, GEN_xdata.asm, GEN_stack.c
;			message.h
;			menu.h, MENU_create.c, MENU_statusbar.c, MENU__msgbox.c
;			MENU__dbRecordInfo.c
;			OGGV_neuros.c
;			sys_main.h, SYS_params.c, SYS_main.c
;			tmplt_player.inc, tmplt.h, tmplt_table.inc, tmplt_ximtxt.inc
;			TMR_main.c
;			ui.h, UI_globals.c, UI_presetMgmt.c, UI_PSF_play.c, UI_PSF_null.c
;			UI_SF_menu.c, UI_PSF_autosync.c, UI_CSF_msgbox.c, UI_CSF_myfiChannel.c
;			UI_CSF_volume.c, UI_CSF_xim.c, UI_playQueue.c, UI_child.c,
;			usb.h
;			xim.inc, xim.h
;
;2.15		04/28/2004		Michael Gao
;			AUDIO_control.c
;			FAT_formatDisk.c
;			HDD_readSec.c, HDD_writeSec.c, HDD_setPowerMode.c, HDD__waitReady.c
;			SYS_diskDb.c
;			UI_PSF_radio.c, UI_PSF_play.c, UI_CSF_volume, UI_CSF_myfiChannel.c
;			UI_CSF_msgbox.c, UI_CSF_xim.c
;
;2.16		05/11/2004		Michael Gao
;			BAT_main.c
;			ENCODER_putData.c
;			fat.h
;			hdd.h
;			menu.h
;			message.h
;			ui.h, playQ.h, UI_m3u.c, UI_PSF_null.c, UI_parent.c, UI_CSF_xim.c, 
;			UI_SF_menu.c, UI_MSF_diag_hdd.c, UI_playQueue.c, UI_PSF_play.c
;			UI_SF_dbmenu.c
;			sys_main.h, SYS_diskDb.c, SYS_main.c
;			tmplt_msgbox.inc, tmplt_player.inc, tmplt_ximtxt.inc, tmplt_m3u.inc
;			tmplt_table.inc, tmplt_diagnosis.inc
;
;2.17		05/19/2004		Michael Gao
;			DECODER_getData.c
;			generic.h, GEN_xdata.asm
;			lcd.h
;			message.h
;			menu.h, MENU__listMenu.c, MENU__playMenu.c, MENU_action.c
;			nand.h, NAND_revive.c
;			SYS_diskDb.c
;			timer.h
;			tmplt_player.inc
;			UI_SF_menu.c, UI_SF_dbmenu.c, UI_m3u.c, m3u.h
;			UI_CSF_xim.c, UI_CSF_volume.c, UI_CSF_myfiChannel.c, UI_CSF_msgbox.c
;			UI_PSF_play.c
;
;2.18		06/01/2004		Michael Gao
;			AUDIO_control.c
;			codec.h, CODEC_config.c, CODEC_data.c, CODEC_playHdl.c
;			FAT_finsert.c, FAT_formatDisk.c
;			generic.h, GEN_mark.asm
;			nand.h, NAND__checkID.c
;			profiler.h, profiler.c
;			sys_main.h, SYS_diskDb.c
;			tmplt.h, tmplt_player.inc
;			ui.h, UI_globals.c
;			UI_MSF_audio.c, UI_MSF_main.c, UI_PSF_play.c, UI_PSF_radio.c
;			
;2.19		06/03/2004		Michael Gao
;			battery.h, BAT_main.c
;			ENCODER_putData.c
;			FAT_formatDisk.c
;			menu_assert.h, MENU__overlap.c, MENU_create.c
;			UI_CSF_msgbox.c, UI_PSF_hisi.c, UI_PSF_record.c
;
;2.20		06/07/2004 		Michael Gao
;			FAT_formatDisk.c
;			NAND__eraseBlock.c, NAND__rwRedundant.c, NAND__rwSec.c
;
;2.21		06/10/2004 		Michael Gao
;			battery.h 
;			db.h, DB_globals.c
;			FAT_freeSpace.c, FAT__releaseClus.c, FAT__updateFAT.c
;			MENU_statusBar.c
;			nand_assert.h
;			sys_main.h, sys_param.h, sys_clock.h, SYS_diskDb.c
;			UI_playQueue.c, UI_msgbxCreate.c, UI_generic.c, UI_PSF_null.c
;
;2.22		06/29/2004 		Michael Gao
;			CODEC_radioHdl.c,
;			db.h, DB_getMdbByRecord.c, DB_getField.c
;			ENCODER__wav.c
;			FAT__createFile.c, FAT_fopen.c, KBD_main.c
;			menu.h, MENU_statusBar.c,
;			message.h
;			sys_param.h, sys_main.h, SYS_diskDb.c, SYS_params.c, SYS_main.c, 
;			SYS_kickoff.c
;			tmplt.h, tmplt_xim.inc, tmplt_player.inc
;			ui.h, UI_CSF_xim.c, UI_PSF_play.c, UI_SF_dbmenu.c, UI_PSF_record.c
;			UI_PSF_sleep.c, UI_PSF_null.c, UI_PSF_recordDone.c, UI_child.c
;			usb.h, USB_cableDetect.c
;			xmit_modulator.asm
;	
;2.23		07/29/2004 		Michael Gao
;
;			SYS_main.c
;			UI_MSF_backlight.c
;
;******************************************************************************/
;
;; This defines the firmware version, which may contain up to 20 characters.
	.def _text_OSversion

;; bobris: keep an even number of characters (Properties appends the USB 2.0
;; backpack version after the last packed word).
;; bobris: 2.29 = one above the last official release (2.28); the code base is 2.23.
_text_OSversion:	.pstring "2.29-bobris12"
					.word	0

;-------------------------------------------------------------------------------
	.def _text_versionFname
;; This defines the version.txt file name.
_text_versionFname: .string "version.txt"
					.word   0

	.def _text_snFname
;; This defines the sn.txt file name.
_text_snFname: 		.string "sn.txt"
					.word   0
					
	.def _text_syncDir
_text_syncDir:		.string "WOID_SYNC"
					.word	0

	.def _text_dbDir
_text_dbDir:		.string "WOID_DB"
					.word	0
					
	.def _text_hisiDir
_text_hisiDir:		.string "WOID_HISI"
					.word	0

	.def _text_recordDir
_text_recordDir:	.string "WOID_RECORD"
					.word	0

	.def _text_firmwareDir
_text_firmwareDir:	.string "FIRMWARE"
					.word	0


	.def _text_pc2neurosEar
_text_pc2neurosEar:	.string "PC2WOID.EAR"
					.word	0
																				
	.def _text_neuros2pcEar
_text_neuros2pcEar:	.string "WOID2PC.EAR"
					.word	0
	
	.def _text_logfname
_text_logfname:		.string "WOID.LOG"
					.word   0

	.def _text_regfname
_text_regfname:		.string "neuros.rgs"
					.word   0

	.def _text_audioNdbFname
_text_audioNdbFname:		.string "audio.ndb"
					.word 	0	
												
	.def _text_audioMriFname
_text_audioMriFname:		.string "audio.mri"
					.word 	0	

	.def _text_audioSsiFname
_text_audioSsiFname:		.string "audio.ssi"
					.word 	0	

	.def _text_artistCpiFname
_text_artistCpiFname:		.string "artist.cpi"
					.word 	0	

	.def _text_artistCsiFname
_text_artistCsiFname:		.string "artist.csi"
					.word 	0	

	.def _text_genrePsiFname
_text_genrePsiFname:		.string "genre.psi"
					.word 	0	

	.def _text_albumPsiFname
_text_albumPsiFname:		.string "album.psi"
					.word 	0	

;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
;*****************************************************************************/
