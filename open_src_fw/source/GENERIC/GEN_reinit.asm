;******************************************************************************
;                           A S M   M O D U L E   F I L E
;
;    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.
;
;-------------------------------------------------------------------------------
;REVISIONS:
;			2003/10/12		Michael Gao
;					Recreated to merge into task support.
;******************************************************************************/
;	
;/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
	.include "../feature.inc"
	.include bios.h54

        .c_mode
        .mmregs

;/*-- FUNCTIONS ---------------------------------------------------------------*/
;
;/******************************************************************************
;FUNCTION: 		void GEN_reinit(OBJ_ID id)
;
;  Function reload the initialization table for specified object. This is 
;	written to support unioned data objects that have initialized value.
;*******************************************************************************/ 
	
;;
; Initialization table definitions.
	.sect 	".sync_init_start_mark"
	.label 	_SYNC_INIT_START
	.sect 	".sync_init_end_mark"
	.label 	_SYNC_INIT_END
	
	.sect 	".usb_init_start_mark"
	.label 	_USB_INIT_START
	.sect 	".usb_init_end_mark"
	.label 	_USB_INIT_END
	
	.sect 	".diskdb_init_start_mark"
	.label 	_DISKDB_INIT_START
	.sect 	".diskdb_init_end_mark"
	.label 	_DISKDB_INIT_END

	.sect 	".db_init_start_mark"
	.label 	_DB_INIT_START
	.sect 	".db_init_end_mark"
	.label 	_DB_INIT_END
		
	.sect 	".mp3_init_start_mark"
	.label 	_MP3_INIT_START
	.sect 	".mp3_init_end_mark"
	.label 	_MP3_INIT_END

	.if WAV_SUPPORT
	.sect 	".wav_init_start_mark"
	.label 	_WAV_INIT_START
	.sect 	".wav_init_end_mark"
	.label 	_WAV_INIT_END
	.endif
	
	.sect 	".lcd_init_start_mark"
	.label 	_LCD_INIT_START
	.sect 	".lcd_init_end_mark"
	.label 	_LCD_INIT_END

	.sect 	".menu_init_start_mark"
	.label 	_MENU_INIT_START
	.sect 	".menu_init_end_mark"
	.label 	_MENU_INIT_END

	.sect 	".ui_init_start_mark"
	.label 	_UI_INIT_START
	.sect 	".ui_init_end_mark"
	.label 	_UI_INIT_END

	.if WMA_SUPPORT
	.sect 	".wma_init_start_mark"
	.label 	_WMA_INIT_START
	.sect 	".wma_init_end_mark"
	.label 	_WMA_INIT_END
	.endif
	
	.if OGG_SUPPORT
	.sect 	".ogg_init_start_mark"
	.label 	_OGG_INIT_START
	.sect 	".ogg_init_end_mark"
	.label 	_OGG_INIT_END
	.endif

	.sect 	".mpr_init_start_mark"
	.label 	_MPR_INIT_START
	.sect 	".mpr_init_end_mark"
	.label 	_MPR_INIT_END	
	
	.if WAV_SUPPORT
	.sect 	".wavr_init_start_mark"
	.label 	_WAVR_INIT_START
	.sect 	".wavr_init_end_mark"
	.label 	_WAVR_INIT_END
	.endif
	
	.sect 	".encoder_init_start_mark"
	.label 	_ENCODER_INIT_START
	.sect 	".encoder_init_end_mark"
	.label 	_ENCODER_INIT_END

;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

	.sect ".sram0_resident"  
	
;; !!NOTE: THIS TABLE MUST MATCH THE ENUMERATION DEFINED IN generic.h!!	

__OBJ_INIT_DATA_START_TABLE:	

	.long _SYNC_INIT_START		;SYNC_OBJ
	.long	_SYNC_INIT_END
	.long _USB_INIT_START		;USB_OBJ
	.long	_USB_INIT_END
	
	.long _DISKDB_INIT_START	;DISKDB_OBJ
	.long	_DISKDB_INIT_END

	.long _DB_INIT_START		;DB_OBJ
	.long	_DB_INIT_END

	.long	_MP3_INIT_START		;MP3_DECODER_OBJ
	.long _MP3_INIT_END

	.long	_LCD_INIT_START		;LCD_OBJ
	.long _LCD_INIT_END

	.long	_MENU_INIT_START	;MENU_OBJ
	.long _MENU_INIT_END

	.long	_UI_INIT_START		;UI_OBJ
	.long _UI_INIT_END

	.if WAV_SUPPORT
	.long	_WAV_INIT_START		;WAV_DECODER_OBJ
	.long _WAV_INIT_END
	.endif
	
	.if WMA_SUPPORT
	.long	_WMA_INIT_START		;WMA_DECODER_OBJ
	.long _WMA_INIT_END
	.endif

	.if OGG_SUPPORT
	.long	_OGG_INIT_START		;OGG_DECODER_OBJ
	.long _OGG_INIT_END
	.endif

	.long _ENCODER_INIT_START  	;ENCODER_OBJ
	.long _ENCODER_INIT_END
	
	.long	_MPR_INIT_START		;MP3_ENCODER_OBJ
	.long _MPR_INIT_END
	
	.if WAV_SUPPORT
	.long _WAVR_INIT_START		;WAV_ENCODER_OBJ
	.long	_WAVR_INIT_END
	.endif
	
;;!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
;;
; 	        
        .def 		_GEN_reinit
        
_GEN_reinit:
		
		pshm		ST0
		pshm		ST1  

			sftl		A, #2    
			LDX     #__OBJ_INIT_DATA_START_TABLE,16,B             
      		OR      #__OBJ_INIT_DATA_START_TABLE,B,B
			ADD		B, A

			; load start module.
			reada		*(BH)
			add		#1, A
			reada		*(BL)
			
			; store away end address.
			add		#1, A
			reada		*(AR4)
			add		#1, A
			reada		*(AR5)


     	ld		B, A
     	B     reinit_start             	; start processing 

loop_reinit:

        READA   *(AR2)                  ; AR2 = address
        ADD     #1,A                    ; A += 1

        RPT     *(AR3)                  ; repeat length+1 times
        	READA   *AR2+                  ; copy from table to memory

        ADD     *(AR3),A                ; A += length (READA doesn't change A)
        ADD     #1,A                    ; A += 1

reinit_start:

				;Check end address
				ld		*(AR4), 16, B
				or		*(AR5), B
				
				sub	A, B
					bc		reinit_done, BLEQ			
	
				; Check if we hit the end.		
	        	READA   *(AR3)                  ; AR3 = length
	        	ADD     #1,A                    ; A += 1
	        	
	        	; length == 0 indicates end of table
	        	BANZ    loop_reinit,*AR3-       ; if (length-- != 0) continue 
			
reinit_done:

		popm	ST1
		popm	ST0

		fret

			
;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
;*****************************************************************************/
