;******************************************************************************
;                           A S M   M O D U L E   F I L E
;
;    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.
;
;-------------------------------------------------------------------------------
;REVISIONS:
;			2004/05/26		Michael Gao
;					Initial creation.
;******************************************************************************/
;	
;/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
	.include "../feature.inc"
		
	.mmregs

;;------------------------------------------------------------------------------
;; Location definitions.
	.sect ".ndb_code"

	.if SP_SUPPORT
	.def _ndb_sorting_table
	
_ndb_sorting_table:

;		  /*00H, 01H, 02H, 03H, 04H, 05H, 06H, 07H,*/
	.word	00H, 06H, 08H, 09H, 0AH, 0BH, 0CH, 0DH
;		  /*08H, 09H, 0AH, 0BH, 0CH, 0DH, 0EH, 0FH,*/
	.word	0EH, 01H, 02H, 24H, 25H, 03H, 0FH, 10H 
			
;		  /*10H, 11H, 12H, 13H, 14H, 15H, 16H, 17H,*/
	.word	11H, 12H, 13H, 14H, 15H, 16H, 17H, 18H
;		  /*18H, 19H, 1AH, 1BH, 1CH, 1DH, 1EH, 1FH,*/
	.word	19H, 1AH, 1BH, 1CH, 1DH, 1EH, 1FH, 20H 
			
;		  /*20H, 21H, 22H, 23H, 24H, 25H, 26H, 27H,*/
	.word	04H, 26H, 27H, 28H, 29H, 2AH, 2BH, 22H
;		  /*28H, 29H, 2AH, 2BH, 2CH, 2DH, 2EH, 2FH,*/
	.word	2CH, 2DH, 2EH, 40H, 2FH, 23H, 30H, 31H 
			
;		  /*30H, 31H, 32H, 33H, 34H, 35H, 36H, 37H,*/
	.word	44H, 45H, 46H, 47H, 48H, 49H, 4AH, 4BH
;		  /*38H, 39H, 3AH, 3BH, 3CH, 3DH, 3EH, 3FH,*/
	.word	4CH, 4DH, 32H, 33H, 41H, 42H, 33H, 34H 
		
;		  /*40H, 41H, 42H, 43H, 44H, 45H, 46H, 47H,*/
	.word	35H, 4EH, 50H, 52H, 54H, 56H, 58H, 5AH
;		  /*48H, 49H, 4AH, 4BH, 4CH, 4DH, 4EH, 4FH,*/
	.word	5CH, 5EH, 60H, 62H, 64H, 66H, 68H, 6AH 
		
;		  /*50H, 51H, 52H, 53H, 54H, 55H, 56H, 57H,*/
	.word	6CH, 6EH, 70H, 72H, 74H, 76H, 78H, 7AH
;		  /*58H, 59H, 5AH, 5BH, 5CH, 5DH, 5EH, 5FH,*/
	.word	7CH, 7EH, 7FH, 36H, 37H, 38H, 39H, 3AH 
		
;		  /*60H, 61H, 62H, 63H, 64H, 65H, 66H, 67H,*/
	.word	3BH, 4EH, 50H, 52H, 54H, 56H, 58H, 5AH 
;		  /*68H, 69H, 6AH, 6BH, 6CH, 6DH, 6EH, 6FH,*/
	.word	5CH, 5EH, 60H, 61H, 64H, 66H, 68H, 6AH 
		
;		  /*70H, 71H, 72H, 73H, 74H, 75H, 76H, 77H,*/
	.word	6CH, 6EH, 70H, 72H, 74H, 76H, 78H, 7AH 
;		  /*78H, 79H, 7AH, 7BH, 7CH, 7DH, 7EH, 7FH,*/
	.word	7CH, 7EH, 7FH, 3CH, 3DH, 3EH, 3FH, 21H
			
	.endif
;--------------------------------------------------------------------------------
		.end

		
;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
;*****************************************************************************/

