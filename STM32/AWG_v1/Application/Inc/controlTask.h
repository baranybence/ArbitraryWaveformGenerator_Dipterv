/*
 * controlTask.h
 *
 *  Created on: Apr 19, 2026
 *      Author: baran
 */

#ifndef SRC_CONTROLTASK_H_
#define SRC_CONTROLTASK_H_


#define UART_RX_BUFFER_SIZE 1024

#include "stdint.h"

typedef enum
{
	URS_WAITING_FOR_START = 0,
	URS_WAITING_FOR_COMMAND_ID,
	URS_WAITING_FOR_LENGTH,
	URS_WAITING_FOR_PAYLOAD,
	URS_WAITING_FOR_CRC
} UartReceiveState_TypeDef;



extern volatile UartReceiveState_TypeDef hostReceiveState;

extern volatile uint8_t uartRxDmaBuffer[UART_RX_BUFFER_SIZE];
extern volatile uint16_t old_pos;

void ControlTask(void const * argument);

#endif /* SRC_CONTROLTASK_H_ */
