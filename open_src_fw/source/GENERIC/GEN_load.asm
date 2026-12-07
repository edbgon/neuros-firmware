;******************************************************************************
;                           A S M   M O D U L E   F I L E
;
;    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.
;
;-------------------------------------------------------------------------------
;REVISIONS:
;			2002/02/20      Michael Gao
;					Initial Creation.
;			2003/05/30		Michael Gao
;					Fix to support multiple sections in one 32K flash block.
;			2003/06/12		Michael Gao
;					Add support to load constants to address between 8000h
;					and FFFFh.
;			2003/10/12		Michael Gao
;					Recreated to merge into task support.
;******************************************************************************/
;	
;/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
	.include "../feature.inc"
	

;/*-- FUNCTIONS ---------------------------------------------------------------*/
;/******************************************************************************
;FUNCTION: 		void GEN_load(CODE_CONST eCodeConst)
;    
;DESCRIPTION: 	This function will carry out dynamic loading functionality.
;
;INPUTS:			iPageIndex: Page index to a look-up table of the start and 
;									end address	of loading section.
;*******************************************************************************/ 

	
	.def 	_GEN_load
	.ref 	__LOAD_TABLE
	
	; Kernel must sit in IPROG.
	.sect ".sram0_resident" 

;;
;; if set, program flash address translation coded is included.
;; AR2: load start high
;; AR3: load start low


FLASH_ADDR_TRANSLATION: .set 1 


;;
;; AR0: load start low.	
_GEN_load: 
        
		pshm		ST0
		pshm		ST1    

			; offset * 6
			ld			A, B
			sftl		B, #1    
			sftl		A, #2
			add			B, A		
			
			; fetch load table start address.
			ldx			#__LOAD_TABLE, 16, B
			or			#__LOAD_TABLE, B, B
	   	
	   		; set offset to A.
	   		add			B, A
			
			; clear B
			ld			#0, B	    

	    	; fetch the run time start address and push it to stack.
	    	reada   	*(BH)	    
			pshm		BH       
			add			#1, A
			reada		*(BL)  
			pshm		BL
			
			;; Check if we are targeting to address between 8000 and
			;; FFFFh. If yes, we'll remap it to DSP RAM.
			sftl		B, -15
			and			#0ffffh, B
			sub			#1, B
			bc			NOT_IN_SPECIAL_RANGE, BNEQ
				
				;; Target address in special range, let's add an offset.
				popm	BL
				popm	BH
				stm		#1, BH
				pshm	BH
				pshm	BL			

NOT_IN_SPECIAL_RANGE:
			add			#1, A
			reada		*(BL) 
			pshm		BL 		; load start high

			.if FLASH_ADDR_TRANSLATION
				
				;; Flash logical address >= 0x5c8000.
				;and		#00F0h, B 
				;;
				; Changed mask from #00f0h to #00e0h, since SRAM2,3
				; starts from #118000h, #138000h. ---M.G. 10/22/2002
				and		#00E0h, B 
				
				;; Store away the flag, if AR2 == 0, do a normal load,
				;; otherwise do a split load, since FLASH is physically
				;; paged at 2000h.
				stlm		B, AR2
			
			.endif
			
			add			#1, A		; load start low.
       		reada		*(AR0)                   

      
       		; assuming code block never crosses 64K boundary.
       		; load start and end always share the same page.
       		add			#2, A
        	reada 		*(BL)		; code length.              

			;; Always use split load for code in flash to simplify 
			;; the logic. ---MG, 05/30/2003
			;;
			;;.if FLASH_ADDR_TRANSLATION
			
			.if 0				
				;;	check flag firt to determine if split load check
				;;  is needed.
				rsbx 		SXM
				add			*(AR0), B, A

				;; Flash address always starts on a 32K boundary,
				;; 0x00XX8000.
				sub			#0C000h, A
				
				;; if code length is less than or equal to 2000h, do
				;; a normal load.
				xc   		2, ALEQ	
					stm	#0, AR2										
			.endif

			bc			GEN_LOADABORT, BEQ  ; if zero length, abort.
		
			sub			#1, B    
			stlm		B, BRC
		
			mvkd 		*(AR0), *(AL)
			popm    	AH		; load start address in ACC

			popm		BL
			popm		BH      ; run start address in BCC

   			.if FLASH_ADDR_TRANSLATION
   			
   				;;	check flag.
				banz		GEN_SPLIT_LOAD, *AR2				
			
			.endif	

GEN_NORMAL_LOAD:

			rptb	#GEN_LOAD_END-1
			
GEN_LOAD_START:		
				
				reada	*(AR0)  			

				add		#1, A
				pshm	AH
				pshm	AL
				ld		B, A  
				add		#1, B
				writa	*(AR0)
				popm	AL
				popm	AH

GEN_LOAD_END:
		
		popm	ST1
		popm	ST0

 .if __far_mode		
		fretd
 .else
		retd
 .endif
		nop
		nop

GEN_LOADABORT:  

			popm	AH
			popm	AH
			popm	AH

		b	    GEN_LOAD_END


;;
;; This supports 8k boundary flash. 
;;

Physical2Logical	.macro

	; B has physical address
	; A returns logic address
	; AR5 acts as tempory buffer.
	and		#01fffh, B, A
	stlm	A, AR5
	and		#007eh, 12, B, A
	sftl 	A, 4
	or		*(AR5), A
	or		#08000h, A
	.endm

; Load start address high  in AR3
; Load start address full in ACC
; Run start address in BCC
; Length in BRC.

GEN_SPLIT_LOAD:

	;; preserve run start address into stack.
	pshm	BH
	pshm	BL
	
	
	
	;; first transfer logical address to physical one.
	.if 0
		sftl 	A, -4, B
		and		#007eh, 12, B 	
		and 	#1FFFh, A
		or  	A, B
	.else
	;; Following fix is really ugly but works for now, basically
	;; we take the logical address and align it to FLASH page 
	;; boundary first, transer that address to physical one and
	;; then add back the offset. This is a kludgy fix to support
	;; "fake" 32K flash while ALL flash blocks are of a length 2000h.
	;; ---------------------- MG, 05/30/2003
	
		;; Reserve the logical start address.
		pshm 	AH
		pshm 	AL

		;; Calculate the code offset.
		ld		A, B
		and   	#007eh, 16, A
		or      #08000h, A
		sub     A, B
	
		;; Restore the logical start address.
		popm 	AL
		popm 	AH

		;; reserve the result onto stack.
		pshm    BH
		pshm    BL
		
		;; translate the boundary logical address to physical one.
		and   	#007eh, 16, A
		or      #08000h, A
		sftl 	A, -4, B
		and		#007eh, 12, B 	
		and 	#1FFFh, A
		or  	A, B
		
		;; add the offset.

			;; pop the offset result from stack.
			popm 	AL
			popm	AH
		
		add     A, B				
	
	.endif
		
	rptb	#GEN_SPLIT_LOAD_END-1		

GEN_SPLIT_LOAD_START:

				Physical2Logical
				
				;; increment physical address
				add #1, B
				
				reada	*(AR0)  			

				popm 	AL
				popm 	AH
				writa	*(AR0)
				
				add 	#1, A
				pshm	AH
				pshm	AL
				

GEN_SPLIT_LOAD_END:

	;; flat stack
	popm	AL
	popm  	AH

	b	    GEN_LOAD_END

			
;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
;*****************************************************************************/
