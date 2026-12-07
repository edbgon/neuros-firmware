;******************************************************************************
;                           A S M   M O D U L E   F I L E
;
;    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.
;
;-------------------------------------------------------------------------------
;REVISIONS:
;		09/26/2003      Michael Gao
;		Initial Creation.
;
;******************************************************************************/

;
; int KBD__readLockKey(void)
; The lock switch is connected to the BIO pin on the DSP
; The function uses the BIO command to read value of switch
;
;
		.sect ".kbd_code"
		
        .def _KBD__readLockKey

_KBD__readLockKey:
 
 	ld #0, A	
	xc 1, BIO
		ld #1, A
	
	xor #1, A
	
	.if __far_mode
 		fret
 	.else
 		ret
 	.endif
 	
;-----------------------------------------------------------------------------
	.end

;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
;*****************************************************************************/
