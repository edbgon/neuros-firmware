;******************************************************************************
;                           A S M   M O D U L E   F I L E
;
;    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.
;
;-------------------------------------------------------------------------------
;REVISIONS:
;		09/26/2003      Michael Gao
;		Initial Creation.
;		05/15/2004 		Michael Gao
;		Added string length check function.
;******************************************************************************/
;	
;/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
	.include "../feature.inc"
	
	.if _BOOTLOADER
	
	.else
	
	.include "../menu/tmplt_autosync.inc"
	.include "../menu/tmplt_player.inc"
	.include "../menu/tmplt_volatile.inc"
	.include "../menu/tmplt_diagnosis.inc"
	.include "../menu/tmplt_tuner.inc"
	.include "../menu/tmplt_recorder.inc"
	.include "../menu/tmplt_hisi.inc"
	.include "../menu/tmplt_msgbox.inc"
	.include "../menu/tmplt_volume.inc"
	.include "../menu/tmplt_ximtxt.inc"
	.include "../menu/tmplt_table.inc"	
		.if M3U_SUPPORT
		.include "../menu/tmplt_m3u.inc"
		.endif
	.endif
	
	.include "../fat/fat_mbr.inc"

;/*-- FUNCTIONS ---------------------------------------------------------------*/
;
;/******************************************************************************
;FUNCTION: 		USHORT GEN_readXdata(ULONG dptr, USHORT * pData, USHORT dataNum)
;    
;INPUTS:		dptr,		src data pointer.
;				pData,		dst data pointer
;				dataNum,	number of data to be read.
;
;RETURN:		number of data read.
;*******************************************************************************/ 
	
	.mmregs    
	
	.sect ".saram0_3_resident"

;/******************************************************************************
;FUNCTION: 		USHORT GEN_readXstr(ULONG dptr, USHORT * pData, USHORT dataNum)
;    
;				Functions reads external NULL terminated string data.
;
;INPUTS:		dptr,		src data pointer.
;				pData,		dst data pointer
;				dataNum,	max number of data to be read.
;
;RETURN:		number of data read including NULL terminator.
;*******************************************************************************/ 
	
	
	.def  _GEN_readXstr

;;_GEN_readXstr
;~~~~~~~~~~~~~~~~~~
_GEN_readXstr:
	
	pshm		ST0
	pshm		ST1  
	
		;nop	
		;################################
		; if(A <= 0xFFFF)
		;	read from OVLY data space.
		ld A, -16, B    
		bc __readXstr_ext, BNEQ

__readXstr_int: ;; read internal data.
		stlm A, AR4	; source data pointer.
		ld #0, A
		;nop	
		;nop    
		;xc 2, BEQ
		;	add #1,16, A

__readXstr_ext:		
	.if __far_mode    		; extra stack ops for XPC
		mvdk	4, *(AR3)	; dst data pointer.
		ld		5, B		; dataNum
	.else        
		mvdk	3, *(AR3)	; dst data pointer. 
		ld		4, B		; dataNum
	.endif  

		bc		__read_NullTerminated, BNEQ

		ld	 #0, A
		b		__readXstr_done
		
__read_NullTerminated:        
	stlm	B, AR2

	bc	__readXstr_d2d, AEQ
	
	pshm	AG
	pshm	AH
	pshm	AL	
	
__readXstr_continue:		
	
		reada	*AR3

		mar		*AR2-
		ldm		AR2, B
		bc		__readXstr_reachLimit, BEQ

		;nop
		ld		*AR3+, B                
			
		bcd		__readXstr_continue, BNEQ	
			add		#1, A

__readXstr_reachLimit:		
	popm	BL
	popm	BH
	popm	BG  
	sub	B, A

__readXstr_done:			

	popm		ST1
	popm		ST0  		

	.if __far_mode 
		fret
	.else		       
		ret  
	.endif  

__readXstr_d2d:
	mvdd	*AR4+, *AR3
	add #1, A
	mar		*AR2-
	ldm		AR2, B
	
	bc		__readXstr_done, BEQ
	
	;nop
	ld		*AR3+, B      
		        
	bc		__readXstr_d2d, BNEQ
		
	B		__readXstr_done


;/******************************************************************************
;FUNCTION: 		USHORT GEN_xStrLen(ULONG dptr)
;    
;				Functions returns external NULL terminated string length in character.
;
;INPUTS:		dptr,		data pointer.
;
;*******************************************************************************/ 
	
	.def  _GEN_xStrLen

;;_GEN_readXstr
;~~~~~~~~~~~~~~~~~~
_GEN_xStrLen:
	
	pshm		ST0
	pshm		ST1  
	
	stlm A, AR4
		
		;nop	
		;################################
		; if(A <= 0xFFFF)
		;	read from OVLY data space.
		ld A, -16, B    
		bc __checkXstr_d2d, BEQ

	reada	*(AR2)
	b __packCheck
	
__checkXstr_d2d:
	mvdk *AR4+, *(AR2)
	
__packCheck:	

	banz	__checkXstr_pack, *AR2

	ld #0, B
	b __checkXstr_done
		
__checkXstr_pack:
		andm #0ff00h, *(AR2)
		banz	__checkXstr_packed, *AR2
		stm #1, AR3
		b __checkXstr_cont
			
__checkXstr_packed:
		stm #2, AR3
	
__checkXstr_cont:		
		bc __check_d2d_continue, BEQ

		ld  #0, B
__checkXstr_continue:		
		reada	*(AR2)
		add		#1, A
		add *(AR3), B
		banz	__checkXstr_continue, *AR2
			
__checkXstr_done:
	ld B, A
	popm		ST1
	popm		ST0  		

	.if __far_mode 
		fret
	.else		       
		ret  
	.endif  

__check_d2d_continue:	
		add *(AR3), B
		mvdk *AR4+, *(AR2)
		banz	__check_d2d_continue, *AR2
		
	B	__checkXstr_done

;
;/******************************************************************************
;FUNCTION: 		void GEN_writeXdata(ULONG dptr, USHORT * pData, USHORT dataNum)
;    
;INPUTS:		dptr,		dst data pointer.
;				pData,		src data pointer
;				dataNum,	number of data to write.
;
;*******************************************************************************/ 

	.def 	_GEN_writeXdata

;~~~~~~~~~~~~~~~~~~~~
_GEN_writeXdata:

	pshm ST0
	pshm ST1

	nop
		
	.if __far_mode    ; extra stack ops for XPC
		mvdk	4, *(AR3)	; pBuf
		mvdk	5, *(AR2)	; wordNum
	.else        
		mvdk	3, *(AR3)	; pBuf
		mvdk	4, *(AR2)	; wordNum
	.endif  
	
	nop
	
	banz	xdata_write_begin, *AR2 ;; if AR2 == 0, return.

	;.if __far_mode 
	;	fret
	;.else		       
	;	ret  
	;.endif  
	b xdata_write_end

xdata_write_begin:
		
	mar 	*AR2-
	
	nop
	
	.if 0 ; make it interruptable.
	
        rpt		*(AR2)
			writa	*AR3+ 
	.else
	
		mvkd	*(AR2), *(BRC)
		nop
		rptb	#xdata_write_end -1
		
xdata_write_start:

			writa	*AR3+
			add 	#1, A
	
	.endif
xdata_write_end:	

	popm ST1
	popm ST0
			
	.if __far_mode 
		fret
	.else		       
		ret  
	.endif  


;
;/******************************************************************************
;FUNCTION: 		long GEN_getIgbl(void * pGbl, void * pDst, int wordNum )
;    
;INPUTS:		pGbl,		global variable address.
;				pDst,		destination address.
;				wordNum,	number of words.
;
;RETURN:		Value of global that sits in internal page.
;*******************************************************************************/ 
;;
;; Function read internal globals.
	.def _GEN_getIgbl
_GEN_getIgbl:

	pshm ST0
	pshm ST1
	AND #0ffffH, A
	OR #1, 16, A
	
	.if __far_mode    		; extra stack ops for XPC
		mvdk	4, *(AR2)	; AR2 points to pDst
		mvdk    5, *(AR3)	
	.else        
		mvdk	3, *(AR2)	; AR2 points to pDst
		mvdk    4, *(AR3)	
	.endif
	
	mar *AR3-
	
	rpt *(AR3)
		READA *AR2+

	popm ST1
	popm ST0
	
	.if __far_mode 
		fret
	.else		       
		ret  
	.endif  

	.if 0
;/******************************************************************************
;FUNCTION: 		long GEN_getXgbl(void * pGbl, pDst, wordNum )
;    
;INPUTS:		pGbl,		global variable address.
;				pDst,		destination address.
;				wordNum,	number of words.
;
;RETURN:		Value of global that sits in external page.
;*******************************************************************************/ 
;;
;; Function read external globals.
	.def _GEN_getXgbl
_GEN_getXgbl:

	pshm ST0
	pshm ST1
	
	AND #0ffffH, A
	OR #11H, 16, A
	
	.if __far_mode    		; extra stack ops for XPC
		mvdk	4, *(AR2)	; AR2 points to pDst
		mvdk    5, *(AR3)	
	.else        
		mvdk	3, *(AR2)	; AR2 points to pDst
		mvdk    4, *(AR3)	
	.endif
	
	mar *AR3-
	
	rpt *(AR3)
		READA *AR2+

	popm ST1
	popm ST0
	
	.if __far_mode 
		fret
	.else		       
		ret  
	.endif  

			
	.endif
;
;/******************************************************************************
;FUNCTION: 		void GEN_rdSRAMandDeinterleave(ULONG dptr, USHORT * pData, USHORT dataNum)
;    
;INPUTS:		dptr,		src data pointer.
;				pData,		dst data pointer
;				dataNum,	number of data
;
;*******************************************************************************/ 
	.def  _GEN_rdSRAMandDeinterleave

;; Function reads LRLRLR... to LLLRRR
;~~~~~~~~~~~~~~~~~~
_GEN_rdSRAMandDeinterleave:
	
	pshm		ST0
	pshm		ST1  
		nop
			
	.if __far_mode    		; extra stack ops for XPC
		mvdk	4, *(AR3)	; dst data pointer.
		mvdk	5, *(AR2)	; wordNum
	.else        
		mvdk	3, *(AR3)	; dst data pointer. 
		mvdk	4, *(AR2)	; wordNum
	.endif  
		nop
		
	ldm AR2, B				; wordNum/2
	sftl B, -1
	stlm B, AR2				
	nop
	ld A, B	; save the SRAM data pointer.
	
	banz	__readAndDeinterleave_begin, *AR2 ;; if AR2 == 0, return.
	b __readAndDeinterleave_done

__readAndDeinterleave_begin:
	
	mar 	*AR2-
		nop
		nop
	mvkd	*(AR2), *(BRC)
	mvmm AR2, AR4		; save a copy of wordNum.	
	nop	
	rptb #__readBlock1_done -1				
		reada	*AR3+
		add 	#2, A
__readBlock1_done:

	add #1, B
	ld	B, A
	mvkd *(AR4), *(BRC)
		nop
		nop
	rptb	#__readBlock2_done -1				
		reada	*AR3+
		add 	#2, A
__readBlock2_done:	

__readAndDeinterleave_done:

	popm		ST1
	popm		ST0  		
	.if __far_mode 
		fret
	.else		       
		ret  
	.endif  

;;--------------------------------------------------------------
;; Somehow this does not work.
	;.sect ".iprog_resident"
;; But the point is to make sure the following code resident
;; in IPROG, since BTLDR_backup needs to toggle DROM bit to 
;; access FLASH, while this function is used.
	.text
	.def  _GEN_readXdata

;;_GEN_readXdata
;~~~~~~~~~~~~~~~~~~
_GEN_readXdata:
	
	pshm		ST0
	pshm		ST1  
	
		;nop	
		;################################
		; if(A <= 0xFFFF)
		;	read from OVLY data space.
		ld A, -16, B    
		bc __readXdata_ext, BNEQ

__readXdata_int: ;; read internal data.
		stlm A, AR4	; source data pointer.
		ld #0, A

		;nop	
		;nop    
		;xc 2, BEQ
		;	add #1,16, A
__readXdata_ext:
		
	.if __far_mode    		; extra stack ops for XPC
		mvdk	4, *(AR3)	; dst data pointer.
		ld		5, B		; dataNum
	.else        
		mvdk	3, *(AR3)	; dst data pointer. 
		ld		4, B		; dataNum
	.endif  
	
		bc		__readXdata_done, BEQ
		sub	#1, B
		
		bc      __readXdata_d2d, AEQ
				
		; bobris: interruptible, like GEN_writeXdata: RPT/READA held off
		; every interrupt for the whole copy (~17 cycles a word from SRAM or
		; flash), so long reads (menus, FLAC ring) made the sound DMA late:
		; a short "laser" blip with heavy FLAC on a key press.
		stlm	B, BRC
		nop
		nop
		rptb	#__readXdata_ext_end -1
			reada	*AR3+
			add		#1, A
__readXdata_ext_end:
		b 		_readXdata_finish

__readXdata_d2d:
		rpt	*(BL)
			mvdd *AR4+, *AR3+                   

_readXdata_finish:
		add #1, B

__readXdata_done:

	ld	 B, A
		
	popm		ST1
	popm		ST0  		

	.if __far_mode 
		fret
	.else		       
		ret  
	.endif  


;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
;*****************************************************************************/
