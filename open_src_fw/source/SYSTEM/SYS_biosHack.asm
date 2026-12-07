;******************************************************************************
;                           A S M   M O D U L E   F I L E
;
;    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.
;
;-------------------------------------------------------------------------------
;REVISIONS:
;		11/07/2003      Michael Gao
;		Initial Creation.
;		01/14/2004		Michael Gao
;		Added macro support and change wait states for SRAM access.
;		02/25/2004		Michael Gao
;		Preserve ST0 before ADD instruction.
;
;******************************************************************************/
;	
;/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
	.include "../feature.inc"
	
	.mmregs    
	
	.sect ".bios"

	.ref _CPY_SWWSR
	
DROM_SELECT	 	.macro 
	
	ANDM 	#0FFF7H, *(PMST)
	MVDM	*(_CPY_SWWSR), SWWSR
	nop
	nop
	nop
				.endm

DROM_DESELECT 	.macro
	
	ORM   	#00008H, *(PMST)	
	ANDM	#0F1FFH, *(SWWSR)
 	nop
	nop
	nop
				.endm
;-------------------------------------------------------------------------------
;;
;; This is a BIOS routine called by KNL. Nothing is modified here.
	.if 0
	.def KNL_glue
KNL_glue:
	POPM	AH
	POPM	AL
	;POPM  9h
	;POPM  8h
	FCALA A
	POPM   BH
	POPM   BL
	POPM   AL
	;POPM  0ch
	;POPM  0bh
	;POPM  8h
	FCALA B
	FRAME 7
	POPM   AH
	POPM   AL
	;POPM  9h
	;POPM  8h
	FCALA A
	FRET  

;-------------------------------------------------------------------------------
;;
;; This is a BIOS routine with minor modification to support code relocation.

	.def _KNL_saveIsrFrame
_KNL_saveIsrFrame:	
	RSBX  SXM
	LDM   SP, A
	;LDM   18h,A
	RSBX  CPL
	SUB #GBL_stackend, A
	;SUB   #4efeh,0,A,A
	LD    *(GBL_R_sysdp),DP
	NEG   A
	;NEG   A,A
	LDU   4ah,B
	NOP   
	SUB   A, B
	;SUB   A,0,B
	STLM  B,13h
	NOP   
	SUB   #1, A
	;SUB   #1h,0,A,A
	MVMM  AR3,AR4
	NOP   
	;;BC    5302h,ALT
		BC KNL_MG__0, ALT
		
	MVMM  SP,AR2
	MAR   *AR2-
	SSBX  INTM
	STL   A,*AR2
	NOP   
	RPT   *AR2
	POPD  *AR3+
	NOP   
	MVMM  AR4,SP
	ST    #0h,4ah
	RSBX  INTM
;; MG defined symbol.
KNL_MG__0:
	SSBX  CPL
	FRET

;-------------------------------------------------------------------------------
;;
;; This is a BIOS routine without any modification.

	.ref _KNL_tick
	.def KNL_tick_stub
KNL_tick_stub:	
	LDM   18h,B
	ANDM  0fffeh,*(18h)
	SSBX  CPL
	NOP   
	PSHM  0bh
	FRAME -1
	FCALL _KNL_tick
	RSBX  CPL
	FRAME 1
	POPM  18h
	NOP   
	RET
	.endif	
;-------------------------------------------------------------------------------
;;
;; This is a modified version of BIOS routine. A hook has been added to 
;; detect task environment varialbe and dynamically flip the DROM bit, also
;; the wait state register is altered accordingly.
;;
;; Note that this support is _REALLY_ tricky and _VERY_ ugly, this modification
;; might be very unsafe and most likely will _NOT_ work with other version of
;; CCS other than CCS_2.2.
	.if 0
 	.def _KNL_switch
_KNL_switch:
	STLM  A,13h
	MVDK  GBL_A_SYSDP,12h
	PSHM  11h
	PSHM  16h
	PSHM  17h
	LDM   18h,A
		NOP   
		NOP   
	STL   A,*AR3
	LD    *AR2,A
	XC    1,UNC
	STLM  A,18h

;;-----------
;; Hack start.
	;NOP
	;NOP
	;PSHM ST1
	SSBX INTM
	
	;; Fetch environment pointer.
		LD *AR2(9), A
		STLM A, AR3
			NOP
			NOP
		;; Check environment pointer.
		LD *AR3, A
		BC KNL_MG__1, AEQ
			ANDM #0FFF7H, *(PMST)	
			ORM  #00E00H, *(SWWSR)
			b KNL_MG__2
			
KNL_MG__1:
	ORM   #00008H, *(PMST)	
	ANDM  #0F1FFH, *(SWWSR)
	
KNL_MG__2:
	RSBX INTM
	;POPM ST1
;; Hack end.
;;-----------

	NOP   
	NOP   
	POPM  17h
	POPM  16h
	POPM  11h
	FRET  
	.endif

;;
;-------------------------------------------------------------------------------
;; void KNL_dromHack(int dromSelect, int* newTaskSP);
;;
;; NOTE!!
;; The following hack manipulates the kernel stack to flip DROM bit 
;; right before switching to new task. This might _only_ work 
;; with CCS2.2 BIOS.
;;
;; Reserve 64 words here to serve interrupt, this value is just
;; a rough guess, it may vary depending on how much context needs to 
;; be saved upon interrupts occur.
;; bobris port fix: DSP/BIOS 5.31 saves more on an interrupt than the CCS 2.2
;; BIOS this was sized for, and an interrupt arriving while a task switch runs
;; on this stack overflowed it into the memory-mapped registers below 0x80.
;; 248 words of room now (was 56), placed in IDATA.
	.if $isdefed("OS_OWN") = 0
_HACK_COMMON_STACK_BUF:	 .usect ".hack_stk", 256

;; Reserve 8 words for KNL_switch.
_HACK_COMMON_STACK .set _HACK_COMMON_STACK_BUF+248
;;	0 -- 5: common stack.
;;       6: PMST     
;;	     7: SWWSR
;;
;; _KNL_HACK
	.def _KNL_dromHack
	
_KNL_dromHack:
	
	SSBX INTM

	MVDK 2, *(AR2)
	MVMD PMST, #_HACK_COMMON_STACK+6
	MVMD SWWSR, #_HACK_COMMON_STACK+7

	; Fetch target task stack pointer.
	LD   *AR2, B
	; Store away into AR3.
	STLM  B, AR3
	
	PSHM ST0
	; Calculate return stack pointer.
	ADD   #3, B	
	POPM ST0
	
	; Is new task in external RAM?
	BC   _HACK_DROM_ENABLE, ANEQ
	
_HACK_DROM_DISABLE:	

	DROM_DESELECT
	
	; Replace target task's SP with this HACK stack pointer.
	ST  #_HACK_COMMON_STACK, *AR2
	LD  #_KNL_dromDeselect, A
	B _HACK_DROM_END
	
_HACK_DROM_ENABLE:	
	
	DROM_SELECT
	 
	; Replace target task's SP with this HACK stack pointer.
	ST  #_HACK_COMMON_STACK, *AR2
	LD  #_KNL_dromSelect, A
	
_HACK_DROM_END:	

	; Now point to the start of the HACK stack.
	STM #_HACK_COMMON_STACK, AR2
	
	; Copy a portion of the stack over.
	RPT   #2
		MVDD *AR3+, *AR2+

	STH A, *AR2+
	STL A, *AR2+
	STL B, *AR2 

	MVDM #_HACK_COMMON_STACK+6, PMST
	MVDM #_HACK_COMMON_STACK+7, SWWSR
     nop
     nop
	 nop
	FRETED
	 nop
	 nop	

;;
;; DROM deselection handle.
_KNL_dromDeselect:
	
	SSBX INTM
	
	DROM_DESELECT
	 
	; Restor original SP.
	MVDM #_HACK_COMMON_STACK+5, SP
	 nop
	 nop
	FRETED
	 nop
	 nop	

;;
;; DROM selection handle.
_KNL_dromSelect:
	SSBX INTM
	
	DROM_SELECT
	
	; Restor original SP.
	MVDM #_HACK_COMMON_STACK+5, SP
     nop
     nop
	FRETED	
	 nop
	 nop
;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
	.endif
;*****************************************************************************/
