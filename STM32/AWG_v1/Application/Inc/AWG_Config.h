/*
 * AWG_Config.h
 *
 *  Created on: Apr 4, 2026
 *      Author: baran
 */

#ifndef INC_AWG_CONFIG_H_
#define INC_AWG_CONFIG_H_

#include "cmsis_os.h"
#include "spi.h"
#include "usart.h"

extern SPI_HandleTypeDef hspi2;
extern UART_HandleTypeDef huart4;
extern I2C_HandleTypeDef hi2c1;

//#define HW_TEST_MODE_1

#define huart_PC	huart4
#define hspi_FPGA	hspi2
#define hi2c_SDAC	hi2c1
#define hdma_PC_RX	hdma_uart4_rx

#define UART_SEND_TASK_PRIORITY 		(osPriorityHigh)
#define INIT_TASK_PRIORITY				(osPriorityNormal)
#define SD_CARD_TASK_PRIORITY			(osPriorityAboveNormal)
#define FPGA_TASK_PRIORITY				(osPriorityNormal)
#define CONTROL_TASK_PRIORITY			(osPriorityNormal)
#define UI_TASK_PRIORITY				(osPriorityLow)
#define INPUT_TASK_PRIORITY				(osPriorityAboveNormal)

#endif /* INC_AWG_CONFIG_H_ */
