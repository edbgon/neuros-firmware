;******************************************************************************
;   OS_asm.asm - bobris: start-up, interrupt entry and task switch of the
;   firmware's kernel (OS_kernel.c, OS=own). PC test: tools/ostest/asmtest.py.
;   Copyright (c) 2026 bobris. Same licence as the rest of the firmware.
;******************************************************************************
	.mmregs
	.c_mode
	.def	_c_int00, _OS_switch, _OS_runSwis, _OS_frame, _OS_startTimer
	.def	_OS_cmode, _HWI_disable, _HWI_enable, _HWI_restore
	.ref	_main, _OS_start, _OS_taskMain, _OS_sched, _OS_swis, _OS_tick
	.ref	_OS_ints
	.ref	_OS_nest, _OS_need, _CPY_SWWSR, cinit, GBL_stackbeg, GBL_stackend
	.ref	_HDD_bpIsr, _USB_isr, _SYS_rtcIsr, _BAT_monitorIsr, _CODEC_isrTx, _CODEC_isrRx

;-- vectors: an interrupt stacks PC only; XPC is added for FRETE
VEC		.macro	stub
		PSHM	XPC
		FB		stub
		NOP
	.endm
VNONE	.macro
		RETE
		NOP
		NOP
		NOP
	.endm
	.sect	".hwi_vec"
		FB		_c_int00			; reset
		NOP
		NOP
		VEC		isr_nmi				; NMI (battery low; BAT_low does nothing)
		.loop	14					; software interrupts 17 .. 30
		VNONE
		.endloop
		VEC		isr_int0
		VEC		isr_int1
		VEC		isr_int2
		VEC		isr_tint
		.loop	4					; 4 .. 7
		VNONE
		.endloop
		VEC		isr_bat				; 8
		VNONE						; 9
		VNONE						; 10
		VEC		isr_tx				; 11 (DMA 3)
		VEC		isr_rx				; 12 (DMA 4)
		VNONE
		VNONE
		VNONE


	.sect	".const"
	.align	2
isr_tab:
		.long	_HDD_bpIsr, _USB_isr, _SYS_rtcIsr, _OS_tick
		.long	_BAT_monitorIsr, _CODEC_isrTx, _CODEC_isrRx

	.sect	".bios"
; NMI: the battery-low line. Taking it sets INTM; return with FRETE (INTM = 0)
; as TI's dispatcher does (RETE). A plain RET left every interrupt off until
; some code happened to turn them on again: sound DMA interrupts came late or
; were lost (crackles, repeated blocks), more so when the backlight pulled
; the battery down.
isr_nmi:
		PSHM	ST0
		ADDM	#1, *(_OS_ints)		; (HWI_disable)
		POPM	ST0
		NOP
		NOP
		FRETE
isr_int0:
		PSHM	AR7
		STM		#isr_tab, AR7
		B		isr
isr_int1:
		PSHM	AR7
		STM		#isr_tab + 2, AR7
		B		isr
isr_int2:
		PSHM	AR7
		STM		#isr_tab + 4, AR7
		B		isr
isr_tint:
		PSHM	AR7
		STM		#isr_tab + 6, AR7
		B		isr
isr_bat:
		PSHM	AR7
		STM		#isr_tab + 8, AR7
		B		isr
isr_tx:
		PSHM	AR7
		STM		#isr_tab + 10, AR7
		B		isr
isr_rx:
		PSHM	AR7
		STM		#isr_tab + 12, AR7
isr:
		PSHM	ST0
		PSHM	ST1
		PSHM	AG
		PSHM	AH
		PSHM	AL
		PSHM	BG
		PSHM	BH
		PSHM	BL
		PSHM	T
		PSHM	TRN
		PSHM	AR0
		PSHM	AR1
		PSHM	AR2
		PSHM	AR3
		PSHM	AR4
		PSHM	AR5
		PSHM	AR6
		PSHM	BK
		PSHM	BRC
		PSHM	RSA
		PSHM	REA
		RSBX	BRAF
		SSBX	CPL
		RSBX	OVM
		RSBX	FRCT
		RSBX	C16
		RSBX	CMPT
		SSBX	SXM
		LD		#0, ASM
		ADDM	#1, *(_OS_ints)		; (HWI_disable)
		MVMM	SP, AR6				; (the C functions keep AR1, AR6, AR7)
		LD		*(_OS_nest), A
		ADDM	#1, *(_OS_nest)
		BC		isr_nested, ANEQ
		STM		#GBL_stackend, SP
		B		isr_call
isr_nested:
		LDM		SP, A
		AND		#0FFFEh, A
		STLM	A, SP
isr_call:
		NOP
		NOP
		NOP
		DLD		*AR7, A
		FCALA	A
		FCALL	_HWI_disable		; (the function may have turned them on; not
									; SSBX INTM: see HWI_disable)
		LD		*(_OS_nest), A
		SUB		#1, A
		BC		isr_inner, ANEQ
		FCALL	_OS_swis
		FCALL	_HWI_disable
isr_inner:
		ADDM	#-1, *(_OS_nest)
		MVMM	AR6, SP
		NOP
		NOP
		NOP
		LD		*(_OS_nest), A
		BC		isr_out, ANEQ
		LD		*(_OS_need), A
		BC		isr_out, AEQ
		LDM		SP, A
		AND		#0FFFEh, A
		STLM	A, SP
		NOP
		NOP
		NOP
		FCALL	_OS_sched			; may come back much later
		MVMM	AR6, SP
		NOP
		NOP
		NOP
isr_out:
		POPM	REA
		POPM	RSA
		POPM	BRC
		POPM	BK
		POPM	AR6
		POPM	AR5
		POPM	AR4
		POPM	AR3
		POPM	AR2
		POPM	AR1
		POPM	AR0
		POPM	TRN
		POPM	T
		POPM	BL
		POPM	BH
		POPM	BG
		POPM	AL
		POPM	AH
		POPM	AG
		POPM	ST1
		POPM	ST0
		POPM	AR7
		NOP
		NOP
		FRETE

;-- the memory window: external RAM at 8000h (window 1) or on-chip (0)
WINDOW	.macro	on, off, done
		BC		on, ANEQ
off:
		ORM		#8, *(PMST)
		ANDM	#0F1FFh, *(SWWSR)
		B		done
on:
		ANDM	#0FFF7h, *(PMST)
		MVDK	*(_CPY_SWWSR), *(SWWSR)
done:
		NOP
		NOP
		NOP
		NOP
	.endm

; void OS_switch(Uns *oldSp, Uns newSp, Int window), interrupts off
_OS_switch:
		STLM	A, AR2
		MVDK	*SP(2), *(AR3)
		LD		*SP(3), A
		PSHM	AR1
		PSHM	AR6
		PSHM	AR7
		LDM		SP, B
		STL		B, *AR2
		WINDOW	sw_on, sw_off, sw_go
		MVMM	AR3, SP
		RSBX	OVM					; the last task or SWI may have left these on
		RSBX	FRCT
		RSBX	C16
		SSBX	SXM
		NOP
		POPM	AR7
		POPM	AR6
		POPM	AR1
		NOP
		NOP
		FRET

; Uns OS_frame(Uns *top, Int window): the stack of a task that has not run;
; OS_switch to it goes to OS_taskMain. The stack may be behind the window.
_OS_frame:
		AND		#0FFFEh, A
		SUB		#9, A
		STLM	A, AR2				; AR7, AR6, AR1, XPC, PC; then 4 spare words
		STLM	A, AR5
		LD		*SP(2), A
		PSHM	ST1
		LDM		PMST, B				; in registers: the caller's stack may be
		STLM	B, AR3				; behind the window too
		LDM		SWWSR, B
		STLM	B, AR4
		SSBX	INTM
		NOP
		NOP
		WINDOW	fr_on, fr_off, fr_go
		LDX		#_OS_taskMain, 16, B
		OR		#_OS_taskMain, B, B
		ST		#0, *AR2+
		ST		#0, *AR2+
		ST		#0, *AR2+
		STH		B, *AR2+
		STL		B, *AR2
		NOP
		LDM		AR3, B
		STLM	B, PMST
		LDM		AR4, B
		STLM	B, SWWSR
		NOP
		NOP
		NOP
		NOP
		POPM	ST1
		LDM		AR5, A
		NOP
		FRET

; void OS_runSwis(void): OS_swis on the system stack, interrupts off
_OS_runSwis:
		PSHM	AR6
		MVMM	SP, AR6
		ADDM	#1, *(_OS_nest)
		STM		#GBL_stackend, SP
		NOP
		NOP
		NOP
		FCALL	_OS_swis
		FCALL	_HWI_disable
		ADDM	#-1, *(_OS_nest)
		MVMM	AR6, SP
		NOP
		NOP
		NOP
		POPM	AR6
		NOP
		FRET

; void OS_cmode(void): the modes C needs. The firmware's audio assembly leaves
; OVM and FRCT on (AUDIO_energy, CODEC_miclpf): reset around every SWI.
_OS_cmode:
		RSBX	OVM
		RSBX	FRCT
		RSBX	C16
		SSBX	SXM
		LD		#0, ASM
		NOP
		FRET

; Uns HWI_disable(void): the old INTM; void HWI_restore(Uns old); void HWI_enable(void)
; An interrupt can still be taken in the cycles after SSBX INTM, before it is
; in effect, and its return (FRETE) turns interrupts on again: the caller then
; ran its critical section with interrupts on (an interrupt came in right
; after HWI_disable returned), and wrong old values left tasks running with
; interrupts off (sound blocks late when scrolling fast in the song list).
; So: count the interrupts taken (the dispatcher and the NMI add to OS_ints);
; if one came in, interrupts were on, and set INTM again until none does.
_HWI_disable:
		LD		*(_OS_ints), B		; interrupts taken so far
		LDM		ST1, A
		NOP							; SSBX INTM right after the read sets INTM
		NOP							; before ST1 is read (TI: hwi.h54): every
		SSBX	INTM				; HWI_restore then left interrupts off
hd_chk:
		NOP
		NOP
		NOP
		NOP
		NOP							; INTM is in effect by now
		SUB		*(_OS_ints), B
		BC		hd_ok, BEQ
		LD		#0, A				; one came in: they were on, and may be again
		LD		*(_OS_ints), B
		SSBX	INTM
		B		hd_chk
hd_ok:
		AND		#0800h, A
		NOP
		FRET
_HWI_restore:
		AND		#0800h, A
		BC		hwi_out, ANEQ
_HWI_enable:
		RSBX	INTM
		NOP
hwi_out:
		FRET

; void OS_startTimer(void): 5 ms at 100 MHz; SYS_clockSetup changes it
_OS_startTimer:
		STM		#0010h, TCR
		STM		#0F423h, PRD
		STM		#0027h, TCR
		STM		#0008h, IFR
		ORM		#0008h, *(IMR)
		FRET

	.sect	".sysinit"
_c_int00:
		SSBX	INTM
		STM		#0, IMR
		STM		#7FA8h, PMST
		STM		#7038h, SWWSR
		STM		#2, BSCR
		STM		#GBL_stackend, SP
		RSBX	BRAF
		SSBX	CPL
		RSBX	OVM
		RSBX	FRCT
		RSBX	C16
		RSBX	CMPT
		SSBX	SXM
		LD		#0, ASM
		STM		#GBL_stackbeg, AR2
		LDX		#cinit, 16, A
		OR		#cinit, A, A
ci_rec:								; length, address, data
		READA	*AR2
		ADD		#1, A
		LDU		*AR2, B
		BC		ci_end, BEQ
		SUB		#1, B
		STLM	B, AR4
		READA	*AR2
		ADD		#1, A
		MVDK	*AR2, *(AR3)
		NOP
		NOP
ci_word:
		READA	*AR3+
		ADD		#1, A
		BANZ	ci_word, *AR4-
		B		ci_rec
ci_end:
		FCALL	_main
		SSBX	INTM
		FCALL	_OS_start
ci_stop:
		B		ci_stop
