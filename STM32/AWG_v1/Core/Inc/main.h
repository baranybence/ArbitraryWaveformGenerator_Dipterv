/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32h7xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "fonts.h"
#include "z_displ_ILI9XXX.h"
#include "z_displ_ILI9XXX_test.h"
#include "z_touch_XPT2046.h"
#include "z_touch_XPT2046_test.h"
#include "z_touch_XPT2046_menu.h"
/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define DISPL_SCK_Pin GPIO_PIN_2
#define DISPL_SCK_GPIO_Port GPIOE
#define DISPL_DC_Pin GPIO_PIN_3
#define DISPL_DC_GPIO_Port GPIOE
#define DISPL_CS_Pin GPIO_PIN_4
#define DISPL_CS_GPIO_Port GPIOE
#define SPI4_MISO_DISP_Pin GPIO_PIN_5
#define SPI4_MISO_DISP_GPIO_Port GPIOE
#define DISPL_MOSI_Pin GPIO_PIN_6
#define DISPL_MOSI_GPIO_Port GPIOE
#define B5_Pin GPIO_PIN_13
#define B5_GPIO_Port GPIOC
#define COL1_Pin GPIO_PIN_0
#define COL1_GPIO_Port GPIOC
#define COL2_Pin GPIO_PIN_1
#define COL2_GPIO_Port GPIOC
#define COL3_Pin GPIO_PIN_2
#define COL3_GPIO_Port GPIOC
#define ADC_PSMON_Pin GPIO_PIN_3
#define ADC_PSMON_GPIO_Port GPIOC
#define ADC_MOD_IN_Pin GPIO_PIN_0
#define ADC_MOD_IN_GPIO_Port GPIOA
#define DISPL_LED_Pin GPIO_PIN_1
#define DISPL_LED_GPIO_Port GPIOA
#define COL4_Pin GPIO_PIN_2
#define COL4_GPIO_Port GPIOA
#define ADC_OUT_B_Pin GPIO_PIN_3
#define ADC_OUT_B_GPIO_Port GPIOA
#define TOUCH_INT_Pin GPIO_PIN_4
#define TOUCH_INT_GPIO_Port GPIOA
#define TOUCH_INT_EXTI_IRQn EXTI4_IRQn
#define TOUCH_CS_Pin GPIO_PIN_5
#define TOUCH_CS_GPIO_Port GPIOA
#define ADC_OUT_A_Pin GPIO_PIN_6
#define ADC_OUT_A_GPIO_Port GPIOA
#define B9_Pin GPIO_PIN_7
#define B9_GPIO_Port GPIOA
#define ADC_FLT_B_Pin GPIO_PIN_4
#define ADC_FLT_B_GPIO_Port GPIOC
#define COL5_Pin GPIO_PIN_5
#define COL5_GPIO_Port GPIOC
#define B8_Pin GPIO_PIN_0
#define B8_GPIO_Port GPIOB
#define ADC_FLT_A_Pin GPIO_PIN_1
#define ADC_FLT_A_GPIO_Port GPIOB
#define B7_Pin GPIO_PIN_2
#define B7_GPIO_Port GPIOB
#define ROW1_Pin GPIO_PIN_7
#define ROW1_GPIO_Port GPIOE
#define ROW2_Pin GPIO_PIN_8
#define ROW2_GPIO_Port GPIOE
#define ROW3_Pin GPIO_PIN_9
#define ROW3_GPIO_Port GPIOE
#define ROW4_Pin GPIO_PIN_10
#define ROW4_GPIO_Port GPIOE
#define ROW5_Pin GPIO_PIN_11
#define ROW5_GPIO_Port GPIOE
#define ROW6_Pin GPIO_PIN_12
#define ROW6_GPIO_Port GPIOE
#define ROW7_Pin GPIO_PIN_13
#define ROW7_GPIO_Port GPIOE
#define ROW8_Pin GPIO_PIN_14
#define ROW8_GPIO_Port GPIOE
#define ROW9_Pin GPIO_PIN_15
#define ROW9_GPIO_Port GPIOE
#define I2C2_SCL_FP_Pin GPIO_PIN_10
#define I2C2_SCL_FP_GPIO_Port GPIOB
#define I2C2_SDA_FP_Pin GPIO_PIN_11
#define I2C2_SDA_FP_GPIO_Port GPIOB
#define LVDS_OSC_EN_Pin GPIO_PIN_12
#define LVDS_OSC_EN_GPIO_Port GPIOB
#define SPI2_SCK_FPGA_Pin GPIO_PIN_13
#define SPI2_SCK_FPGA_GPIO_Port GPIOB
#define SPI2_MISO_FPGA_Pin GPIO_PIN_14
#define SPI2_MISO_FPGA_GPIO_Port GPIOB
#define SPI2_MOSI_FPGA_Pin GPIO_PIN_15
#define SPI2_MOSI_FPGA_GPIO_Port GPIOB
#define FPGA_CS_Pin GPIO_PIN_8
#define FPGA_CS_GPIO_Port GPIOD
#define FPGA_SS_N_Pin GPIO_PIN_9
#define FPGA_SS_N_GPIO_Port GPIOD
#define FPGA_CDONE_OUT_Pin GPIO_PIN_10
#define FPGA_CDONE_OUT_GPIO_Port GPIOD
#define FPGA_CDONE_N_IN_Pin GPIO_PIN_11
#define FPGA_CDONE_N_IN_GPIO_Port GPIOD
#define ENC_A_Pin GPIO_PIN_12
#define ENC_A_GPIO_Port GPIOD
#define ENC_B_Pin GPIO_PIN_13
#define ENC_B_GPIO_Port GPIOD
#define FPGA_GP0_UART9_RX_Pin GPIO_PIN_14
#define FPGA_GP0_UART9_RX_GPIO_Port GPIOD
#define FPGA_CTRL0_UART9_TX_Pin GPIO_PIN_15
#define FPGA_CTRL0_UART9_TX_GPIO_Port GPIOD
#define FPGA_CLK0_Pin GPIO_PIN_6
#define FPGA_CLK0_GPIO_Port GPIOC
#define FPGA_CRESET_N_Pin GPIO_PIN_7
#define FPGA_CRESET_N_GPIO_Port GPIOC
#define SD_NCD_Pin GPIO_PIN_8
#define SD_NCD_GPIO_Port GPIOA
#define FPGA_CTRL1_Pin GPIO_PIN_9
#define FPGA_CTRL1_GPIO_Port GPIOA
#define FPGA_NSTATUS_N_Pin GPIO_PIN_10
#define FPGA_NSTATUS_N_GPIO_Port GPIOA
#define FPGA_CTRL2_Pin GPIO_PIN_11
#define FPGA_CTRL2_GPIO_Port GPIOA
#define B6_Pin GPIO_PIN_12
#define B6_GPIO_Port GPIOA
#define UART4_RX_PC_Pin GPIO_PIN_0
#define UART4_RX_PC_GPIO_Port GPIOD
#define UART4_TX_PC_Pin GPIO_PIN_1
#define UART4_TX_PC_GPIO_Port GPIOD
#define LED2_Pin GPIO_PIN_3
#define LED2_GPIO_Port GPIOD
#define LED1_Pin GPIO_PIN_4
#define LED1_GPIO_Port GPIOD
#define BTN1_Pin GPIO_PIN_5
#define BTN1_GPIO_Port GPIOD
#define CONF1_Pin GPIO_PIN_6
#define CONF1_GPIO_Port GPIOD
#define CONF2_Pin GPIO_PIN_7
#define CONF2_GPIO_Port GPIOD
#define SPI1_SCK_SWO_Pin GPIO_PIN_3
#define SPI1_SCK_SWO_GPIO_Port GPIOB
#define I2C1_SCL_SYS_Pin GPIO_PIN_6
#define I2C1_SCL_SYS_GPIO_Port GPIOB
#define I2C1_SDA_SYS_Pin GPIO_PIN_7
#define I2C1_SDA_SYS_GPIO_Port GPIOB
#define B2_Pin GPIO_PIN_0
#define B2_GPIO_Port GPIOE
#define DISPL_RST_Pin GPIO_PIN_1
#define DISPL_RST_GPIO_Port GPIOE

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
