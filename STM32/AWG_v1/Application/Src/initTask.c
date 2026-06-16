/*
 * InitTask.c
 *
 *  Created on: Apr 4, 2026
 *      Author: baran
 */


#include "initTask.h"
#include "stdint.h"
#include "uartLogger.h"
#include "uartSendTask.h"
#include "fpgaTask.h"
#include "AWG_Common.h"
#include "AWG_Config.h"
#include "main.h"
#include "fpgaTask.h"
#include "sdCardTask.h"
#include "controlTask.h"
#include "mcp4728.h"
#include "i2c.h"
#include "rtos.h"
#include "inputTask.h"
#include "uiTask.h"


osThreadId uartTaskHandle;
osThreadId sdCardTaskHandle;
osThreadId fpgaTaskHandle;
osThreadId controlTaskHandle;
osThreadId uiTaskHandle;
osThreadId inputTaskHandle;


void InitTask(void const * argument)
{
//	systemStatus.enabledFeatures.uiTaskEnabled = 1;
//	systemStatus.enabledFeatures.inputTaskEnabled = 1;


	HAL_GPIO_WritePin(FPGA_CRESET_N_GPIO_Port , FPGA_CRESET_N_Pin, GPIO_PIN_SET);
	HAL_GPIO_WritePin(FPGA_CS_GPIO_Port, FPGA_CS_Pin, GPIO_PIN_SET);

	//create event groups, queues, mutexes
	systemEvents = xEventGroupCreate();

	crcMutex = xSemaphoreCreateMutex();

	uartTxQueue = NULL;
	uartTxQueue = xQueueCreateStatic(UART_TX_QUEUE_LENGTH, sizeof(CommunicationBuffer_TypeDef), &uartTxQueueStorage[0], &uartTxQueueStruct);

	if(uartTxQueue == NULL)
	{
		osThreadTerminate(NULL);
	}
	else
	{
		LogSend(uartTxQueue, "UartSenderTask initialized");
	}

	inputModifiedParametersQueue = xQueueCreate(10, sizeof(PcValues_TypeDef));
	if(inputModifiedParametersQueue == NULL)
	{
		LogSend(uartTxQueue, "Could not create inputModifiedParametersQueue");
	}

	valuesToGuiQueue = xQueueCreate(10, sizeof(PcValues_TypeDef));
	if(valuesToGuiQueue == NULL)
	{
		LogSend(uartTxQueue, "Could not create valuesToGuiQueue");
	}

	fpgaTxQueue = xQueueCreateStatic(FPGA_TX_QUEUE_LENGTH, sizeof(FpgaBuffer_TypeDef), (uint8_t*)fpgaTxQueueStorage, &fpgaTxQueueStruct);

	if(fpgaTxQueue == NULL)
	{
		osThreadTerminate(NULL);
		LogSend(uartTxQueue, "Could not create fpgaTxQueue");
	}
	else
	{
		LogSend(uartTxQueue, "FPGATask initialized");
	}

	fpgaSenderEvents = xEventGroupCreate();

	sem_controlData = xSemaphoreCreateBinary();
	xSemaphoreGive(sem_controlData);

	//create and start tasks

	osThreadDef(UartSendTaskName, UartSendTask, UART_SEND_TASK_PRIORITY, 0, 2048);
	uartTaskHandle = osThreadCreate(osThread(UartSendTaskName), NULL);

	//SD
	osThreadDef(SDTaskName, SDCardTask, SD_CARD_TASK_PRIORITY, 0, 2048);
	sdCardTaskHandle = osThreadCreate(osThread(SDTaskName), NULL);


	//start uiTask
	osThreadDef(UiTaskName, UiTask, UI_TASK_PRIORITY, 0, 4096);
	if(systemStatus.enabledFeatures.uiTaskEnabled)
	{
		uiTaskHandle = osThreadCreate(osThread(UiTaskName), NULL);
	}

	systemStatus.memoryStatus.initTaskStackremainingBytes = uxTaskGetStackHighWaterMark(NULL)*4;
	xEventGroupWaitBits(systemEvents, SYSEVENTS_SD_MOUNTED, pdTRUE, pdFALSE, portMAX_DELAY);

	uint8_t configureFPGABool = !HAL_GPIO_ReadPin(CONF2_GPIO_Port, CONF2_Pin);
	if(configureFPGABool)
	{
		systemStatus.enabledFeatures.fpgaConfigurationEnabled = configureFPGABool;
		configureFPGA();
		xEventGroupWaitBits(systemEvents, SYSEVENTS_FPGA_CONFIG_DONE, pdTRUE, pdFALSE, portMAX_DELAY);
	}
	systemStatus.memoryStatus.initTaskStackremainingBytes = uxTaskGetStackHighWaterMark(NULL)*4;
	HAL_GPIO_WritePin(FPGA_CTRL0_UART9_TX_GPIO_Port, FPGA_CTRL0_UART9_TX_Pin, 1); //reset FPGA code
	fpgaValues.enableLvdsOsc = 1;
	osDelay(50);
	HAL_GPIO_WritePin(FPGA_CTRL0_UART9_TX_GPIO_Port, FPGA_CTRL0_UART9_TX_Pin, 0); //release FPGA reset


	//start FpgaTask
	osThreadDef(FpgaTaskName, FpgaTask, FPGA_TASK_PRIORITY, 0, 2048);
	fpgaTaskHandle = osThreadCreate(osThread(FpgaTaskName), NULL);
	osThreadYield();

	//start inputTask
	osThreadDef(InputTaskName, InputTask, INPUT_TASK_PRIORITY, 0, 512);
	inputTaskHandle = osThreadCreate(osThread(InputTaskName), NULL);




	//start control task
	osThreadDef(ControlTaskName, ControlTask, CONTROL_TASK_PRIORITY, 0, 2048);
	controlTaskHandle = osThreadCreate(osThread(ControlTaskName), NULL);



	while(1)
	{
		systemStatus.memoryStatus.allTimeLowestFreeHeap = xPortGetMinimumEverFreeHeapSize();
		systemStatus.memoryStatus.initTaskStackremainingBytes = uxTaskGetStackHighWaterMark(NULL)*4;
		systemStatus.memoryStatus.sdCardTaskStackRemainingBytes = uxTaskGetStackHighWaterMark(sdCardTaskHandle)*4;
		systemStatus.memoryStatus.UartSendTaskStackRemainingBytes = uxTaskGetStackHighWaterMark(uartTaskHandle)*4;
		systemStatus.memoryStatus.FpgaTaskStackRemainingBytes = uxTaskGetStackHighWaterMark(fpgaTaskHandle)*4;
		systemStatus.memoryStatus.ControlTaskStackRemainingBytes = uxTaskGetStackHighWaterMark(controlTaskHandle)*4;
		systemStatus.memoryStatus.uiTaskRemainingBytes = uxTaskGetStackHighWaterMark(uiTaskHandle)*4;
		systemStatus.memoryStatus.inputTaskRemainingBytes = uxTaskGetStackHighWaterMark(inputTaskHandle)*4;
		osDelay(100);
	}
}
