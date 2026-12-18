;******************************************************************************
;                 A S M   H E A D E R    M O D U L E   F I L E
;
;    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.
;
;-------------------------------------------------------------------------------
;REVISIONS:
;		10/26/2003      Michael Gao
;		Initial Creation.
;		02/13/2004 		Michael Gao
;		Added linkIt template reference.
;		03/29/2004		Michael Gao
;		Added DJ control GUI.
;
;******************************************************************************/
;
;
;/*-- HEADER FILE INCLUDES ----------------------------------------------------*/
	.include "../feature.inc"

	.mmregs

;;------------------------------------------------------------------------------
;; Location definitions.
	.sect ".tmplt_table"

;;------------------------------------------------------------------------------
;; 
					
;;------------------------------------------------------------------------------
;; Template table has to be aligned on a long word boundary.  
;; Templates index table. The order of templates MUST match that of
;; display pattern defined in menu.h
;;
	.align 2	

;;------------------------------------------------------------------------------

	.def _TMPLT_TABLE

_TMPLT_TABLE:
	.long _TMPLT_AUTOSCAN
	.long _TMPLT_AUTOSYNC
	.long _TMPLT_CONTRAST
	.long _TMPLT_DATETIME
	.long _TMPLT_DBRECORDINFO
	.if DJ_SUPPORT
	.long _TMPLT_DJ
	.endif
	.long _TMPLT_EQ
	.long _TMPLT_HISI
	.long _TMPLT_HISI_DONE
	.long _TMPLT_LINKIT
	.long _TMPLT_LISTMENU
	.long _TMPLT_MSGBOX
	.long _TMPLT_MYFICHANNEL
	.long _TMPLT_MYFIGAIN	
	.long _TMPLT_PLAYER
	.long _TMPLT_PRESETREVIEW
	.long _TMPLT_PROPERTIES
	.long _TMPLT_RADIO
	.long _TMPLT_RECORDER
	.long _TMPLT_RECORDER_DONE
	.long _TMPLT_SYNCLOG
	.long _TMPLT_VOLUME
	.long _TMPLT_XIMTXT
	.long _TMPLT_BATCAL		; bobris
	.long _TMPLT_GTUNER		; bobris
	.long _TMPLT_SONGMAP	; bobris
	.long _TMPLT_METRO		; bobris
	.long _TMPLT_SPECTRUM	; bobris
	.long _TMPLT_LYRICS		; bobris
	.long _TMPLT_COVER		; bobris
	
	.def _MSGBX_TABLE

_MSGBX_TABLE:
	.long _MSGBX_HEADPHONEPLUG
	.long _MSGBX_DBRECORDNA
	.long _MSGBX_SYSBUSY
	.long _MSGBX_SHUTDOWN
	.long _MSGBX_BKPKSWAPQUERY	
	.long _MSGBX_NANDBAKWAIT
	.long _MSGBX_NANDRESTOREQUERY
	.long _MSGBX_NANDRESTOREWAIT
	.long _MSGBX_NONANDBAKFILE
	.long _MSGBX_NANDSAVEFAILED
	.long _MSGBX_SYSWAIT
	.long _MSGBX_TIP_PRESET
	.long _MSGBX_CONTENTSNA
	.long _MSGBX_CANCELHISI
	.long _MSGBX_DELETEHISICLIP
	.long _MSGBX_DELETERECORDFILE
	.long _MSGBX_ADD2MYMIXDONE
	.long _MSGBX_REMOVERECORD
	.long _MSGBX_DELETERECORD
	.long _MSGBX_DELETEONSYNC
	.long _MSGBX_RESTOREDEFAULT
	.long _MSGBX_PLAYLIST_PRESETDONE
	.long _MSGBX_ARTIST_PRESETDONE
	.long _MSGBX_ALBUM_PRESETDONE
	.long _MSGBX_GENRE_PRESETDONE
	.long _MSGBX_RECORDING_PRESETDONE
	.long _MSGBX_SONGS_PRESETDONE
	.long _MSGBX_PCREQUESTSENT
	.long _MSGBX_DISKFULL
	.long _MSGBX_HDDMOUNTFAILURE
	.long _MSGBX_BATTERYLOW
	.long _MSGBX_REMOVEQALL
	.long _MSGBX_REMOVEQRECORD
	.long _MSGBX_EMPTYQ
	.long _MSGBX_TIP_PRESETNA
	
	.long _MSGBX_DIAG_FORMATDISK
	.long _MSGBX_DIAG_FORMATWAIT
	.long _MSGBX_ASSERT
	.long _MSGBX_ASSERTHW
;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
;*****************************************************************************/
