;******************************************************************************
;                           A S M   M O D U L E   F I L E
;
;    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.
;
;-------------------------------------------------------------------------------
;REVISIONS:
;			2003/11/03		Michael Gao
;					Recreated to merge into task support.
;******************************************************************************/
;	
;/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
	.include "../feature.inc"
	
	.mmregs

	.def _GEN_reboot
	
	.text
;;
;; Function reboots the system.

_GEN_reboot:    
    
    ;disable all interrupts because we don't want interrupts to go off
    ;after we change the PMST
    stm #00000h, IMR 
    nop
    nop
    
    ;set XPC to zero by doing a far branch 
    fb SET_XPC_TO_0

SET_XPC_TO_0:  
	nop
	nop	
    
    ;set reset vector to 0xff80 

   .if 0
   stm #07fach, PMST
   .else
   stm #0ffe8h, PMST
   .endif
    
	nop
	nop 
	
    reset 
    
			
;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
;*****************************************************************************/
