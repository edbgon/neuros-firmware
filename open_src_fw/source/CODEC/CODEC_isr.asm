;******************************************************************************
;                           A S M   M O D U L E   F I L E
;
;    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.
;
;-------------------------------------------------------------------------------
;REVISIONS:
;			2003/11/03		Michael Gao
;					Recreated to merge into task support.
;
;******************************************************************************/
;	
;/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
	.include "../feature.inc"
	
        .def   _CODEC_isrTx		; DMA3 
        .def 	_CODEC_isrRx	; DMA4 
        .ref   _SWI_pcm
        .ref	_SWI_data
        .ref   _Pcm             

;;
;; Definition has to match that in codec.h.
HAVE_NEXT_BLOCK		.set 0x0001
STARTED_NEXT_BLOCK	.set 0x0002
UPPER_HALF_BUF		.set 0x0004
IS_MUTED			.set 0x0008
;;---------------------------------------------------------------------------
                          
; "COPY" of pcm_global structure definition in Codec task
pcm_globals	.struct
FLAG		.word
			.endstruct

	.sect ".saram0_3_resident"

;;_CODEC_isrTx
;~~~~~~~~~~
_CODEC_isrTx:

	HWI_enter C54_CNOTPRESERVED, 0xffff

   	;Set flag to start next block
		xorm	#STARTED_NEXT_BLOCK, *(_Pcm + pcm_globals.FLAG)
     	
     	stm     #_SWI_pcm, AR2
     	SWI_post              							; Post SWI_pcm

 	HWI_exit C54_CNOTPRESERVED, 0xffff  

        
;;_CODEC_isrRx
;~~~~~~~~~~~~~
_CODEC_isrRx:

  	HWI_enter C54_CNOTPRESERVED, 0xffff

   	; Set flag to indicate Buffer position
     	xorm    #UPPER_HALF_BUF, *(_Pcm + pcm_globals.FLAG) 

		ld		#1h, A
     	stm     #_SWI_data, AR2
     	SWI_andn

      stm     #_SWI_pcm, AR2
      SWI_post              							; Post SWI_pcm

 	HWI_exit C54_CNOTPRESERVED, 0xffff

		
;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
;*****************************************************************************/

