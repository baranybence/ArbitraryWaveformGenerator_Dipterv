/*
 * rtos.h
 *
 *  Created on: Apr 22, 2026
 *      Author: baran
 */

#ifndef INC_RTOS_H_
#define INC_RTOS_H_

#include "cmsis_os.h"
#include "AWG_Common.h"
#include "uartLogger.h"


//systemEvents eventbits
#define THREAD_INITIALIZED			(1 << 0)

//uartSenderEvents eventbits
#define UART_TX_COMPLETE			(1 << 0)

//fpgaSenderEvents eventbits
#define FPGA_TX_COMPLETE			(1 << 0)


extern uint8_t uartTxQueueStorage[UART_TX_QUEUE_LENGTH * sizeof(CommunicationBuffer_TypeDef)];
extern StaticQueue_t uartTxQueueStruct;
extern QueueHandle_t uartTxQueue;

extern EventGroupHandle_t uartSenderEvents;


extern FpgaBuffer_TypeDef fpgaTxQueueStorage[FPGA_TX_QUEUE_LENGTH];
extern StaticQueue_t fpgaTxQueueStruct;
extern QueueHandle_t fpgaTxQueue;


extern EventGroupHandle_t fpgaSenderEvents;

extern SemaphoreHandle_t sem_controlData;

extern QueueHandle_t uartRxNumberOfCharactersQueue;

extern QueueHandle_t modifiedParametersQueue;
extern QueueHandle_t inputModifiedParametersQueue;
extern QueueHandle_t valuesToGuiQueue;

extern SemaphoreHandle_t crcMutex;

#endif /* INC_RTOS_H_ */
