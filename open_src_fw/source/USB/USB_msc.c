/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides the mass storage support.
///
/// <B>REVISION</B>
/// @li 10/09/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../system/sys_main.h"
#include "../message/message.h"
#include "usb.h"
#include "string.h"
#include <sts.h>
#include "usb_assert.h"
#include "../HDD/hdd.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

#define STORAGE_STATE_RESET			0
#define STORAGE_STATE_WAIT_FOR_CBW  1
#define STORAGE_STATE_SENDING_STALL 2
#define STORAGE_STATE_SENDING_DATA  3
#define STORAGE_STATE_SENDING_CSW   4
#define STORAGE_STATE_READ		  	5
#define STORAGE_STATE_WRITE			6

/*-------------------------------------------------------
	SCSI Commands, see spec T10/1240-D "Reduced Block
	Commands" Table 2 on P8.
-------------------------------------------------------*/
#define SCSI_COMMAND_TEST_UNIT_READY				0x00
#define SCSI_COMMAND_REQUEST_SENSE					0x03
#define SCSI_COMMAND_FORMAT_UNIT					0x04
#define SCSI_COMMAND_INQUIRY						0x12
#define SCSI_COMMAND_MODE_SELECT_6					0x15
#define SCSI_COMMAND_RESERVE_6						0x16
#define SCSI_COMMAND_RELEASE_6						0x17
#define SCSI_COMMAND_MODE_SENSE_6					0x1A
#define SCSI_COMMAND_START_STOP_UNIT				0x1B
#define SCSI_COMMAND_PREVENT_ALLOW_MEDIUM_REMOVAL	0x1E
#define SCSI_COMMAND_READ_CAPACITY					0x25
#define SCSI_COMMAND_READ_10						0x28
#define SCSI_COMMAND_WRITE_10						0x2A
#define SCSI_COMMAND_VERIFY_10						0x2F
#define SCSI_COMMAND_SYNCHRONIZE_CACHE				0x35
#define SCSI_COMMAND_WRITE_BUFFER					0x3B
#define SCSI_COMMAND_PERSISTENT_RESERVE_IN			0x5E
#define SCSI_COMMAND_PERSISTENT_RESERVE_OUT			0x5F

/*-------------------------------------------------------
	SCSI Sense Keys
-------------------------------------------------------*/
#define SCSI_SENSEKEY_NO_SENSE						0x00
#define SCSI_SENSEKEY_RECOVERED_ERROR				0x01
#define SCSI_SENSEKEY_NOT_READY						0x02
#define SCSI_SENSEKEY_MEDIA_ERROR					0x03
#define SCSI_SENSEKEY_HARDWARE_ERROR				0x04
#define SCSI_SENSEKEY_ILLEGAL_REQUEST				0x05
#define SCSI_SENSEKEY_UNIT_ATTENTION				0x06
#define SCSI_SENSEKEY_DATA_PROTECT					0x07
#define SCSI_SENSEKEY_BLANK_CHECK					0x08
#define SCSI_SENSEKEY_VENDOR_SPECIFIC				0x09
#define SCSI_SENSEKEY_COPY_ABORTED					0x0A
#define SCSI_SENSEKEY_ABORTED_COMMAND				0x0B
#define SCSI_SENSEKEY_EQUAL							0x0C
#define SCSI_SENSEKEY_VOLUME_OVERFLOW				0x0D
#define SCSI_SENSEKEY_MISCOMPARE					0x0E
#define SCSI_SENSEKEY_RESERVED						0x0F

/*-------------------------------------------------------
	SCSI Additional Sense Codes (ASC/ASCQ)
-------------------------------------------------------*/
#define SCSI_ASC_NO_ADDITIONAL_SENSE_INFORMATION	0x0000
#define SCSI_ASC_MEDIUM_NOT_PRESENT					0x003A
#define SCSI_ASC_INVALID_COMMAND_OPERATION_CODE		0x0020
#define SCSI_ASC_MEDIUM_MAY_HAVE_CHANGED			0x0028


#define CSW_STATUS_COMMAND_PASSED					0x00
#define CSW_STATUS_COMMAND_FAILED					0x01
#define CSW_STATUS_PHASE_ERROR						0x02

/*------------------------------------------------------------
 One additional word cbw[0] requires at the beginning of each
 OUT DMA transfer to hold the number of bytes transferred.
 Other 16 words are needed to cover 31 bytes of CBW packet.
------------------------------------------------------------*/
#define CBW_0   1
#define CBW_1   2
#define CBW_2   3
#define CBW_3   4
#define CBW_4   5
#define CBW_5   6
#define CBW_6   7
#define CBW_7   8
#define CBW_8   9
#define CBW_9   10
#define CBW_10  11
#define CBW_11  12
#define CBW_12  13
#define CBW_13  14
#define CBW_14  15
#define CBW_15  16

unsigned short cbw[17];

#define CSW_2   3
#define CSW_4   5
#define CSW_5   6
#define CSW_6   7

#define FAT_WORDS_PER_PHY_SECTOR 256 // 512 bytes/sector


// Bulk endpoint handlers for bulk-only mass storage class firmware.
void USB_ep2(USB_EpHandle USB_in, USB_EpHandle USB_out);
void ExecuteRead(USB_EpHandle USB_in, int First,unsigned short lun);
void ExecuteWrite(USB_EpHandle USB_out, int First,unsigned short lun);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
extern	unsigned short	bResetFlag;
USB_EpObj 				usb_EpObjIn2;
USB_EpObj 				usb_EpObjOut2;
int storage_state = 	STORAGE_STATE_RESET;
// if TRUE, meaning it is safe to remove USB cable
// by polling this flag to determine whether the data transfering is done or not.
BOOL 					bAllowMediaRemoval = TRUE;

unsigned short csw[8] =
{
  0,									/* Dummy for USB_postTransaction */
  0x5355,
  0x5342,
  0,
  0,
  0,
  0,
  0
};

unsigned short scsi_inquiry_data[] =
{
  96,								   /* size */
  0x0,
  0x8000,							   /* type = standard, RMB = 1 */
  0x0200,							   /* response format = 2 */
  (0x00<<8) | 92,					   /* 92 additional bytes */
  0x0000,
  'N' | ('E'<<8),					   /* Vendor ID bytes 8-15 */
  'U' | ('R'<<8),
  'O' | ('S'<<8),
  0x2020,
  'd' | ('i'<<8),					   /* Product ID bytes 16-31 */
  'g' | ('.'<<8),
  ' ' | ('a'<<8),
  'u' | ('d'<<8),
  'i' | ('o'<<8),
  ' ' | ('c'<<8),
  'o' | ('m'<<8),
  'p' | ('.'<<8),
  '1' | ('.'<<8),						/* Revision ID bytes 32-35 */
  '0' | ('0'<<8),
  '0' | ('6'<<8),					   /* Vendor-specific bytes 36-55 */
  '/' | ('1'<<8),
  '3' | ('/'<<8),
  '2' | ('0'<<8),
  '0' | ('2'<<8),
  0x0000,
  0x0000,
  0x0000,
  0x0000,
  0x0000,
  0x0000,							   /* bytes 56-57 */
  0x2002,							   /* Version descriptor 1 = RBC */
  0x3802,							   /* Version descriptor 2 = RBC r10a */
  0x0000,							   /* Version descriptor 3 */
  0x0000,							   /* Version descriptor 4 */
  0x0000,							   /* Version descriptor 5 */
  0x0000,							   /* Version descriptor 6 */
  0x0000,							   /* Version descriptor 7 */
  0x0000,							   /* Version descriptor 8 */
  0x0000,							   /* bytes 74-95 */
  0x0000,
  0x0000,
  0x0000,
  0x0000,
  0x0000,
  0x0000,
  0x0000,
  0x0000,
  0x0000,
  0x0000
};

#define SSD_2 3
#define SSD_7 8
unsigned short scsi_sense_data[] =
{
  26,								   /* size */
  0,									/* Dummy for USB_postTransaction */
  0x0070,							   /* Error code = 0x70 (0-1) */
  0x0000,							   /* Sense key (2-3) */
  0x0000,							   /* bytes 4-5 */
  (18<<8) | 0,						  /* Addtional length = 18 (6-7) */
  0x0000,							   /* bytes 8-11 */
  0x0000,
  0x0000,							   /* ASC/ASCQ (12-13) */
  0x0000,							   /* bytes 14-17 */
  0x0000,
  0x0000,							   /* Additional sense data (18-25) */
  0x0000,
  0x0000,
  0x0000
};

/* -----------------12/20/99 2:51AM------------------
This is hard-coded for a 128MB card !!!  Additional
 methods in the "ATA" code are required.
 --------------------------------------------------*/
unsigned short scsi_read_capacity_data[] =
{
  8,
  0,									/* Dummy for USB_postTransaction */
  0x0100,
  0xFFFF,
  0x0000,
  0x0002
};

unsigned long	media_lba = 0L;
unsigned long	cached_media_lba = FAT_INVALIDSEC;
unsigned long	media_write_lba = 0L;
unsigned long	media_write_lba_next = 0L;
unsigned short	media_lba_count = 0;
unsigned short	media_write_lba_count = 0;
BOOL			bMedia_write_pending = 0;

#define MB_0 1
unsigned short	media_buffer[FAT_WORDS_PER_PHY_SECTOR+1];
unsigned short	media_buffer2[FAT_WORDS_PER_PHY_SECTOR+1];
unsigned short	*media_buffer_ptr = &media_buffer[MB_0];

// bobris: writes arrive in chunks of up to USB_WR_SECS sectors, two
// buffers: the next chunk comes in over USB while the last one is written
// (the original took one sector, wrote it, then asked for the next).
// Word 0 of each buffer is not transferred (USB_postTransaction).
#define MWB_0 1
#define USB_WR_SECS		32
unsigned short	media_write_buffer[2][USB_WR_SECS*FAT_WORDS_PER_PHY_SECTOR+1];
static unsigned short	wrBuf;				/* buffer the pending chunk goes to */
static unsigned short	wrPendCount;		/* sectors in the pending chunk */
static unsigned long	wrPendLba;
// Reads use the same two buffers: the next chunk is read from the disk
// while the last one goes out over USB.
static unsigned short	rdBuf;				/* buffer holding the next chunk to send */
static unsigned short	rdReadyCount;		/* sectors in it (0 = none) */
static unsigned short	rdToRead;			/* sectors not yet read from the disk */
unsigned long	dCBWDataTransferLength;
int 			activityPresentFlag = 0; /* Used by LCD code to indicate USB cable present */


/*-- FUNCTIONS --------------------------------------------------------------*/

#pragma CODE_SECTION(USB_ep2, ".usb_code")
///
/// MSC main endpoint handler.
///
///
void USB_ep2(USB_EpHandle USB_in, USB_EpHandle USB_out) 
{
	static int ata_init = 0;	// 0: not initialized;
								// 1: sending media may have changed.
								// 2: ready.
	unsigned short 	ii, lun;
	unsigned long 	capacity; 	// TotalSectors - 1
	unsigned int 	capacityLo, capacityHi; // Max. capacity of the media

	if( bResetFlag == 1 ) 
	{
		storage_state = STORAGE_STATE_RESET;
		ata_init = 0;
		bResetFlag = 0;
	}

	if( !ata_init ) 
	{
		#if 0 // Not necessary. 10/12/2003, --MG
		for ( ii= 0; ii<USB_MAX_LUN; ii++ ) 
		{		
			BOOL bMounted = StorageDrives.pLogicalUnit[ii] != NULL && 
							FAT_Is_DiskMounted(StorageDrives.pLogicalUnit[ii]);
			
			StorageDrives.luStatus[ii].bMedia_installed 	= bMounted;
			StorageDrives.luStatus[ii].bMedia_ready 		= bMounted;
			StorageDrives.luStatus[ii].bMedia_write_enable 	= bMounted;
		}
		#endif
		
		ata_init = 1;
	}


	/*---------------------------------------------------
		Setup for initial CBW
	---------------------------------------------------*/
	if(storage_state == STORAGE_STATE_RESET) 
	{
		//DEBUGLOG_print("USB_ep2:Post transaction for CBW, STATE = STORAGE_STATE_WAIT_FOR_CBW \n");

		USB_abortTransaction(USB_out);

		USB_postTransaction(USB_out, 31, &cbw[0], USB_IOFLAG_NONE);
		
		// Commented out assert.  A failure return code is OK here.  If this fails, it will
		// retry.
		//bSuccess = USB_postTransaction(USB_out, 31, &cbw[0], USB_IOFLAG_NONE);
		//USB_Assert (bSuccess != USB_FALSE, kUsbErr+115);

		storage_state = STORAGE_STATE_WAIT_FOR_CBW;
	}

	/*---------------------------------------------------
		Process data
	---------------------------------------------------*/
	switch( storage_state ) 
	{
		default:
		case STORAGE_STATE_WAIT_FOR_CBW:
		{		
			if(USB_isTransactionDone(USB_out)) 
			{
				activityPresentFlag = 1;

				/* ----------------------------------
					Handle a new CBW
				-----------------------------------*/
				memmove(&csw[CSW_2], &cbw[CBW_2], 4);
				csw[CSW_6] = CSW_STATUS_COMMAND_FAILED;
	
				// cbw[CBW_5] contains high word of dCBWDataTransferLength,
				// cbw[CBW_4] contains low word of dCBWDataTransferLength.
				dCBWDataTransferLength = ((unsigned long)(cbw[CBW_5])<<16) + (unsigned long)cbw[CBW_4];


				// get the logical unit number 
				lun = cbw[CBW_6]>>8;

				// Decode the high byte of cbw[CBW_7] which is the 1st byte of CBWCB,
				// see USB MSC Bulk-Only 1.0 spec Table 5.1 on P13.
				switch((cbw[CBW_7]>>8)&0x00FF) 
				{
					case SCSI_COMMAND_INQUIRY:
					{
						//DEBUGLOG_print("USB_ep2:Post transaction for INQUIRY,STATE =  STORAGE_STATE_SENDING_DATA \n");

						if((unsigned long)scsi_inquiry_data[0] < dCBWDataTransferLength)
						{
							ii = scsi_inquiry_data[0];
						}
						else 
						{
							ii = (unsigned short)(dCBWDataTransferLength & 0xFFFFL);
						}

						//calculate number of bytes left 
						dCBWDataTransferLength -= (unsigned long)ii;

						//form CSW, see USB MSC Bulk-Only 1.0 spec Table 5.1 on P14. 
						csw[CSW_4] = (unsigned short)(dCBWDataTransferLength & 0xFFFFL);
						csw[CSW_5] = (unsigned short)(dCBWDataTransferLength >> 16);
						csw[CSW_6] = CSW_STATUS_COMMAND_PASSED;

						USB_postTransaction(USB_in, ii, &scsi_inquiry_data[1], USB_IOFLAG_NOSHORT);
						
						storage_state = STORAGE_STATE_SENDING_DATA;
						break;
					}

					case SCSI_COMMAND_REQUEST_SENSE:
					{
						//BUGLOG_printfArg2("USB_ep2: REQUEST_SENSE\n",0,0);

						if((unsigned long)scsi_sense_data[0] < dCBWDataTransferLength) 
						{
							ii = scsi_sense_data[0];
						}
						else 
						{
			  				ii = (unsigned short)(dCBWDataTransferLength & 0xFFFFL);
						}

						dCBWDataTransferLength -= (unsigned long)ii;

						csw[CSW_4] = (unsigned short)(dCBWDataTransferLength & 0xFFFFL);
						csw[CSW_5] = (unsigned short)(dCBWDataTransferLength >> 16);
						csw[CSW_6] = CSW_STATUS_COMMAND_PASSED;

						USB_postTransaction(USB_in, ii, &scsi_sense_data[1], USB_IOFLAG_NOSHORT);
						storage_state = STORAGE_STATE_SENDING_DATA;
					
						break;
					}

					case SCSI_COMMAND_TEST_UNIT_READY:
					{
						// Notify host potential media change.
						if(ata_init == 1)
						{
							ata_init = 2;
	
							scsi_sense_data[SSD_2] = SCSI_SENSEKEY_NOT_READY;
							scsi_sense_data[SSD_7] = SCSI_ASC_MEDIUM_MAY_HAVE_CHANGED;
	
							USB_postTransaction(USB_in, 13, &csw[0], USB_IOFLAG_NOSHORT);
							storage_state = STORAGE_STATE_SENDING_CSW;
						}
						else
						{
							if( LogicUnit.luStatus[lun].bMedia_ready && !bMedia_write_pending )	
							{						
								//BUGLOG_printfArg("USB_ep2: SCSI_COMMAND_TEST_UNIT_READY, LUN NO.%d\n", lun );
								
								scsi_sense_data[SSD_2] = SCSI_SENSEKEY_NO_SENSE;
								scsi_sense_data[SSD_7] = SCSI_ASC_NO_ADDITIONAL_SENSE_INFORMATION;
								csw[CSW_6] = CSW_STATUS_COMMAND_PASSED;
							}
							else 
							{
								if( LogicUnit.luStatus[lun].bMedia_installed ) 
								{
									scsi_sense_data[SSD_2] = SCSI_SENSEKEY_NOT_READY;
									scsi_sense_data[SSD_7] = SCSI_ASC_NO_ADDITIONAL_SENSE_INFORMATION;
								}
								else 
								{
									scsi_sense_data[SSD_2] = SCSI_SENSEKEY_NOT_READY;
									scsi_sense_data[SSD_7] = SCSI_ASC_MEDIUM_NOT_PRESENT;
								}
							}
							//BUGLOG_print("USB_ep2:Post transaction for TEST unit READY,CSW,STATE =  STORAGE_STATE_SENDING_CSW \n");

							USB_postTransaction(USB_in, 13, &csw[0], USB_IOFLAG_NOSHORT);
							storage_state = STORAGE_STATE_SENDING_CSW;
						}

						break;
					}

					case SCSI_COMMAND_PREVENT_ALLOW_MEDIUM_REMOVAL:
					{
						//BUGLOG_printfArg2("USB_ep2: PREVENT_ALLOW_MEDIUM_REMOVAL\n",0,0);

						if ( cbw[CBW_9] & 0x0100 )
							bAllowMediaRemoval = FALSE;
						else
							bAllowMediaRemoval = TRUE;

						if(TRUE == LogicUnit.luStatus[lun].bMedia_installed)
						{
							scsi_sense_data[SSD_2] = SCSI_SENSEKEY_NO_SENSE;
							scsi_sense_data[SSD_7] = SCSI_ASC_NO_ADDITIONAL_SENSE_INFORMATION;
						}
						else 
						{
							scsi_sense_data[SSD_2] = SCSI_SENSEKEY_NOT_READY;
							scsi_sense_data[SSD_7] = SCSI_ASC_MEDIUM_NOT_PRESENT;
						}
						
						csw[CSW_6] = CSW_STATUS_COMMAND_PASSED;

						USB_postTransaction(USB_in, 13, &csw[0], USB_IOFLAG_NONE);
					
						storage_state = STORAGE_STATE_SENDING_CSW;
						break;
					}

					case SCSI_COMMAND_READ_CAPACITY:
					{
						//DEBUGLOG_printfArg2("USB_ep2: READ_CAPACITY\n",0,0);

						capacity = LogicUnit.totalSec[lun] - 1;
						capacityLo = capacity & 0xFFFF;
						capacityHi = (capacity>>16) & 0xFFFF;
						scsi_read_capacity_data[2] = (capacityHi>>8) | (capacityHi<<8);
						scsi_read_capacity_data[3] = (capacityLo>>8) | (capacityLo<<8);

						if ( LogicUnit.luStatus[lun].bMedia_ready ) 
						{
							//DEBUGLOG_printfArg("USB_ep2: SCSI_COMMAND_READ_CAPACITY, LUN NO.%d\n", lun );

							scsi_sense_data[SSD_2] = SCSI_SENSEKEY_NO_SENSE;
							scsi_sense_data[SSD_7] = SCSI_ASC_NO_ADDITIONAL_SENSE_INFORMATION;
							csw[CSW_6] = CSW_STATUS_COMMAND_PASSED;

							if((unsigned long)scsi_read_capacity_data[0] < dCBWDataTransferLength)
								ii = scsi_read_capacity_data[0];
							else
								ii = (unsigned short)(dCBWDataTransferLength & 0xFFFFL);

							dCBWDataTransferLength -= (unsigned long)ii;
							csw[CSW_4] = (unsigned short)(dCBWDataTransferLength & 0xFFFFL);
							csw[CSW_5] = (unsigned short)(dCBWDataTransferLength >> 16);
						
							//DEBUGLOG_print("USB_ep2:Post transaction for READ CAPACITY \n");

							USB_postTransaction(USB_in, ii, &scsi_read_capacity_data[1], USB_IOFLAG_NOSHORT);
						
							storage_state = STORAGE_STATE_SENDING_DATA;
						}
						else 
						{
							scsi_sense_data[SSD_2] = SCSI_SENSEKEY_NOT_READY;
			
							if(LogicUnit.luStatus[lun].bMedia_installed)
								scsi_sense_data[SSD_7] = SCSI_ASC_NO_ADDITIONAL_SENSE_INFORMATION;
							else
								scsi_sense_data[SSD_7] = SCSI_ASC_MEDIUM_NOT_PRESENT;
			
							USB_stallEndpt(USB_in);

							//DEBUGLOG_print("USB_ep2:Post transaction for CSW (READ CAPACITY),CSW,STATE =  STORAGE_STATE_SENDING_CSW \n");

							USB_postTransaction(USB_in, 13, &csw[0], USB_IOFLAG_NOSHORT);
													
							storage_state = STORAGE_STATE_SENDING_CSW;
						}
					
						break;
					}

					case SCSI_COMMAND_READ_10:
					{				
						//DEBUGLOG_printfArg2("USB_ep2: READ_10 0x%04X%04X\n",
						//				(int)(dCBWDataTransferLength>>16),(int)(dCBWDataTransferLength&0xFFFFL));
														
						if ( LogicUnit.luStatus[lun].bMedia_ready && !bMedia_write_pending ) 
						{

							/*-----------------------------------------
							 Perform the read and counter updates
							-----------------------------------------*/
							ExecuteRead(USB_in, 1, lun);

							if( media_lba_count == 0 ) 
							{
								/*---------------------------------------------
								 We've completed queing all of the read data.
								---------------------------------------------*/
								csw[CSW_6] = CSW_STATUS_COMMAND_PASSED;
								storage_state = STORAGE_STATE_SENDING_DATA;
							}
							else 
							{
								/*------------------------------------------------------
								 Try to get ahead on the reading by coming back into
								 this task if no other tasks at same or higher priority
								 is pending.
								------------------------------------------------------*/
								storage_state = STORAGE_STATE_READ;
							}
						}
						else 
						{
							/*-----------------
							 Media not ready
							-----------------*/
							scsi_sense_data[SSD_2] = SCSI_SENSEKEY_NOT_READY;
				
							if(LogicUnit.luStatus[lun].bMedia_installed)
								scsi_sense_data[SSD_7] = SCSI_ASC_NO_ADDITIONAL_SENSE_INFORMATION;
							else
								scsi_sense_data[SSD_7] = SCSI_ASC_MEDIUM_NOT_PRESENT;
	
							USB_stallEndpt(USB_in);
							
							//DEBUGLOG_printfArg2("Execute Read Post Transaction Done\n",0,0);
	
							USB_postTransaction(USB_in, 13, &csw[0], USB_IOFLAG_NOSHORT);
							
							storage_state = STORAGE_STATE_SENDING_CSW;
						}
				
						break;
					}

					case SCSI_COMMAND_WRITE_10:
					{
						//DEBUGLOG_printfArg2("USB_ep2: WRITE_10 0x%04X%04X\n",
						//				(int)(dCBWDataTransferLength>>16),(int)(dCBWDataTransferLength&0xFFFFL));
										
						if(LogicUnit.luStatus[lun].bMedia_ready && 
							LogicUnit.luStatus[lun].bMedia_write_enable && !bMedia_write_pending) 
						{
							/*--------------------------------
							  Initialize the write counters
							--------------------------------*/
							ExecuteWrite(USB_out, 1, lun);
	
							/*-----------------------------
							 Wait for the data to come in
							-----------------------------*/
							storage_state = STORAGE_STATE_WRITE;
						}
						else 
						{
							/*------------------------------------------------
							 Reject the write request--for now, say we don't
							 know the command WRITE_10
							------------------------------------------------*/
							scsi_sense_data[SSD_2] = SCSI_SENSEKEY_ILLEGAL_REQUEST;
							scsi_sense_data[SSD_7] = SCSI_ASC_INVALID_COMMAND_OPERATION_CODE;
	
							/*---------------------------------
							 For now, just STALL the endpoint
							---------------------------------*/
							USB_stallEndpt(USB_out);
							storage_state = STORAGE_STATE_SENDING_STALL;
						}
				
						break;
			  		}

					// bobris: Linux sends these on eject / power-off. They used to
					// fall into the default branch, which stalled the bulk-out
					// endpoint for a command without data (not allowed by the
					// bulk-only spec). Nothing is cached, so just report success.
					case SCSI_COMMAND_START_STOP_UNIT:
					case SCSI_COMMAND_SYNCHRONIZE_CACHE:
					{
						scsi_sense_data[SSD_2] = SCSI_SENSEKEY_NO_SENSE;
						scsi_sense_data[SSD_7] = SCSI_ASC_NO_ADDITIONAL_SENSE_INFORMATION;
						csw[CSW_6] = CSW_STATUS_COMMAND_PASSED;
						USB_postTransaction(USB_in, 13, &csw[0], USB_IOFLAG_NONE);
						storage_state = STORAGE_STATE_SENDING_CSW;
						break;
					}

					case SCSI_COMMAND_VERIFY_10:
					{
						//DEBUGLOG_printfArg2("USB_ep2: COMMAND VERIFY\n",0,0);

						USB_postTransaction(USB_in, 13, &csw[0], USB_IOFLAG_NOSHORT);
						csw[CSW_6] = CSW_STATUS_COMMAND_PASSED;
	            		storage_state = STORAGE_STATE_SENDING_CSW;
	
						break;
					}
	
					default:
					{
						//DEBUGLOG_printfArg2("USB_ep2: unknown SCSI command\n",0,0);			
				
						scsi_sense_data[SSD_2] = SCSI_SENSEKEY_ILLEGAL_REQUEST;
						scsi_sense_data[SSD_7] = SCSI_ASC_INVALID_COMMAND_OPERATION_CODE;
				
						if(dCBWDataTransferLength == 0)
						{
							// bobris: no data stage, so no stall: just fail the
							// command in the CSW.
							USB_postTransaction(USB_in, 13, &csw[0], USB_IOFLAG_NONE);
							storage_state = STORAGE_STATE_SENDING_CSW;
						}
						else if(cbw[CBW_6]&0x80)	
						{
						/*---------------------------------------------
						 Host is expecting data from the device--need
						 to stall the endpoint.
						---------------------------------------------*/
						USB_stallEndpt(USB_in);

						//DEBUGLOG_print("USB_ep2:Post transaction for Invelid command ,STATE =  STORAGE_STATE_SENDING_CSW \n");

						USB_postTransaction(USB_in, 13, &csw[0], USB_IOFLAG_NOSHORT);
						
						storage_state = STORAGE_STATE_SENDING_CSW;
						}
						else 
						{	
							/*----------------------------------
							 For now, just STALL the endpoint
							----------------------------------*/
							USB_stallEndpt(USB_out);
							storage_state = STORAGE_STATE_SENDING_STALL;
						}
					
						break;
					}
				}
			} // end of if(USB_isTransactionDone(USB_out))
		
			break;
		}

		case STORAGE_STATE_SENDING_CSW:
		{
			if(USB_isTransactionDone(USB_in)) 
			{
				activityPresentFlag = 0;

				//DEBUGLOG_print("USB_ep2:Post transaction for CBW \n");

				USB_postTransaction(USB_out, 31, &cbw[0], USB_IOFLAG_NONE);

				storage_state = STORAGE_STATE_WAIT_FOR_CBW;
			}
			break;
		}


		case STORAGE_STATE_SENDING_DATA:
		{
			if(USB_isTransactionDone(USB_in)) 
			{
				//DEBUGLOG_printfArg2("USB_ep2: DATA-IN transaction complete\n",0,0);

				USB_postTransaction(USB_in, 13, &csw[0], USB_IOFLAG_NONE);
				
				storage_state = STORAGE_STATE_SENDING_CSW;
			}
			break;
		}


		case STORAGE_STATE_SENDING_STALL:
		{
			if(USB_isTransactionDone(USB_in)) 
			{
				//DEBUGLOG_printfArg2("USB_ep2: sending CSW\n",0,0);

				USB_postTransaction(USB_in, 13, &csw[0], USB_IOFLAG_NONE);
				
				storage_state = STORAGE_STATE_SENDING_CSW;
			}
			break;
		}


		case STORAGE_STATE_READ:
		{
			// get the logical unit number
			lun = cbw[CBW_6]>>8;

			ExecuteRead(USB_in, 0, lun);

			if(media_lba_count == 0) 
			{			
				/*---------------------------------------------
				 We've completed queing all of the read data.
				---------------------------------------------*/
				csw[CSW_6] = CSW_STATUS_COMMAND_PASSED;
				storage_state = STORAGE_STATE_SENDING_DATA;
			}
			else 
			{
				/*-------------------------------------------------------
				 Try to get ahead on the reading by coming back into
				 this task if no other tasks at same or higher priority
				 is pending.
				-------------------------------------------------------*/
	  		}
	  		break;
		}


		case STORAGE_STATE_WRITE:
		{
			/*--------------------------------------
			 Perform the write and counter updates
			--------------------------------------*/
			// get the logical unit number */
			lun = cbw[CBW_6]>>8;

			ExecuteWrite(USB_out, 0, lun);

			if( !bMedia_write_pending )	
			{
				/*----------------------------------------------
				 We've completed queing all of the write data.
				----------------------------------------------*/
				csw[CSW_6] = CSW_STATUS_COMMAND_PASSED;

				//DEBUGLOG_printfArg2("USB_ep2: WRITE_10 complete\n",0,0);

				USB_postTransaction(USB_in, 13, &csw[0], USB_IOFLAG_NONE);
				
				storage_state = STORAGE_STATE_SENDING_CSW;
			}
			break;
		}
	}
}

#pragma CODE_SECTION(_readChunk, ".usb_code")
// Read the next chunk (up to USB_WR_SECS sectors) from the medium into
// buffer b. media_lba is the next sector to read.
static void _readChunk(unsigned short lun, unsigned short b)
{
	unsigned short	n = rdToRead, ii;
	unsigned short *p = &media_write_buffer[b][MWB_0];

	if(n > USB_WR_SECS) n = USB_WR_SECS;
	if(LogicUnit.readSec[lun] == HDD__rdSec)
		HDD__readSecsUsb(media_lba, n, p, TRUE);
	else
		for(ii = 0; ii < n; ii++)
			LogicUnit.readSec[lun](media_lba + ii, p + (unsigned long)ii * FAT_WORDS_PER_PHY_SECTOR, TRUE);
	media_lba += n;
	rdToRead -= n;
	rdReadyCount = n;
}

#pragma CODE_SECTION(ExecuteRead, ".usb_code")
//---------------------------------------------------------------------------------------
// bobris: READ_10 data stage in chunks of up to USB_WR_SECS sectors; the
// next chunk is read while the last one goes out (the original sent one
// sector per transaction, reading one sector ahead).
// media_lba_count = sectors not yet handed to USB; 0 = last chunk posted.
//---------------------------------------------------------------------------------------
void ExecuteRead( USB_EpHandle USB_in, int First, unsigned short lun ) 
{
	if ( First ) 
	{
		media_lba = ((unsigned long)(cbw[CBW_8]>>8))<<24;
		media_lba |= ((unsigned long)(cbw[CBW_9]&0xFF))<<16;
		media_lba |= ((unsigned long)(cbw[CBW_9]>>8))<<8;
		media_lba |= ((unsigned long)(cbw[CBW_10]&0xFF));
		media_lba_count = (cbw[CBW_11]<<8)|(cbw[CBW_11]>>8);

		if (((unsigned long)media_lba_count)*0x200L > dCBWDataTransferLength )
			media_lba_count = (unsigned short)(dCBWDataTransferLength / 0x200L);

		cached_media_lba = FAT_INVALIDSEC;
		rdToRead = media_lba_count;
		rdReadyCount = 0;
		rdBuf = 0;
		if(rdToRead) _readChunk(lun, rdBuf);
	}

	if ( media_lba_count && USB_isTransactionDone(USB_in) ) 
	{
		unsigned long	bytes;
		unsigned short	n;

		if(rdReadyCount == 0) _readChunk(lun, rdBuf);
		n = rdReadyCount;

		bytes = (unsigned long)n * 0x200L;
		if(bytes > dCBWDataTransferLength) bytes = dCBWDataTransferLength;
		dCBWDataTransferLength -= bytes;
		csw[CSW_4] = (unsigned short)(dCBWDataTransferLength & 0xFFFFL);
		csw[CSW_5] = (unsigned short)(dCBWDataTransferLength >> 16);

		USB_postTransaction(USB_in, (unsigned short)bytes, &media_write_buffer[rdBuf][0], USB_IOFLAG_NOSHORT);
		media_lba_count -= n;

		// While that goes out, read the next chunk into the other buffer.
		rdBuf ^= 1;
		rdReadyCount = 0;
		if(rdToRead) _readChunk(lun, rdBuf);
	}
}

#pragma CODE_SECTION(_writeChunk, ".usb_code")
// Write a received chunk to the medium.
static void _writeChunk(unsigned short lun, unsigned long lba, unsigned short n, unsigned short * p)
{
	unsigned short ii;

	if(LogicUnit.writeSec[lun] == HDD__wrSec)
		HDD__writeSecsUsb(lba, n, p, TRUE);
	else
		for(ii = 0; ii < n; ii++)
			LogicUnit.writeSec[lun](lba + ii, p + (unsigned long)ii * FAT_WORDS_PER_PHY_SECTOR, TRUE);
}

#pragma CODE_SECTION(_postWriteChunk, ".usb_code")
// Ask the host for the next chunk (up to USB_WR_SECS sectors) into wrBuf.
static void _postWriteChunk(USB_EpHandle USB_out)
{
	unsigned short	n = media_write_lba_count;
	unsigned long	bytes;

	if(n > USB_WR_SECS) n = USB_WR_SECS;
	bytes = (unsigned long)n * 0x200L;
	if(bytes > dCBWDataTransferLength) bytes = dCBWDataTransferLength;

	dCBWDataTransferLength -= bytes;
	csw[CSW_4] = (unsigned short)(dCBWDataTransferLength & 0xFFFFL);
	csw[CSW_5] = (unsigned short)(dCBWDataTransferLength >> 16);

	USB_postTransaction(USB_out, (unsigned short)bytes, &media_write_buffer[wrBuf][0], USB_IOFLAG_NOSHORT);

	bMedia_write_pending = 1;
	wrPendLba = media_write_lba_next;
	wrPendCount = n;
	media_write_lba_next += n;
	media_write_lba_count -= n;
}

#pragma CODE_SECTION(ExecuteWrite, ".usb_code")
//---------------------------------------------------------------------------------------
// WRITE_10 data stage. bMedia_write_pending stays set until the last chunk
// has been received and written; the CSW is sent after that.
//---------------------------------------------------------------------------------------
void ExecuteWrite(USB_EpHandle USB_out, int First,unsigned short lun) 
{
	if ( First ) 
	{
		media_write_lba_next = ((unsigned long)(cbw[CBW_8]>>8))<<24;
		media_write_lba_next |= ((unsigned long)(cbw[CBW_9]&0xFF))<<16;
		media_write_lba_next |= ((unsigned long)(cbw[CBW_9]>>8))<<8;
		media_write_lba_next |= ((unsigned long)(cbw[CBW_10]&0xFF));

		media_write_lba_count = (cbw[CBW_11]<<8)|(cbw[CBW_11]>>8);

		if(((unsigned long)media_write_lba_count)*0x200L > dCBWDataTransferLength)
			media_write_lba_count = (unsigned short)(dCBWDataTransferLength/0x200L);
		wrBuf = 0;
	}

	if( USB_isTransactionDone(USB_out) ) 
	{
		if ( bMedia_write_pending ) 
		{
			// A chunk is in: ask for the next one into the other buffer
			// first, then write this one while it arrives.
			unsigned short	full = wrBuf;
			unsigned short	n = wrPendCount;
			unsigned long	lba = wrPendLba;

			bMedia_write_pending = 0;
			wrBuf ^= 1;
			if ( media_write_lba_count > 0 ) _postWriteChunk(USB_out);
			_writeChunk(lun, lba, n, &media_write_buffer[full][MWB_0]);
		}
		else if ( media_write_lba_count > 0 ) _postWriteChunk(USB_out);
	}
}

#pragma CODE_SECTION(USB_msc_handler, ".usb_code")
void USB_msc_handler() 
{
	while(1)
	{
		SEM_pend(SEM_usbEp2, SYS_FOREVER);
		//if(SEM_count(SEM_usbEp2)>1) SEM_reset(SEM_usbEp2, 1);
		//SEM_reset(SEM_usbEp2, 0);
		USB_ep2(&usb_EpObjIn2, &usb_EpObjOut2);
		USB_stackassert(USB_MSC_HANDLER);
	}
}


#pragma CODE_SECTION(USB_msc_config, ".usb_code")
void USB_msc_config() 
{
	USB_initEndptObj( USB0, &usb_EpObjOut2, USB_OUT_EP2, USB_BULK, 0x40, 
					  			  USB_EVENT_EOT, (USB_EVENT_ISR)FXN_USB_msc_handler );
	USB_initEndptObj( USB0, &usb_EpObjIn2 , USB_IN_EP2 , USB_BULK, 0x40, 
					              USB_EVENT_RESET|USB_EVENT_EOT,(USB_EVENT_ISR)FXN_USB_msc_handler );
	
	/*---------------------------------------------
	 Run EP2 once to get into WAIT_FOR_CBW state.
	---------------------------------------------*/
	storage_state = STORAGE_STATE_RESET;

	bResetFlag = 1;		// this flag is tested and reset in USB_ep2() function
	
	SEM_post(SEM_usbEp2);
	//USB_msc_handler();
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
