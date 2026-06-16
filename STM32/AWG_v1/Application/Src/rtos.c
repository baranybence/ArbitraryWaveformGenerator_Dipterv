/*
 * rtos.c
 *
 *  Created on: Apr 22, 2026
 *      Author: baran
 */


#include "rtos.h"
#include "AWG_Common.h"

uint8_t uartTxQueueStorage[UART_TX_QUEUE_LENGTH * sizeof(CommunicationBuffer_TypeDef)];
StaticQueue_t uartTxQueueStruct;
QueueHandle_t uartTxQueue;





EventGroupHandle_t uartSenderEvents;

QueueHandle_t modifiedParametersQueue;
QueueHandle_t inputModifiedParametersQueue;
QueueHandle_t valuesToGuiQueue;

FpgaBuffer_TypeDef fpgaTxQueueStorage[FPGA_TX_QUEUE_LENGTH];
StaticQueue_t fpgaTxQueueStruct;
QueueHandle_t fpgaTxQueue;

EventGroupHandle_t fpgaSenderEvents;

QueueHandle_t uartRxNumberOfCharactersQueue;

SemaphoreHandle_t sem_controlData;

SemaphoreHandle_t crcMutex;
