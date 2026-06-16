/*
 * sdCardTask.h
 *
 *  Created on: Apr 4, 2026
 *      Author: baran
 */

#ifndef INC_SDCARDTASK_H_
#define INC_SDCARDTASK_H_


#include "fatfs.h"
#include "cmsis_os.h"
#include "AWG_Common.h"
#include "AWG_Config.h"

//T20Q144 max bitstream size: 5,255,968 bits = 656 996 bytes = 642 kBytes
//16k points (16384) 14 bits data (rounded up to 16 bits): 32 768 bytes = 32 kbytes
//16 kbyte buffers

//32 bit values -> 4096 * 32 = 16 kbyte
#define SD_CHUNK_SIZE 4096

//buffer eventbits
#define BUFF_A_FILLED					(1 << 0)
#define BUFF_A_PROCESSED				(1 << 1)
#define BUFF_B_FILLED					(1 << 2)
#define BUFF_B_PROCESSED				(1 << 3)
#define BUFF_WRITE_BUFFER_COMPLETE		(1 << 4)
#define BUFF_READ_BUFFER_COMPLETE		(1 << 5)
#define BUFF_DMA_PROCESS_COMPLETE		(1 << 6)

typedef struct{
	uint32_t *bufferA;
	uint32_t *bufferB;
	uint32_t *writeBuffer;
	uint32_t *readBuffer;
	uint32_t elementNumber;
	uint32_t sizeInBytes;
	uint32_t totalBytesToProcess;
	EventGroupHandle_t eventGroup;
} DualBuffer_TypeDef;

extern DualBuffer_TypeDef sdBuffer;

extern uint16_t SD_fileToReadNumber;

void InitDualBuffer(DualBuffer_TypeDef * sdBuffer, uint32_t size, uint32_t *ptrBufferA, uint32_t *ptrBufferB);

void SDCardTask(void const * argument);

#endif /* INC_SDCARDTASK_H_ */
