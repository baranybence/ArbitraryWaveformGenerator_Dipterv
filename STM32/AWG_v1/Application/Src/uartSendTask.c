/*
 * uartSendTask.c
 *
 *  Created on: Apr 4, 2026
 *      Author: baran
 */

#include "uartSendTask.h"
#include "uartLogger.h"
#include "string.h"
#include "AWG_Common.h"
#include "AWG_Config.h"
#include "usart.h"
#include "rtos.h"
#include "crc.h"



CommunicationBuffer_TypeDef uartTxMessage;



void UartSendTask(void const * argument)
{


	uartSenderEvents = xEventGroupCreate();
	xEventGroupSetBits(uartSenderEvents, UART_TX_COMPLETE);

	while(1)
	{
		xEventGroupWaitBits(uartSenderEvents, UART_TX_COMPLETE, pdTRUE, pdFALSE, portMAX_DELAY);
		osDelay(50);
		xQueueReceive(uartTxQueue, &uartTxMessage, portMAX_DELAY);

		systemStatus.TaskLastCalledTimes.uartSendTask = xTaskGetTickCount();

		xSemaphoreTake(crcMutex, portMAX_DELAY);
		uartTxMessage.messageFields.CRCval = HAL_CRC_Calculate(&hcrc, (uint32_t*)uartTxMessage.message, uartTxMessage.messageFields.length + 4);
		xSemaphoreGive(crcMutex);

		uartTxMessage.messageFields.payload[uartTxMessage.messageFields.length+0] = (uartTxMessage.messageFields.CRCval & 0x000000FF) >> 0;
		uartTxMessage.messageFields.payload[uartTxMessage.messageFields.length+1] = (uartTxMessage.messageFields.CRCval & 0x0000FF00) >> 8;
		uartTxMessage.messageFields.payload[uartTxMessage.messageFields.length+2] = (uartTxMessage.messageFields.CRCval & 0x00FF0000) >> 16;
		uartTxMessage.messageFields.payload[uartTxMessage.messageFields.length+3] = (uartTxMessage.messageFields.CRCval & 0xFF000000) >> 24;

		HAL_UART_Transmit_DMA(&huart_PC, uartTxMessage.message, uartTxMessage.messageFields.length + 8);
	}

}

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
	if(huart == &huart_PC)
	{
		BaseType_t xHigherPriorityTaskWoken = pdFALSE;
		xEventGroupSetBitsFromISR(uartSenderEvents, UART_TX_COMPLETE, &xHigherPriorityTaskWoken);
	}
}
