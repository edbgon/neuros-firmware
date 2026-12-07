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
;/*-- HEADER FILE INCLUDES ----------------------------------------------------*/
;

		.global	FONT_RKBPS
		.ref 	nullCHAR

		.sect ".font_sect"
		.even				; long word alignment

FONT_RKBPS:
							; FONT_RKBPS Header
		.word 0x005A		; table	length
		.word 0x0000		; reserved

;FONT_RKBPS	Address	table start:

		.ulong	nullCHAR		; any customized figures can be	replaced here
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR

;Space Character
		.ulong	Space
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	percent		; bobris: battery percent
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	dot			; bobris: battery voltage
		.ulong	nullCHAR
		.ulong	ascii_30
		.ulong	ascii_31
		.ulong	ascii_32
		.ulong	ascii_33
		.ulong	ascii_34
		.ulong	ascii_35
		.ulong	ascii_36
		.ulong	ascii_37
		.ulong	ascii_38
		.ulong	ascii_39
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	nullCHAR
		.ulong	A_Uc
		.ulong	B_Uc
		.ulong	C_Uc
		.ulong	D_Uc
		.ulong	E_Uc
		.ulong	F_Uc
		.ulong	G_Uc
		.ulong	H_Uc
		.ulong	I_Uc
		.ulong	J_Uc
		.ulong	K_Uc
		.ulong	L_Uc
		.ulong	M_Uc
		.ulong	N_Uc
		.ulong	O_Uc
		.ulong	P_Uc
		.ulong	Q_Uc
		.ulong	R_Uc
		.ulong	S_Uc
		.ulong	T_Uc
		.ulong	U_Uc
		.ulong	V_Uc
		.ulong	W_Uc
		.ulong	X_Uc
		.ulong	Y_Uc
		.ulong	Z_Uc

;Font bitmap data start:
;Space
		.include "Random\Numbers\Space.dat"
		.include "Random\Numbers\ascii_25_90.dat"
		.include "Random\Numbers\ascii_2E_90.dat"
		.include "Random\Numbers\ascii_30_90.dat"
		.include "Random\Numbers\ascii_31_90.dat"
		.include "Random\Numbers\ascii_32_90.dat"
		.include "Random\Numbers\ascii_33_90.dat"
		.include "Random\Numbers\ascii_34_90.dat"
		.include "Random\Numbers\ascii_35_90.dat"
		.include "Random\Numbers\ascii_36_90.dat"
		.include "Random\Numbers\ascii_37_90.dat"
		.include "Random\Numbers\ascii_38_90.dat"
		.include "Random\Numbers\ascii_39_90.dat"

		.include "Random\UC\A_Uc_90.dat"
		.include "Random\UC\B_Uc_90.dat"
		.include "Random\UC\C_Uc_90.dat"
		.include "Random\UC\D_Uc_90.dat"
		.include "Random\UC\E_Uc_90.dat"
		.include "Random\UC\F_Uc_90.dat"
		.include "Random\UC\G_Uc_90.dat"
		.include "Random\UC\H_Uc_90.dat"
		.include "Random\UC\I_Uc_90.dat"
		.include "Random\UC\J_Uc_90.dat"
		.include "Random\UC\K_Uc_90.dat"
		.include "Random\UC\L_Uc_90.dat"
		.include "Random\UC\M_Uc_90.dat"
		.include "Random\UC\N_Uc_90.dat"
		.include "Random\UC\O_Uc_90.dat"
		.include "Random\UC\P_Uc_90.dat"
		.include "Random\UC\Q_Uc_90.dat"
		.include "Random\UC\R_Uc_90.dat"
		.include "Random\UC\S_Uc_90.dat"
		.include "Random\UC\T_Uc_90.dat"
		.include "Random\UC\U_Uc_90.dat"
		.include "Random\UC\V_Uc_90.dat"
		.include "Random\UC\W_Uc_90.dat"
		.include "Random\UC\X_Uc_90.dat"
		.include "Random\UC\Y_Uc_90.dat"
		.include "Random\UC\Z_Uc_90.dat"

;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
;*****************************************************************************/
