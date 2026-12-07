;******************************************************************************
;                           A S M   M O D U L E   F I L E
;
;    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.
;
;-------------------------------------------------------------------------------
;REVISIONS:
;			2003/10/12		Michael Gao
;					Recreated to merge into task support.
;******************************************************************************/
;	
;/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
	.include "../feature.inc"
	.include "../ui/xim.inc"
		
	.mmregs

	.asg " '%' ", END_REC
	.asg " '#' ", FLD_DLMT
;;------------------------------------------------------------------------------
;; Location definitions.
	.sect ".dbinit_code"


;; @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
;; Audio micro DB definition.
	.def _audio_mdb, _audio_sai
	.def _playlist_mdb, _playlist_sai, _playlist_pai
	.def _artist_mdb, _artist_sai, _artist_pai
	.def _album_mdb, _album_sai, _album_pai
	.def _genre_mdb, _genre_sai, _genre_pai
	.def _recordings_mdb, _recordings_sai, _recordings_pai

;;
;; root DB.
	
		.asg "(_startOfXIM - _audio_mdb)", XIM_START 

_audio_mdb: 
			
			.word	312			;      0 LengthOfHeader
			.word 1				;      1 Attributes
			.word 0				;      2 Status
			.word	6				;      3 NumOfKeys
			.word	9				;      4 NumOfFields
			.word 0,312			; 5 -  6 RecordStart
			.word 0,XIM_START	; 7 -  8 pXIM
			
			.word	0,0,0,0,0,0 ; 9 - 14 Reserved
			
			.word 0				;     15 ID
			
			.word 0,44			;16 - 17 pDB_Name
			.word 0,0			;18 - 19 pParentFileName
			
			.word 0,54			;20 - 21 pItemName1
			.word 0,0			;22 - 23 pItemFileName1
			.word 0,64			;24 - 25 pItemName2
			.word 0,74			;26 - 27 pItemFileName2
			.word 0,84			;28 - 29 pItemName3
			.word 0,94			;30 - 31 pItemFileName3
			.word 0,104			;32 - 33 pItemName4
			.word 0,114			;34 - 35 pItemFileName4
			.word 0,124			;36 - 37 pItemName5
			.word 0,134			;38 - 39 pItemFileName5
			.word 0,144			;40 - 41 pItemName6
			.word 0,154			;42 - 43 pItemFileName6

 			;; Following definitions supports upto 18 chars display data
 			;; and 20 chars file name without changing this header. 
 			;; Strings are all packed with NULLs.
 			.word	9				
 			.pstring "Neuros Audio"
 			.word 0,0,0	
 			
 			.word	9				
 			.pstring "Songs"
 			.word 0,0,0,0,0,0	
 			
 			.word	9				
 			.pstring "Playlists"
 			.word 0,0,0,0		
plfname:	.pstring "playlist.mdb"
 			.word 0,0,0,0		
 			
 			.word	9				
 			.pstring "Artists"
 			.word 0,0,0,0,0	
arfname:	.pstring "artist.mdb"
 			.word 0,0,0,0,0
 			
 			.word	9			
 			.pstring "Albums"
 			.word 0,0,0,0,0,0	
alfname:	.pstring "albums.mdb"
 			.word 0,0,0,0,0
 			
 			.word	9			
 			.pstring "Genres"
 			.word 0,0,0,0,0,0	
gefname:	.pstring "genre.mdb"
 			.word 0,0,0,0,0
 			
 			.word	9		
			.pstring "Recordings"
 			.word 0,0,0,0	
refname:	.pstring "recordings.mdb"
 			.word 0,0,0
 			
			; XIM data, starting from XIM_START
_startOfXIM:
			.word _endOfXIM-_startOfXIM	;  0 Data length.
			.word	XIM_SIM_TXT | 8			;  1 dspTmplt | itemNum
			
			; Item 0 header. 
			.word XIM_ACT_DEV |XIM_DEV_PLAY 	; 	0 type | actionID
			.word 0									;  1 reserved
			.word 0,_auXIMdptr0-_startOfXIM	;2-3 pDspData
			.word 0,0								;4-5 pActionData

			; Item 1 header. 
			.word XIM_ACT_DEV |XIM_DEV_OPEN 	; 	0 type | actionID
			.word 0									;  1 reserved
			.word 0,_auXIMdptr1-_startOfXIM	;2-3 pDspData
			.word 0,0								;4-5 pActionData
			
			; Item 2 header. 
			.word XIM_ACT_DEV |XIM_DEV_ADD2QUEUE; 	0 type | actionID
			.word 0									;  1 reserved
			.word 0,_auXIMdptr2-_startOfXIM	;2-3 pDspData
			.word 0,0								;4-5 pActionData

			; Item 3 header. 
			.word XIM_ACT_DEV |XIM_DEV_SHUFFLE; 	0 type | actionID
			.word 0									;  1 reserved
			.word 0,_auXIMdptr3-_startOfXIM	;2-3 pDspData
			.word 0,0								;4-5 pActionData

			; Item 4 header. 
			.word XIM_ACT_DEV |XIM_DEV_REPEAT; 	0 type | actionID
			.word 0									;  1 reserved
			.word 0,_auXIMdptr4-_startOfXIM	;2-3 pDspData
			.word 0,0								;4-5 pActionData

			; Item 5 header. 
			.word XIM_ACT_DEV |XIM_DEV_DELETE; 	0 type | actionID
			.word 0									;  1 reserved
			.word 0,_auXIMdptr5-_startOfXIM	;2-3 pDspData
			.word 0,0								;4-5 pActionData

			; Item 6 header. 
			.word XIM_ACT_INT |XIM_INT_DELETE_ONSYNC;  0 type | actionID
			.word 0									;  1 reserved
			.word 0,_auXIMdptr6-_startOfXIM	;2-3 pDspData
			.word 0,0								;4-5 pActionData

			; Item 7 header. 
			.word XIM_ACT_DEV |XIM_DEV_EXIT	;  0 type | actionID
			.word 0									;  1 reserved
			.word 0,_auXIMdptr7-_startOfXIM	;2-3 pDspData
			.word 0,0								;4-5 pActionData

_auXIMdptr0:
			.word 9									;Item 0 pDspData
			.pstring "Play"
			.word 0,0,0,0,0,0,0
			
_auXIMdptr1:
			.word 9									;Item 1 pDspData
			.pstring "Info"
			.word 0,0,0,0,0,0,0

_auXIMdptr2:
			.word 9									;Item 2 pDspData
			.pstring "Add To My Mix"
			.word 0,0

_auXIMdptr3:
			.word 9									;Item 3 pDspData
			.pstring "Shuffle"
			.word 0,0,0,0,0

_auXIMdptr4:
			.word 9									;Item 4 pDspData
			.pstring "Repeat"
			.word 0,0,0,0,0,0

_auXIMdptr5:			
			.word 9									;Item 5 pDspData
			.pstring "Delete"
			.word 0,0,0,0,0,0

_auXIMdptr6:			
			.word 9									;Item 6 pDspData
			.pstring "Delete On Sync"
			.word 0,0

_auXIMdptr7:			
			.word 9									;Item 6 pDspData
			.pstring "Exit"
			.word 0,0,0,0,0,0,0

_endOfXIM:
			.word 0,0
			.word 0,0,0,0,0, 0,0,0,0,0						
			.word 0,0,0,0
			
			.pstring "WOID"		
			
			;Default emptry entry.
			.word 8000h
			.word END_REC
		
	
;;
;; -----------------------------------------------------------------------------
_audio_sai:

			.word	0518h,1971h		; Signature
			.word	0,0				; Reserved
			.word 1					; EntryNum
			.word 0					; Reserved
			.word 0,0				; Reserved
			
			.word 0,0,0,0			; StartOfRecord
			.word 0,312,0,0
			.word 0,0,0,0			; EndOfRecord

;;
;; -----------------------------------------------------------------------------
_playlist_sai:	
_artist_sai:
_album_sai:
_genre_sai:
_recordings_sai:
		
			.word	0518h,1971h		; Signature
			.word	0,0				; Reserved
			.word 1					; EntryNum
			.word 0					; Reserved
			.word 0,0				; Reserved
			
			.word 0,0,0,0			; StartOfRecord
			.word 0,64,0,0
			.word 0,0,0,0			; EndOfRecord


;; ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
;; Playlist micro DB definition.

_playlist_mdb:	
			
			.word 64      		;		 0 LengthOfHeader
			.word 2				;      1 Attributes
			.word 0				;      2 Status
			.word	1				;      3 NumOfKeys
			.word	1				;      4 NumOfFields
			.word 0,64			; 5 -  6 RecordStart
			.word 0,0			; 7 -  8 pXIM
			
			.word	0,0,0,0,0,0 ; 9 - 14 Reserved
			
			.word 0				;     15 ID
			
			.word 0,24			;16 - 17 pDB_Name
			.word 0,34			;18 - 19 pParentFileName
			
			.word 0,44			;20 - 21 pItemName1
			.word 0,0			;22 - 23 pItemFileName1

 			;; Following definitions supports upto 18 chars display data
 			;; and 20 chars file name without changing this header. 
 			;; Strings are all packed with NULLs.
 			.word	9				
 			.pstring "Playlists"
 			.word 0,0,0,0			
aufname:	.pstring "audio.mdb"
 			.word 0,0,0,0,0
 			
 			.word 9
 			.pstring "Playlists"
 			.word 0,0,0,0
 			
			
			.word	0,0,0,0,0,	0,0,0	;54-
			
			.pstring "WOID"		;62-63	Signature.

			;Default emptry entry.
			.word 8000h
			.word END_REC
;;
;; -----------------------------------------------------------------------------
_playlist_pai:	
_artist_pai:
_album_pai:
_genre_pai:
_recordings_pai:

			.word	0116h, 2002h	; Signature
			.word 0,0				; Reserved
			.word 0,0				; Reserved
			.word 0,0				; Reserved
			
			; Index Module #1
			.word 32 				;  0 ModuleLengthInWords
			.word 1    				;  1 StatusFlag
			.word 0    				;  2 TotalEntryNum
			.word 0,0,0				;345 Reserved
			

			.word 0,0,0,0,	0,0,0,0
			.word 0,0,0,0,	0,0,0,0
			.word 0,0,0,0,	0,0,0,0
			.word 0,0


;; @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
;; Artist micro DB definition.

_artist_mdb:
			.word 64      		;		 0 LengthOfHeader
			.word 0				;      1 Attributes
			.word 0				;      2 Status
			.word	1				;      3 NumOfKeys
			.word	1				;      4 NumOfFields
			.word 0,64			; 5 -  6 RecordStart
			.word 0,0			; 7 -  8 pXIM
			
			.word	0,0,0,0,0,0 ; 9 - 14 Reserved
			
			.word 0				;     15 ID
			
			.word 0,24			;16 - 17 pDB_Name
			.word 0,34			;18 - 19 pParentFileName
			
			.word 0,44			;20 - 21 pItemName1
			.word 0,0			;22 - 23 pItemFileName1

 			;; Following definitions supports upto 18 chars display data
 			;; and 20 chars file name without changing this header. 
 			;; Strings are all packed with NULLs.
 			.word	9				
 			.pstring "Artists"
 			.word 0,0,0,0,0			
 			.pstring "audio.mdb"
 			.word 0,0,0,0,0
 			
 			.word 9
 			.pstring "Artists"
 			.word 0,0,0,0,0
 			
			
			.word	0,0,0,0,0,	0,0,0	;54-
			
			.pstring "WOID"		;62-63	Signature.

			;Default emptry entry.
			.word 8000h
			.word END_REC
			
;; @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
;; Artist micro DB definition.

_album_mdb:
			.word 64      		;		 0 LengthOfHeader
			.word 0				;      1 Attributes
			.word 0				;      2 Status
			.word	1				;      3 NumOfKeys
			.word	1				;      4 NumOfFields
			.word 0,64			; 5 -  6 RecordStart
			.word 0,0			; 7 -  8 pXIM
			
			.word	0,0,0,0,0,0 ; 9 - 14 Reserved
			
			.word 0				;     15 ID
			
			.word 0,24			;16 - 17 pDB_Name
			.word 0,34			;18 - 19 pParentFileName
			
			.word 0,44			;20 - 21 pItemName1
			.word 0,0			;22 - 23 pItemFileName1

 			;; Following definitions supports upto 18 chars display data
 			;; and 20 chars file name without changing this header. 
 			;; Strings are all packed with NULLs.
 			.word	9				
 			.pstring "Albums"
 			.word 0,0,0,0,0,0			
 			.pstring "audio.mdb"
 			.word 0,0,0,0,0
 			
 			.word 9
 			.pstring "Albums"
 			.word 0,0,0,0,0,0
 			
			
			.word	0,0,0,0,0,	0,0,0	;54-
			
			.pstring "WOID"		;62-63	Signature.

			;Default emptry entry.
			.word 8000h
			.word END_REC
			
;; @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
;; Genre micro DB definition.

_genre_mdb:	

			.word 64      		;		 0 LengthOfHeader
			.word 0				;      1 Attributes
			.word 0				;      2 Status
			.word	1				;      3 NumOfKeys
			.word	1				;      4 NumOfFields
			.word 0,64			; 5 -  6 RecordStart
			.word 0,0			; 7 -  8 pXIM
			
			.word	0,0,0,0,0,0 ; 9 - 14 Reserved
			
			.word 0				;     15 ID
			
			.word 0,24			;16 - 17 pDB_Name
			.word 0,34			;18 - 19 pParentFileName
			
			.word 0,44			;20 - 21 pItemName1
			.word 0,0			;22 - 23 pItemFileName1

 			;; Following definitions supports upto 18 chars display data
 			;; and 20 chars file name without changing this header. 
 			;; Strings are all packed with NULLs.
 			.word	9				
 			.pstring "Genres"
 			.word 0,0,0,0,0,0			
 			.pstring "audio.mdb"
 			.word 0,0,0,0,0
 			
 			.word 9
 			.pstring "Genres"
 			.word 0,0,0,0,0,0
 			
			
			.word	0,0,0,0,0,	0,0,0	;54-
			
			.pstring "WOID"		;62-63	Signature.

			;Default emptry entry.
			.word 8000h
			.word END_REC
			
;; @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
;; Recordings micro DB definition.
_recordings_mdb:	

			.word 64   			;		 0 LengthOfHeader
			.word 0				;      1 Attributes
			.word 0				;      2 Status
			.word	1				;      3 NumOfKeys
			.word	1				;      4 NumOfFields
			.word 0,64			; 5 -  6 RecordStart
			.word 0,0			; 7 -  8 pXIM
			
			.word	0,0,0,0,0,0 ; 9 - 14 Reserved
			
			.word 0				;     15 ID
			
			.word 0,24			;16 - 17 pDB_Name
			.word 0,34			;18 - 19 pParentFileName
			
			.word 0,44			;20 - 21 pItemName1
			.word 0,0			;22 - 23 pItemFileName1
			

 			;; Following definitions supports upto 18 chars display data
 			;; and 20 chars file name without changing this header. 
 			;; Strings are all packed with NULLs.
 			.word	9				
 			.pstring "Recordings"
 			.word 0,0,0,0			
 			.pstring "audio.mdb"
 			.word 0,0,0,0,0
 			
 			.word 9
 			.pstring "Recordings"
 			.word 0,0,0,0
 			
			.word	0,0,0,0,0,	0,0,0	;54-
			
			.pstring "WOID"		;62-63	Signature.
			
			;; Start of records.
			;Default emptry entry.
			.word 8000h				;64
			.word END_REC			;65
		
		
		.if 0	;; Records will be added only if there is recorded data.
			.word 8000h				;66
			.pstring "FM Radio"	;67-70
			.word 0, 0, END_REC	;71-73
			
			.word 8000h				;74
			.pstring "Line In"	;75-78
			.word 0, 0, END_REC	;79-81

			.word 8000h				;82
			.pstring "Microphone";83-87
			.word 0, END_REC		;88-89
;;
;;			
_recordings_sai:

			.word	0518h,1971h		; Signature
			.word	0,0				; Reserved
			.word 4					; EntryNum
			.word 0					; Reserved
			.word 0,0				; Reserved
			
			.word 0,0,0,0			; StartOfRecord
			.word 0,64,0,0
			.word 0,66,0,0
			.word 0,74,0,0
			.word 0,82,0,0
			.word 0,0,0,0			; EndOfRecord
		
		.endif

;;
;;*******************************************************************************
;; Reference table.
	.def _AUDIO_MDB_INIT_TABLE
	
	.align 2
	
_AUDIO_MDB_INIT_TABLE:
	.word 0
	.word 6			; Num of DBs
	
	.long	aufname
	.long _audio_mdb
	.long 314
	.long _audio_sai
	.long 20
	.long 0
	.long 0
	
	.long plfname
	.long _playlist_mdb
	.long 66
	.long _playlist_sai
	.long 20
	.long _playlist_pai
	.long 40
	
	.long arfname
	.long _artist_mdb
	.long 66
	.long _artist_sai
	.long 20
	.long _artist_pai
	.long 40
	
	.long gefname
	.long _genre_mdb
	.long 66
	.long _genre_sai
	.long 20
	.long _genre_pai
	.long 40
	
	.long alfname
	.long _album_mdb
	.long 66
	.long _album_sai
	.long 20
	.long _album_pai
	.long 40
	
	.long refname
	.long _recordings_mdb
	.long 66
	.long _recordings_sai
	.long 20
	.long _recordings_pai
	.long 40
	
;--------------------------------------------------------------------------------

;; @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
;; PC Audio micro DB definition.
	.def _pcaudio_mdb
;;
;; root DB.
	
		.asg "(_startOfPCAUDIOXIM - _pcaudio_mdb)", PCAUDIOXIM_START 

_pcaudio_mdb: 
			
			.word	256			;      0 LengthOfHeader
			.word 1				;      1 Attributes
			.word 0				;      2 Status
			.word	6				;      3 NumOfKeys
			.word	8				;      4 NumOfFields
			.word 0,256			; 5 -  6 RecordStart
			.word 0,PCAUDIOXIM_START	; 7 -  8 pXIM
			
			.word	0,0,0,0,0,0 ; 9 - 14 Reserved
			
			.word 0				;     15 ID
			
			.word 0,44			;16 - 17 pDB_Name
			.word 0,0			;18 - 19 pParentFileName
			
			.word 0,54			;20 - 21 pItemName1
			.word 0,0			;22 - 23 pItemFileName1
			.word 0,64			;24 - 25 pItemName2
			.word 0,74			;26 - 27 pItemFileName2
			.word 0,84			;28 - 29 pItemName3
			.word 0,94			;30 - 31 pItemFileName3
			.word 0,104			;32 - 33 pItemName4
			.word 0,114			;34 - 35 pItemFileName4
			.word 0,124			;36 - 37 pItemName5
			.word 0,134			;38 - 39 pItemFileName5
			.word 0,144			;40 - 41 pItemName6
			.word 0,154			;42 - 43 pItemFileName6

 			;; Following definitions supports upto 18 chars display data
 			;; and 20 chars file name without changing this header. 
 			;; Strings are all packed with NULLs.
 			.word	9			
 			.pstring "PC Library"
 			.word 0,0,0,0			
 			
 			.word	9				
 			.pstring "Songs"
 			.word 0,0,0,0,0,0	
 			
 			.word	9				
 			.pstring "Playlists"
 			.word 0,0,0,0		
			.pstring "playlist.mdb"
 			.word 0,0,0,0		
 			
 			.word	9				
 			.pstring "Artists"
 			.word 0,0,0,0,0	
			.pstring "artist.mdb"
 			.word 0,0,0,0,0
 			
 			.word	9			
 			.pstring "Albums"
 			.word 0,0,0,0,0,0	
			.pstring "albums.mdb"
 			.word 0,0,0,0,0
 			
 			.word	9			
 			.pstring "Genres"
 			.word 0,0,0,0,0,0	
			.pstring "genre.mdb"
 			.word 0,0,0,0,0
 			
 			.word	9		
			.pstring "Recordings"
 			.word 0,0,0,0	
			.pstring "recordings.mdb"
 			.word 0,0,0
 			
			; XIM data, starting from XIM_START
_startOfPCAUDIOXIM:
			.word _endOfPCAUDIOXIM-_startOfPCAUDIOXIM	;  0 Data length.
			.word	XIM_SIM_TXT | 5			;  1 dspTmplt | itemNum
			
			; Item 0 header. 
			.word XIM_ACT_DEV |XIM_DEV_OPEN 	; 	0 type | actionID
			.word 0									;  1 reserved
			.word 0,_pcauXIMdptr0-_startOfPCAUDIOXIM	;2-3 pDspData
			.word 0,0								;4-5 pActionData

			; Item 1 header. 
			.word XIM_ACT_INT |XIM_INT_FGET 	; 	0 type | actionID
			.word 0									;  1 reserved
			.word 0,_pcauXIMdptr1-_startOfPCAUDIOXIM	;2-3 pDspData
			.word 0,0								;4-5 pActionData
			
			; Item 2 header. 
			.word XIM_ACT_DEV |XIM_DEV_ADD2QUEUE; 	0 type | actionID
			.word 0									;  1 reserved
			.word 0,_pcauXIMdptr2-_startOfPCAUDIOXIM	;2-3 pDspData
			.word 0,0								;4-5 pActionData

			; Item 3 header. 
			.word XIM_ACT_DEV |XIM_DEV_DELETE; 	0 type | actionID
			.word 0									;  1 reserved
			.word 0,_pcauXIMdptr3-_startOfPCAUDIOXIM	;2-3 pDspData
			.word 0,0								;4-5 pActionData

			; Item 4 header. 
			.word XIM_ACT_DEV |XIM_DEV_EXIT	;  0 type | actionID
			.word 0									;  1 reserved
			.word 0,_pcauXIMdptr4-_startOfPCAUDIOXIM	;2-3 pDspData
			.word 0,0								;4-5 pActionData

_pcauXIMdptr0:
			.word 9									;Item 0 pDspData
			.pstring "Info"
			.word 0,0,0,0,0,0,0
			
_pcauXIMdptr1:
			.word 9									;Item 1 pDspData
			.pstring "Get File"
			.word 0,0,0,0,0

			
_pcauXIMdptr2:
			.word 9									;Item 2 pDspData
			.pstring "Add To My Mix"
			.word 0,0

_pcauXIMdptr3:			
			.word 9									;Item 3 pDspData
			.pstring "Delete"
			.word 0,0,0,0,0,0

_pcauXIMdptr4:			
			.word 9									;Item 4 pDspData
			.pstring "Exit"
			.word 0,0,0,0,0,0,0

_endOfPCAUDIOXIM:
			.word	0,0,0,0,0,	0,0,0				;246-
			
			
			.pstring "WOID"		;254-255	Signature.
			
			;Default emptry entry.
			.word 8000h
			.word END_REC
		


;; ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
;; Playlist micro DB definition.

_pcplaylist_mdb:	
			
			.word 64      		;		 0 LengthOfHeader
			.word 2				;      1 Attributes
			.word 0				;      2 Status
			.word	1				;      3 NumOfKeys
			.word	1				;      4 NumOfFields
			.word 0,64			; 5 -  6 RecordStart
			.word 0,0			; 7 -  8 pXIM
			
			.word	0,0,0,0,0,0 ; 9 - 14 Reserved
			
			.word 0				;     15 ID
			
			.word 0,24			;16 - 17 pDB_Name
			.word 0,34			;18 - 19 pParentFileName
			
			.word 0,44			;20 - 21 pItemName1
			.word 0,0			;22 - 23 pItemFileName1

 			;; Following definitions supports upto 18 chars display data
 			;; and 20 chars file name without changing this header. 
 			;; Strings are all packed with NULLs.
 			.word	9				
 			.pstring "Playlists"
 			.word 0,0,0,0			
pcaufname:	.pstring "pcaudio.mdb"
 			.word 0,0,0,0
 			
 			.word 9
 			.pstring "Playlists"
 			.word 0,0,0,0
 			
			
			.word	0,0,0,0,0,	0,0,0	;54-
			
			.pstring "WOID"		;62-63	Signature.

			;Default emptry entry.
			.word 8000h
			.word END_REC

;; @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
;; Artist micro DB definition.

_pcartist_mdb:
			.word 64      		;		 0 LengthOfHeader
			.word 0				;      1 Attributes
			.word 0				;      2 Status
			.word	1				;      3 NumOfKeys
			.word	1				;      4 NumOfFields
			.word 0,64			; 5 -  6 RecordStart
			.word 0,0			; 7 -  8 pXIM
			
			.word	0,0,0,0,0,0 ; 9 - 14 Reserved
			
			.word 0				;     15 ID
			
			.word 0,24			;16 - 17 pDB_Name
			.word 0,34			;18 - 19 pParentFileName
			
			.word 0,44			;20 - 21 pItemName1
			.word 0,0			;22 - 23 pItemFileName1

 			;; Following definitions supports upto 18 chars display data
 			;; and 20 chars file name without changing this header. 
 			;; Strings are all packed with NULLs.
 			.word	9				
 			.pstring "Artists"
 			.word 0,0,0,0,0			
 			.pstring "pcaudio.mdb"
 			.word 0,0,0,0
 			
 			.word 9
 			.pstring "Artists"
 			.word 0,0,0,0,0
 			
			
			.word	0,0,0,0,0,	0,0,0	;54-
			
			.pstring "WOID"		;62-63	Signature.

			;Default emptry entry.
			.word 8000h
			.word END_REC
			
;; @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
;; Artist micro DB definition.

_pcalbum_mdb:
			.word 64      		;		 0 LengthOfHeader
			.word 0				;      1 Attributes
			.word 0				;      2 Status
			.word	1				;      3 NumOfKeys
			.word	1				;      4 NumOfFields
			.word 0,64			; 5 -  6 RecordStart
			.word 0,0			; 7 -  8 pXIM
			
			.word	0,0,0,0,0,0 ; 9 - 14 Reserved
			
			.word 0				;     15 ID
			
			.word 0,24			;16 - 17 pDB_Name
			.word 0,34			;18 - 19 pParentFileName
			
			.word 0,44			;20 - 21 pItemName1
			.word 0,0			;22 - 23 pItemFileName1

 			;; Following definitions supports upto 18 chars display data
 			;; and 20 chars file name without changing this header. 
 			;; Strings are all packed with NULLs.
 			.word	9				
 			.pstring "Albums"
 			.word 0,0,0,0,0,0			
 			.pstring "pcaudio.mdb"
 			.word 0,0,0,0
 			
 			.word 9
 			.pstring "Albums"
 			.word 0,0,0,0,0,0
 			
			
			.word	0,0,0,0,0,	0,0,0	;54-
			
			.pstring "WOID"		;62-63	Signature.

			;Default emptry entry.
			.word 8000h
			.word END_REC
			
;; @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
;; Genre micro DB definition.

_pcgenre_mdb:	

			.word 64      		;		 0 LengthOfHeader
			.word 0				;      1 Attributes
			.word 0				;      2 Status
			.word	1				;      3 NumOfKeys
			.word	1				;      4 NumOfFields
			.word 0,64			; 5 -  6 RecordStart
			.word 0,0			; 7 -  8 pXIM
			
			.word	0,0,0,0,0,0 ; 9 - 14 Reserved
			
			.word 0				;     15 ID
			
			.word 0,24			;16 - 17 pDB_Name
			.word 0,34			;18 - 19 pParentFileName
			
			.word 0,44			;20 - 21 pItemName1
			.word 0,0			;22 - 23 pItemFileName1

 			;; Following definitions supports upto 18 chars display data
 			;; and 20 chars file name without changing this header. 
 			;; Strings are all packed with NULLs.
 			.word	9				
 			.pstring "Genres"
 			.word 0,0,0,0,0,0			
 			.pstring "pcaudio.mdb"
 			.word 0,0,0,0
 			
 			.word 9
 			.pstring "Genres"
 			.word 0,0,0,0,0,0
 			
			
			.word	0,0,0,0,0,	0,0,0	;54-
			
			.pstring "WOID"		;62-63	Signature.

			;Default emptry entry.
			.word 8000h
			.word END_REC
			
;; @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
;; Recordings micro DB definition.
_pcrecordings_mdb:	

			.word 64   			;		 0 LengthOfHeader
			.word 0				;      1 Attributes
			.word 0				;      2 Status
			.word	1				;      3 NumOfKeys
			.word	1				;      4 NumOfFields
			.word 0,64			; 5 -  6 RecordStart
			.word 0,0			; 7 -  8 pXIM
			
			.word	0,0,0,0,0,0 ; 9 - 14 Reserved
			
			.word 0				;     15 ID
			
			.word 0,24			;16 - 17 pDB_Name
			.word 0,34			;18 - 19 pParentFileName
			
			.word 0,44			;20 - 21 pItemName1
			.word 0,0			;22 - 23 pItemFileName1
			

 			;; Following definitions supports upto 18 chars display data
 			;; and 20 chars file name without changing this header. 
 			;; Strings are all packed with NULLs.
 			.word	9				
 			.pstring "Recordings"
 			.word 0,0,0,0			
 			.pstring "pcaudio.mdb"
 			.word 0,0,0,0
 			
 			.word 9
 			.pstring "Recordings"
 			.word 0,0,0,0
 			
			.word	0,0,0,0,0,	0,0,0	;54-
			
			.pstring "WOID"		;62-63	Signature.
			
			;; Start of records.
			;Default emptry entry.
			.word 8000h				;64
			.word END_REC			;65
		
		
		.if 0	;; Records will be added only if there is recorded data.
			.word 8000h				;66
			.pstring "FM Radio"	;67-70
			.word 0, 0, END_REC	;71-73
			
			.word 8000h				;74
			.pstring "Line In"	;75-78
			.word 0, 0, END_REC	;79-81

			.word 8000h				;82
			.pstring "Microphone";83-87
			.word 0, END_REC		;88-89
;;
;;			
_pcrecordings_sai:

			.word	0518h,1971h		; Signature
			.word	0,0				; Reserved
			.word 4					; EntryNum
			.word 0					; Reserved
			.word 0,0				; Reserved
			
			.word 0,0,0,0			; StartOfRecord
			.word 0,64,0,0
			.word 0,66,0,0
			.word 0,74,0,0
			.word 0,82,0,0
			.word 0,0,0,0			; EndOfRecord
		
		.endif

;;
;;*******************************************************************************
;; Reference table.
	.def _PCAUDIO_MDB_INIT_TABLE
	
	.align 2
	
_PCAUDIO_MDB_INIT_TABLE:
	.word 0
	.word 6			; Num of DBs
	
	.long	pcaufname
	.long _pcaudio_mdb
	.long 258
	.long _audio_sai
	.long 20
	.long 0
	.long 0
	
	.long plfname
	.long _pcplaylist_mdb
	.long 66
	.long _playlist_sai
	.long 20
	.long _playlist_pai
	.long 40
	
	.long arfname
	.long _pcartist_mdb
	.long 66
	.long _artist_sai
	.long 20
	.long _artist_pai
	.long 40
	
	.long gefname
	.long _pcgenre_mdb
	.long 66
	.long _genre_sai
	.long 20
	.long _genre_pai
	.long 40
	
	.long alfname
	.long _pcalbum_mdb
	.long 66
	.long _album_sai
	.long 20
	.long _album_pai
	.long 40
	
	.long refname
	.long _pcrecordings_mdb
	.long 66
	.long _recordings_sai
	.long 20
	.long _recordings_pai
	.long 40
	
;--------------------------------------------------------------------------------

;; @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
;; Identified HiSi micro DB definition.
	.def _idedhisi_mdb

idedhisifname:	.pstring "idedhisi.mdb"
 					.word 0

;;
;; root DB.

		.asg "(_startOfIDEDHISIXIM - _idedhisi_mdb)", IDEDHISIXIM_START 

_idedhisi_mdb: 

			.word	128			;      0 LengthOfHeader
			.word 1				;      1 Attributes
			.word 0				;      2 Status
			.word	1				;      3 NumOfKeys
			.word	1				;      4 NumOfFields
			.word 0,128			; 5 -  6 RecordStart
			.word 0,IDEDHISIXIM_START	; 7 -  8 pXIM
			
			.word	0,0,0,0,0,0 ; 9 - 14 Reserved
			
			.word 0				;     15 ID
			
			.word 0,24			;16 - 17 pDB_Name
			.word 0,0			;18 - 19 pParentFileName
			.word 0,34			;20 - 21 pItemName1
			.word 0,0			;22 - 23 pItemFileName1
						
 			;; Following definitions supports upto 18 chars display data
 			;; and 20 chars file name without changing this header. 
 			;; Strings are all packed with NULLs.
 			.word	9			
 			.pstring "Identified"
 			.word 0,0,0,0			
 			
 			.word	9			
 			.pstring "Identified"
 			.word 0,0,0,0			
 			
			; XIM data, starting from XIM_START
_startOfIDEDHISIXIM:
			.word _endOfIDEDHISIXIM-_startOfIDEDHISIXIM	;  0 Data length.
			.word	XIM_SIM_TXT | 5			;  1 dspTmplt | itemNum
			
			; Item 0 header. 
			.word XIM_ACT_DEV |XIM_DEV_OPEN 	; 	0 type | actionID
			.word 0									;  1 reserved
			.word 0,_idedhisiXIMdptr0-_startOfIDEDHISIXIM	;2-3 pDspData
			.word 0,0								;4-5 pActionData

			; Item 1 header. 
			.word XIM_ACT_INT |XIM_INT_FGET 	; 	0 type | actionID
			.word 0									;  1 reserved
			.word 0,_idedhisiXIMdptr1-_startOfIDEDHISIXIM	;2-3 pDspData
			.word 0,0								;4-5 pActionData
			
			; Item 2 header. 
			.word XIM_ACT_DEV |XIM_DEV_DELETEHISICLIP; 	0 type | actionID
			.word 0									;  1 reserved
			.word 0,_idedhisiXIMdptr2-_startOfIDEDHISIXIM	;2-3 pDspData
			.word 0,0								;4-5 pActionData

			; Item 3 header. 
			.word XIM_ACT_DEV |XIM_DEV_DELETEHISIINFO; 	0 type | actionID
			.word 0									;  1 reserved
			.word 0,_idedhisiXIMdptr3-_startOfIDEDHISIXIM	;2-3 pDspData
			.word 0,0								;4-5 pActionData

			; Item 4 header. 
			.word XIM_ACT_DEV |XIM_DEV_EXIT	;  0 type | actionID
			.word 0									;  1 reserved
			.word 0,_idedhisiXIMdptr4-_startOfIDEDHISIXIM	;2-3 pDspData
			.word 0,0								;4-5 pActionData

_idedhisiXIMdptr0:
			.word 9									;Item 0 pDspData
			.pstring "Info"
			.word 0,0,0,0,0,0,0
			
_idedhisiXIMdptr1:
			.word 9									;Item 1 pDspData
			.pstring "Play"
			.word 0,0,0,0,0,0,0

_idedhisiXIMdptr2:			
			.word 9									;Item 2 pDspData
			.pstring "Delete Clip"
			.word 0,0,0
			
_idedhisiXIMdptr3:
			.word 9									;Item 3 pDspData
			.pstring "Delete Info"
			.word 0,0,0

_idedhisiXIMdptr4:			
			.word 9									;Item 4 pDspData
			.pstring "Exit"
			.word 0,0,0,0,0,0,0

_endOfIDEDHISIXIM:
			
			.pstring "WOID"		;126-127	Signature.
			
			;Default emptry entry.
			.word 8000h
			.word END_REC
		
;;
;; -----------------------------------------------------------------------------
_idedhisi_sai:

			.word	0518h,1971h		; Signature
			.word	0,0				; Reserved
			.word 1					; EntryNum
			.word 0					; Reserved
			.word 0,0				; Reserved
			
			.word 0,0,0,0			; StartOfRecord
			.word 0,128,0,0
			.word 0,0,0,0			; EndOfRecord
			
;;
;;*******************************************************************************
;; Reference table.
	.def _IDEDHISI_MDB_INIT_TABLE
	
	.align 2
	
_IDEDHISI_MDB_INIT_TABLE:
	.word 0
	.word 1			; Num of DBs
	
	.long	idedhisifname
	.long _idedhisi_mdb
	.long 130
	.long _idedhisi_sai
	.long 20
	.long 0
	.long 0
;--------------------------------------------------------------------------------

;; @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
;; Unidentified HiSi micro DB definition.
	.def _unidhisi_mdb

unidhisifname:	.pstring "unidedhisi.mdb"
 					.word 0

;;
;; root DB.

		.asg "(_startOfUNIDHISIXIM - _unidhisi_mdb)", UNIDHISIXIM_START 

_unidhisi_mdb: 

			.word	128			;      0 LengthOfHeader
			.word 1				;      1 Attributes
			.word 0				;      2 Status
			.word	1				;      3 NumOfKeys
			.word	3				;      4 NumOfFields
			.word 0,128			; 5 -  6 RecordStart
			.word 0,UNIDHISIXIM_START	; 7 -  8 pXIM
			
			.word	0,0,0,0,0,0 ; 9 - 14 Reserved
			
			.word 0				;     15 ID
			
			.word 0,24			;16 - 17 pDB_Name
			.word 0,0			;18 - 19 pParentFileName
			.word 0,34			;20 - 21 pItemName1
			.word 0,0			;22 - 23 pItemFileName1
						
 			;; Following definitions supports upto 18 chars display data
 			;; and 20 chars file name without changing this header. 
 			;; Strings are all packed with NULLs.
 			.word	9			
 			.pstring "Unidentified"
 			.word 0,0,0			
 			
 			.word	9			
 			.pstring "To Be Identified"
 			.word 0			
 			
			; XIM data, starting from XIM_START
_startOfUNIDHISIXIM:
			.word _endOfUNIDHISIXIM-_startOfUNIDHISIXIM	;  0 Data length.
			.word	XIM_SIM_TXT | 3			;  1 dspTmplt | itemNum
			
			; Item 0 header. 
			.word XIM_ACT_DEV |XIM_DEV_PLAY 	; 	0 type | actionID
			.word 0									;  1 reserved
			.word 0,_unidhisiXIMdptr0-_startOfUNIDHISIXIM	;2-3 pDspData
			.word 0,0								;4-5 pActionData

			; Item 1 header. 
			.word XIM_ACT_DEV |XIM_DEV_DELETEHISICLIP; 	0 type | actionID
			.word 0									;  1 reserved
			.word 0,_unidhisiXIMdptr1-_startOfUNIDHISIXIM	;2-3 pDspData
			.word 0,0								;4-5 pActionData

			; Item 3 header. 
			.word XIM_ACT_DEV |XIM_DEV_EXIT	;  0 type | actionID
			.word 0									;  1 reserved
			.word 0,_unidhisiXIMdptr2-_startOfUNIDHISIXIM	;2-3 pDspData
			.word 0,0								;4-5 pActionData

_unidhisiXIMdptr0:
			.word 9									;Item 0 pDspData
			.pstring "Play"
			.word 0,0,0,0,0,0,0
			
_unidhisiXIMdptr1:
			.word 9									;Item 2 pDspData
			.pstring "Delete Clip"
			.word 0,0,0
			
_unidhisiXIMdptr2:			
			.word 9									;Item 4 pDspData
			.pstring "Exit"
			.word 0,0,0,0,0,0,0

_endOfUNIDHISIXIM:
			.word	0,0,0,0,0,	0,0,0,0,0		;94-103
			.word	0,0,0,0,0,	0,0,0,0,0		;104-113
			.word	0,0,0,0,0,	0,0,0,0,0		;114-123
			.word 0,0
			
			
			.pstring "WOID"		;126-127	Signature.
			
			;Default emptry entry.
			.word 8000h
			.word END_REC

;;
;;*******************************************************************************
;; Reference table.
	.def _UNIDHISI_MDB_INIT_TABLE
	
	.align 2
	
_UNIDHISI_MDB_INIT_TABLE:
	.word 0
	.word 1			; Num of DBs
	
	.long	unidhisifname
	.long _unidhisi_mdb
	.long 130
	.long _idedhisi_sai
	.long 20
	.long 0
	.long 0
;--------------------------------------------------------------------------------

;; @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
;; Unsuccessful HiSi micro DB definition.
	.def _failhisi_mdb

failhisifname:	.pstring "failedhisi.mdb"
 					.word 0

;;
;; root DB.

		.asg "(_startOfFAILHISIXIM - _failhisi_mdb)", FAILHISIXIM_START 

_failhisi_mdb: 

			.word	128			;      0 LengthOfHeader
			.word 1				;      1 Attributes
			.word 0				;      2 Status
			.word	1				;      3 NumOfKeys
			.word	1				;      4 NumOfFields
			.word 0,128			; 5 -  6 RecordStart
			.word 0,FAILHISIXIM_START	; 7 -  8 pXIM
			
			.word	0,0,0,0,0,0 ; 9 - 14 Reserved
			
			.word 0				;     15 ID
			
			.word 0,24			;16 - 17 pDB_Name
			.word 0,0			;18 - 19 pParentFileName
			.word 0,34			;20 - 21 pItemName1
			.word 0,0			;22 - 23 pItemFileName1
						
 			;; Following definitions supports upto 18 chars display data
 			;; and 20 chars file name without changing this header. 
 			;; Strings are all packed with NULLs.
 			.word	9			
 			.pstring "Unsuccessful"
 			.word 0,0,0			
 			
 			.word	9			
 			.pstring "Unsuccessful"
 			.word 0,0,0			
 			
			; XIM data, starting from XIM_START
_startOfFAILHISIXIM:
			.word _endOfFAILHISIXIM-_startOfFAILHISIXIM	;  0 Data length.
			.word	XIM_SIM_TXT | 3			;  1 dspTmplt | itemNum
			
			; Item 0 header. 
			.word XIM_ACT_DEV |XIM_DEV_PLAY 	; 	0 type | actionID
			.word 0									;  1 reserved
			.word 0,_failhisiXIMdptr0-_startOfFAILHISIXIM	;2-3 pDspData
			.word 0,0								;4-5 pActionData

			; Item 1 header. 
			.word XIM_ACT_DEV |XIM_DEV_DELETEHISICLIP; 	0 type | actionID
			.word 0									;  1 reserved
			.word 0,_failhisiXIMdptr1-_startOfFAILHISIXIM	;2-3 pDspData
			.word 0,0								;4-5 pActionData

			; Item 3 header. 
			.word XIM_ACT_DEV |XIM_DEV_EXIT	;  0 type | actionID
			.word 0									;  1 reserved
			.word 0,_failhisiXIMdptr2-_startOfFAILHISIXIM	;2-3 pDspData
			.word 0,0								;4-5 pActionData

_failhisiXIMdptr0:
			.word 9									;Item 0 pDspData
			.pstring "Play"
			.word 0,0,0,0,0,0,0
			
_failhisiXIMdptr1:
			.word 9									;Item 2 pDspData
			.pstring "Delete Clip"
			.word 0,0,0
			
_failhisiXIMdptr2:			
			.word 9									;Item 4 pDspData
			.pstring "Exit"
			.word 0,0,0,0,0,0,0

_endOfFAILHISIXIM:
			.word	0,0,0,0,0,	0,0,0,0,0		;94-103
			.word	0,0,0,0,0,	0,0,0,0,0		;104-113
			.word	0,0,0,0,0,	0,0,0,0,0		;114-123
			.word 0,0
			
			
			.pstring "WOID"		;126-127	Signature.
			
			;Default emptry entry.
			.word 8000h
			.word END_REC

;;
;;*******************************************************************************
;; Reference table.
	.def _FAILHISI_MDB_INIT_TABLE
	
	.align 2
	
_FAILHISI_MDB_INIT_TABLE:
	.word 0
	.word 1			; Num of DBs
	
	.long	failhisifname
	.long _failhisi_mdb
	.long 130
	.long _idedhisi_sai
	.long 20
	.long 0
	.long 0

;--------------------------------------------------------------------------------
		.end

;;
;; Hard-coded DB file names.
;;
		
;*****************************************************************************
;				Neuros Audio LLC. Confidential Proprietary
;*****************************************************************************/

