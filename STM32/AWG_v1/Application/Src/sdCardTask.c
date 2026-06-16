/*
 * sdCardTask.c
 *
 *  Created on: Apr 4, 2026
 *      Author: baran
 */


#include "sdCardTask.h"
#include "uartLogger.h"
#include "uartSendTask.h"
#include "string.h"
#include "uartLogger.h"
#include "rtos.h"



FATFS file_sys_obj;
FIL file_string;
FIL file_binary;

EventBits_t uxBits;

uint16_t SD_fileToReadNumber;


DualBuffer_TypeDef sdBuffer;
uint32_t sdBufferA[SD_CHUNK_SIZE], sdBufferB[SD_CHUNK_SIZE];

void InitDualBuffer(DualBuffer_TypeDef * sdBuffer, uint32_t size, uint32_t *ptrBufferA, uint32_t *ptrBufferB)
{
	sdBuffer->elementNumber = size;
	sdBuffer->sizeInBytes = size*4;
	memset(ptrBufferA, 0, sdBuffer->sizeInBytes);
	memset(ptrBufferB, 0, sdBuffer->sizeInBytes);
	sdBuffer->bufferA = ptrBufferA;
	sdBuffer->bufferB = ptrBufferB;

	if(sdBuffer->eventGroup == NULL)
	{
		sdBuffer->eventGroup = xEventGroupCreate();
	}
	xEventGroupSetBits(sdBuffer->eventGroup, BUFF_A_PROCESSED | BUFF_B_PROCESSED);
}

void SDCArdErrorHandler()
{
	Error_Handler();
}


static void FatFsMount()
{
	FRESULT res;
	// Attaching the file system
	// See more: f_mount, file_sys_obj, SDPath
	res = f_mount(&file_sys_obj, SDPath, 1);
	if (res != FR_OK)
	{
		SDCArdErrorHandler();
	}
	LogSend(uartTxQueue, "SD card mounted");
}


static HAL_StatusTypeDef FatFsTestReadString()
{
	FRESULT res;
	// Open the szoveges.txt file in reading mode
	res = f_open(&file_string, "text.txt", FA_READ);
	if (res != FR_OK)
	{
		SDCArdErrorHandler();
	}
	char str_read[50];
	f_gets(str_read, 50, &file_string);

	LogSend(uartTxQueue, "SDCard operational");


	res = f_close(&file_string);

	return HAL_OK;
}

#define SD_BLOCK_SIZE 512

static HAL_StatusTypeDef ReadFile(char *fileName)
{
	FIL filePointer;
	FRESULT res;

	res = f_open(&filePointer, fileName, FA_READ);
	if (res != FR_OK)
	{
		SDCArdErrorHandler();
	}

	sdBuffer.totalBytesToProcess = f_size(&filePointer);

	uint32_t numberOfReadsNeeded = ceilf((float) sdBuffer.totalBytesToProcess / sdBuffer.sizeInBytes);

	UINT bytes_actually_read;
	uint8_t data = 0;
	uint8_t data_read = 0;

	EventBits_t uxBits;
	uint32_t numberOfReads = 0;

	sdBuffer.writeBuffer = sdBuffer.bufferA;
	EventBits_t processedFlag = BUFF_A_PROCESSED;
	EventBits_t filledFlag = BUFF_A_FILLED;

	uint32_t bytesToReadThisCycle;
	uint32_t bytesRead = 0;
	uint32_t bytesRemaining = 0; //number of bytes not yet read

	while(numberOfReads < numberOfReadsNeeded)
	{
		uxBits = xEventGroupWaitBits(sdBuffer.eventGroup, processedFlag, pdTRUE, pdFALSE, portMAX_DELAY);

		bytesRemaining = sdBuffer.totalBytesToProcess - bytesRead;
		bytesToReadThisCycle = bytesRemaining > sdBuffer.sizeInBytes ? sdBuffer.sizeInBytes : bytesRemaining;
		f_read(&filePointer, sdBuffer.writeBuffer, bytesToReadThisCycle, &bytes_actually_read);
		if(bytesToReadThisCycle != bytes_actually_read)
		{
			LogSend(uartTxQueue , "Bytes read from SDCard do not match target value.");
			SDCArdErrorHandler();
		}
		xEventGroupSetBits(sdBuffer.eventGroup, filledFlag);

		bytesRead += bytesToReadThisCycle;
		numberOfReads++;

		if(sdBuffer.writeBuffer == sdBuffer.bufferA)
		{
			sdBuffer.writeBuffer = sdBuffer.bufferB;
			processedFlag = BUFF_B_PROCESSED;
			filledFlag = BUFF_B_FILLED;
		}
		else
		{
			sdBuffer.writeBuffer = sdBuffer.bufferA;
			processedFlag = BUFF_A_PROCESSED;
			filledFlag = BUFF_A_FILLED;

		}


	}

	f_close(&filePointer);

	return HAL_OK;
}


void SDCardTask(void const * argument)
{
	InitDualBuffer(&sdBuffer, SD_CHUNK_SIZE, sdBufferA, sdBufferB);

	FatFsMount();
	FatFsTestReadString();
	xEventGroupSetBits(systemEvents, SYSEVENTS_SD_MOUNTED);

	while(1)
	{
		uxBits = xEventGroupWaitBits(systemEvents, SYSEVENTS_FPGA_CONFIG_REQUEST | SYSEVENTS_READ_WAVEFORM_REQUEST, pdTRUE, pdFALSE, portMAX_DELAY);

		if(uxBits & SYSEVENTS_FPGA_CONFIG_REQUEST)
		{
			ReadFile("DDS_v0_LQFP144.hex.bin");
		}

		if(uxBits & SYSEVENTS_READ_WAVEFORM_REQUEST)
		{

			char fileNameBuffer[30];
			snprintf(fileNameBuffer, 30, "wf%d.bin", SD_fileToReadNumber);

			ReadFile(fileNameBuffer);
		}

	}
}

