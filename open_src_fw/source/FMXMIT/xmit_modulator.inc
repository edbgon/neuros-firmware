;******************************************************************************
;                           A S M   M O D U L E   F I L E
;
;    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.
;
;-------------------------------------------------------------------------------
;REVISIONS:
;		2002/08/02      T. Johnson
;		Initial Creation.
;		2003/12/01      Michael Gao
;		Merged into 2.0 code base.
;
;******************************************************************************/
;	
; Include file for XMIT_Modulator.asm and XMIT_SumDiff.asm
energyh	.set 	0
energyl	.set 	1
peakh	.set 	2
peakl	.set 	3
carrier	.set	4
inphase	.set	5
sum		.set	6
diff	.set	7
type    .set 	8
gain	.set 	9
stereo	.set	10
count	.set 	11
maxgain	.set 	12
lout	.set 	13	; left channel output pointer
rout	.set 	14	; right channel output pointer
mute	.set	15	; when non-zero, mute all output to modulator
;sumtap	.set	16	; delayed sum used for zero DC
;difftap	.set	17	; delayed diff used for zero DC
;sgain	.set	18
;dgain	.set	19
dtaps   .set	16
staps	.set    42
;hpfsum	.set	72	; taps for biquad High Pass Filter
;hpfdif	.set	75	; taps for biquad High Pass Filter
cmax	.set	68
a_gain	.set	69	; audio gain for xmit_modulator, set by Woid.MyFiGain
minfreq	.set	70	; minimum frequency the transmitter can tune to
maxfreq	.set	71	; maximum frequency the transmitter can tune to
pfmod1	.set	72	; function pointer.
pfmod2	.set	73
chcnt	.set	74	; # of channels supported


StereoLevel			.set 	0x0700
StereoHysterisis	.set 	0x033F
MuteOutputLevel		.set 	0x003f		; left shift by 8 during subtraction.

			
;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
;*****************************************************************************/
