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

		.global	FONT_Main
		.def 	nullCHAR

		.sect ".font_sect"
		.even				; long word alignment

FONT_Main:
							; FONT_Main	Header
		.word 0x00FF		; table	length (bobris: Latin-1, was 0x007D)
		.word 0x0000		; reserved

;FONT_Main Font	Address	table start:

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
		.ulong	More2come

;Space Character
		.ulong	Space
		.ulong	ascii_21
		.ulong	ascii_22			
		.ulong	ascii_23
		.ulong	ascii_24
		.ulong	ascii_25
		.ulong	ascii_26
		.ulong	ascii_27
		.ulong	ascii_28
		.ulong	ascii_29
		.ulong	ascii_2A
		.ulong	ascii_2B
		.ulong	ascii_2C
		.ulong	ascii_2D
		.ulong	ascii_2E
		.ulong	ascii_2F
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
		.ulong	ascii_3A
		.ulong	ascii_3B
		.ulong	ascii_3C
		.ulong	ascii_3D
		.ulong	ascii_3E
		.ulong	ascii_3F
		.ulong	ascii_40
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
		.ulong	ascii_5B
		.ulong	ascii_5C
		.ulong	ascii_5D
		.ulong	ascii_5E
		.ulong	ascii_5F
		.ulong	ascii_60
		.ulong	a_lc
		.ulong	b_lc
		.ulong	c_lc
		.ulong	d_lc
		.ulong	e_lc
		.ulong	f_lc
		.ulong	g_lc
		.ulong	h_lc
		.ulong	i_lc
		.ulong	j_lc
		.ulong	k_lc
		.ulong	l_lc
		.ulong	m_lc
		.ulong	n_lc
		.ulong	o_lc
		.ulong	p_lc
		.ulong	q_lc
		.ulong	r_lc
		.ulong	s_lc
		.ulong	t_lc
		.ulong	u_lc
		.ulong	v_lc
		.ulong	w_lc
		.ulong	x_lc
		.ulong	y_lc
		.ulong	z_lc
		.ulong	ascii_7B
		.ulong	ascii_7C
		.ulong	ascii_7D
		.include "Main\latin1_tab.inc"	; bobris: 0x7E..0xFF

;Font bitmap data start:
;Space	
		.include "Main\Special\Space.dat"
		.include "Main\Special\ascii_21_90.dat"
		.include "Main\Special\ascii_22_90.dat"
		.include "Main\Special\ascii_23_90.dat"
		.include "Main\Special\ascii_24_90.dat"
		.include "Main\Special\ascii_25_90.dat"
		.include "Main\Special\ascii_26_90.dat"
		.include "Main\Special\ascii_27_90.dat"
		.include "Main\Special\ascii_28_90.dat"
		.include "Main\Special\ascii_29_90.dat"
		.include "Main\Special\ascii_2A_90.dat"
		.include "Main\Special\ascii_2B_90.dat"
		.include "Main\Special\ascii_2C_90.dat"
		.include "Main\Special\ascii_2D_90.dat"
		.include "Main\Special\ascii_2E_90.dat"
		.include "Main\Special\ascii_2F_90.dat"

		.include "Main\Numbers\ascii_30_90.dat"
		.include "Main\Numbers\ascii_31_90.dat"
		.include "Main\Numbers\ascii_32_90.dat"
		.include "Main\Numbers\ascii_33_90.dat"
		.include "Main\Numbers\ascii_34_90.dat"
		.include "Main\Numbers\ascii_35_90.dat"
		.include "Main\Numbers\ascii_36_90.dat"
		.include "Main\Numbers\ascii_37_90.dat"
		.include "Main\Numbers\ascii_38_90.dat"
		.include "Main\Numbers\ascii_39_90.dat"

		.include "Main\Special\ascii_3A_90.dat"
		.include "Main\Special\ascii_3B_90.dat"
		.include "Main\Special\ascii_3C_90.dat"
		.include "Main\Special\ascii_3D_90.dat"
		.include "Main\Special\ascii_3E_90.dat"
		.include "Main\Special\ascii_3F_90.dat"
		.include "Main\Special\ascii_40_90.dat"

		.include "Main\UC\A_Uc_90.dat"
		.include "Main\UC\B_Uc_90.dat"
		.include "Main\UC\C_Uc_90.dat"
		.include "Main\UC\D_Uc_90.dat"
		.include "Main\UC\E_Uc_90.dat"
		.include "Main\UC\F_Uc_90.dat"
		.include "Main\UC\G_Uc_90.dat"
		.include "Main\UC\H_Uc_90.dat"
		.include "Main\UC\I_Uc_90.dat"
		.include "Main\UC\J_Uc_90.dat"
		.include "Main\UC\K_Uc_90.dat"
		.include "Main\UC\L_Uc_90.dat"
		.include "Main\UC\M_Uc_90.dat"
		.include "Main\UC\N_Uc_90.dat"
		.include "Main\UC\O_Uc_90.dat"
		.include "Main\UC\P_Uc_90.dat"
		.include "Main\UC\Q_Uc_90.dat"
		.include "Main\UC\R_Uc_90.dat"
		.include "Main\UC\S_Uc_90.dat"
		.include "Main\UC\T_Uc_90.dat"
		.include "Main\UC\U_Uc_90.dat"
		.include "Main\UC\V_Uc_90.dat"
		.include "Main\UC\W_Uc_90.dat"
		.include "Main\UC\X_Uc_90.dat"
		.include "Main\UC\Y_Uc_90.dat"
		.include "Main\UC\Z_Uc_90.dat"

		.include "Main\Special\ascii_5B_90.dat"
		.include "Main\Special\ascii_5C_90.dat"
		.include "Main\Special\ascii_5D_90.dat"
		.include "Main\Special\ascii_5E_90.dat"
		.include "Main\Special\ascii_5F_90.dat"
		.include "Main\Special\ascii_60_90.dat"

		.include "Main\LC\a_lc_90.dat"
		.include "Main\LC\b_lc_90.dat"
		.include "Main\LC\c_lc_90.dat"
		.include "Main\LC\d_lc_90.dat"
		.include "Main\LC\e_lc_90.dat"
		.include "Main\LC\f_lc_90.dat"
		.include "Main\LC\g_lc_90.dat"
		.include "Main\LC\h_lc_90.dat"
		.include "Main\LC\i_lc_90.dat"
		.include "Main\LC\j_lc_90.dat"
		.include "Main\LC\k_lc_90.dat"
		.include "Main\LC\l_lc_90.dat"
		.include "Main\LC\m_lc_90.dat"
		.include "Main\LC\n_lc_90.dat"
		.include "Main\LC\o_lc_90.dat"
		.include "Main\LC\p_lc_90.dat"
		.include "Main\LC\q_lc_90.dat"
		.include "Main\LC\r_lc_90.dat"
		.include "Main\LC\s_lc_90.dat"
		.include "Main\LC\t_lc_90.dat"
		.include "Main\LC\u_lc_90.dat"
		.include "Main\LC\v_lc_90.dat"
		.include "Main\LC\w_lc_90.dat"
		.include "Main\LC\x_lc_90.dat"
		.include "Main\LC\y_lc_90.dat"
		.include "Main\LC\z_lc_90.dat"

		.include "Main\Special\ascii_7B_90.dat"
		.include "Main\Special\ascii_7C_90.dat"
		.include "Main\Special\ascii_7D_90.dat"
		.include "Main\latin1_dat.inc"	; bobris: Latin-1 letters

;; Special "..." character to indicate more to come.
More2come:	
	.WORD 00E05H
	.WORD 000C0H
	.WORD 00000H
	.WORD 000C0H
	.WORD 00000H
	.WORD 000C0H

;; NULL character as a place holder.
nullCHAR:	
	.WORD 00000H
	
;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
;*****************************************************************************/
