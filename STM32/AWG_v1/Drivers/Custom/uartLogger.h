/*
 * uartLogger.h
 *
 *  Created on: Apr 4, 2026
 *      Author: baran
 */

#ifndef CUSTOM_UARTLOGGER_H_
#define CUSTOM_UARTLOGGER_H_

#include "cmsis_os.h"


#define UART_TX_MAX_MESSAGE_LENGTH 150


typedef struct __attribute__((packed)){
	uint8_t startCharacter;
	uint8_t commandID;
	uint16_t length; //payload length
	uint8_t payload[UART_TX_MAX_MESSAGE_LENGTH];
	uint32_t CRCval;
} MessageFields_TypeDef;

typedef union {
	uint8_t message[UART_TX_MAX_MESSAGE_LENGTH+8];
	MessageFields_TypeDef messageFields;
} CommunicationBuffer_TypeDef;



// start character, commandID, length, payload
void LogSendFormatted(QueueHandle_t pQueue, const char *fmt, ...);
void LogSend(QueueHandle_t pQueue, const char *str);

#endif /* CUSTOM_UARTLOGGER_H_ */
