-i .\debug\neuros200.out
-map .\build\output\neuros_noload.map
-order LS
ROMS
{
        NEUROS_FLASH:	org = 0h, len = 07fffffh, romwidth = 16
		        files = { .\build\output\neuros_noload.hex }
}

SECTIONS
{
	.tmplt_volatile
	.mbr_table
	.tmplt_table
	.tmplt_player
	.tmplt_player2
	.tmplt_diagnosis
	.tmplt_autosync
	.tmplt_tuner
	.tmplt_recorder
	.tmplt_msgbox
	.tmplt_volume
	.tmplt_ximtxt
	.tmplt_hisi
	.tmplt_bobris
	.font_table
	.font_sect
	
	huffromsection1mono
    	huffromsection1diff
    	huffromsection2mono
    	huffromsection2diff
    	huffromsection3
	
	.sync_code_sect
	.play_code_sect
	.radio_code_sect
	.sleep_code_sect
	.encoder_init_code_sect
	.record_code_sect
	.recorddone_code_sect
	.hisi_code_sect
	.hisidone_code_sect
	
	.autoscan_code_sect
	.dbmenu_code_sect
	.powerup_code_sect
	.smenu_code_sect
		.audiomenu_code_sect
		.autoff_code_sect
		.backlight_code_sect
		.bkpkswap_code_sect
		.contrast_code_sect
		.datetime_code_sect
		.dbrecordinfo_code_sect
		.diaghdd_code_sect
		.diagnand_code_sect
		.diagnosis_code_sect
		.djmenu_code_sect
		.playqmenu_code_sect
		.eqmenu_code_sect
		.hisimenu_code_sect
		.mainmenu_code_sect
		.myfimenu_code_sect
		.presetreview_code_sect
		.properties_code_sect
		.recquality_code_sect
		.repeat_code_sect
		.settings_code_sect
		.shuffle_code_sect
		.synclog_code_sect
	
	.myfichannel_code_sect
	.volume_code_sect
	.msgbox_code_sect
	.xim_code_sect
	
	.diskdb_code_sect
	.usb_code_sect:
	.tuner_code_sect
	.encoder_code_sect
	.mpr_code_sect
	.wavr_code_sect
	.decoder_code_sect
	.ogg_code_sect
	.flac_code_sect
	.wma_code_sect
	.wav_code_sect
	.mp3_code_sect
	
	.wav_cinit
	.mp3_cinit
	.wma_cinit
	.ogg_cinit
	.mpr_cinit
	.wavr_cinit
	.encoder_cinit
	.lcd_cinit
	.menu_cinit
	.ui_cinit
	.disk_cinit
	.diskdb_cinit
	.db_cinit
	.sync_cinit
	.usb_cinit
	
	.wav_const
	.mp3_const
	.wma_const
	.ogg_const
	.mpr_const
	.usb_const
	.sync_const
	.diskdb_const
}


