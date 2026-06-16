/*
 * uartLogger.c
 *
 *  Created on: Apr 4, 2026
 *      Author: baran
 */

#include "uartLogger.h"
#include "string.h"
#include "stdarg.h"
#include "stdio.h"
#include "AWG_Common.h"
#include "crc.h"
#include "rtos.h"

void LogSendFormatted(QueueHandle_t pQueue, const char *fmt, ...)
{
	CommunicationBuffer_TypeDef msg;
	static const size_t maxPayloadLength = UART_TX_MAX_MESSAGE_LENGTH - 3; //reserve for "\r\n\0"
    va_list args;

    va_start(args, fmt);
    int length = vsnprintf((char*)msg.messageFields.payload, maxPayloadLength, fmt, args);
		//len:
		//if characters fit the buffer: the number of characters written, exluding terminating NULL
		//if characters don't fit the buffer: number of characters it tried to write
    va_end(args);

    if (length < 0)
        return;

    // Clamp length safely
    if (length >= maxPayloadLength)
        msg.messageFields.length = maxPayloadLength;   // truncated
    else
        msg.messageFields.length = length;

    //now the  msg.length-th element is the terminating NULL
    //add CRLF + NULL
    msg.messageFields.payload[msg.messageFields.length] = '\r';
    msg.messageFields.payload[msg.messageFields.length+1] = '\n';
    msg.messageFields.payload[msg.messageFields.length+2] = '\0';

	msg.messageFields.length = msg.messageFields.length+2; //increase length, so that even CRLF and terminating NULL is counted in the payload length

	xSemaphoreTake(crcMutex, portMAX_DELAY);
	msg.messageFields.CRCval = HAL_CRC_Calculate(&hcrc, (uint32_t*)msg.messageFields.payload, msg.messageFields.length);
	xSemaphoreGive(crcMutex);

	msg.messageFields.commandID = CMD_ASCII_DEBUG_MESSAGE;

	xQueueSendToBack(pQueue, &msg, pdMS_TO_TICKS(10));
}

void LogSend(QueueHandle_t pQueue, const char *str)
{
	CommunicationBuffer_TypeDef msg;
	static const size_t maxPayloadLength = UART_TX_MAX_MESSAGE_LENGTH - 3; //reserve for "\r\n\0"

    size_t len = strnlen(str, maxPayloadLength);

    memcpy(msg.messageFields.payload, str, len);
    msg.messageFields.length = len;

    //now the msg.messageFields.length-th element is the place where the terminating NULL should be
	//add CRLF + NULL
	msg.messageFields.payload[msg.messageFields.length] = '\r';
	msg.messageFields.payload[msg.messageFields.length+1] = '\n';
	msg.messageFields.payload[msg.messageFields.length+2] = '\0';

	msg.messageFields.length = msg.messageFields.length+2; //increase length, so that even CRLF and terminating NULL is counted in the payload length

	xSemaphoreTake(crcMutex, portMAX_DELAY);
	msg.messageFields.CRCval = HAL_CRC_Calculate(&hcrc, (uint32_t*)msg.messageFields.payload, msg.messageFields.length);
	xSemaphoreGive(crcMutex);

	msg.messageFields.startCharacter = '$';
	msg.messageFields.commandID = CMD_ASCII_DEBUG_MESSAGE;

	xQueueSendToBack(pQueue, &msg, pdMS_TO_TICKS(10));
}
