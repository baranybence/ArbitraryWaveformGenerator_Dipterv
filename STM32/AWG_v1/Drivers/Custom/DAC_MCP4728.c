/*
 * DAC_MCP4728.c
 *
 *  Created on: Apr 19, 2026
 *      Author: baran
 */


#include "DAC_MCP4728.h"

#include "stm32h7xx_hal.h"


#include "main.h"

// Pin Definitions
#define SDA_PIN GPIO_PIN_7
#define SDA_PORT GPIOB
#define SCL_PIN GPIO_PIN_6
#define SCL_PORT GPIOB
#define LDAC_PIN GPIO_PIN_1
#define LDAC_PORT GPIOA

// Helper macros for pin control
#define SDA_LOW()  (SDA_PORT->BSRR = (uint32_t)SDA_PIN << 16U)
#define SDA_HIGH() (SDA_PORT->BSRR = SDA_PIN)
#define SCL_LOW()  (SCL_PORT->BSRR = (uint32_t)SCL_PIN << 16U)
#define SCL_HIGH() (SCL_PORT->BSRR = SCL_PIN)
#define LDAC_LOW() (LDAC_PORT->BSRR = (uint32_t)LDAC_PIN << 16U)
#define LDAC_HIGH()(LDAC_PORT->BSRR = LDAC_PIN)

void I2C_Delay(void) {
    // Small delay for ~100kHz. On H7, approx 400-500 NOPs.
    for(volatile int i=0; i<1000; i++);
}

void BitBang_I2C_Start(void) {
    SDA_HIGH(); SCL_HIGH(); I2C_Delay();
    SDA_LOW();  I2C_Delay();
    SCL_LOW();  I2C_Delay();
}

void BitBang_I2C_Stop(void) {
    SDA_LOW();  I2C_Delay();
    SCL_HIGH(); I2C_Delay();
    SDA_HIGH(); I2C_Delay();
}

void BitBang_I2C_WriteByte(uint8_t byte, int byteNumber) {
    for (int i = 7; i >= 0; i--) {
        if (byte & (1 << i)) SDA_HIGH();
        else SDA_LOW();
        I2C_Delay();
        SCL_HIGH();
        I2C_Delay();

        // CRITICAL TIMING FOR MCP4728 ADDRESS CONFIG
        // LDAC must fall during the 8th clock's low period of 2nd byte
        // LDAC must rise during the 8th clock's low period of 4th byte
        if (i == 0) { // This is the end of the 8th bit
            SCL_LOW(); // Start of 8th bit negative pulse
            I2C_Delay();
            if (byteNumber == 2) LDAC_LOW();
            if (byteNumber == 4) LDAC_HIGH();
        } else {
            SCL_LOW();
        }
        I2C_Delay();
    }

    // 9th Clock (ACK bit) - Simply clock it and ignore ACK for this config
    SDA_HIGH(); // Float SDA
    SCL_HIGH(); I2C_Delay();
    SCL_LOW();  I2C_Delay();
}

void MCP4728_SetAddress(uint8_t oldAddr, uint8_t newAddr) {
    // Ensure pins are set as Output Open-Drain in CubeMX or manually here
    LDAC_HIGH();

    uint8_t b1 = 0xC0 | (oldAddr << 1);
    uint8_t b2 = 0x60 | (oldAddr << 2) | 0x01; // 01100 + old bits + 1
    uint8_t b3 = 0x60 | (newAddr << 2) | 0x02; // 01101 + new bits + 2
    uint8_t b4 = 0x60 | (newAddr << 2) | 0x03; // 01101 + new bits + 3

    BitBang_I2C_Start();
    BitBang_I2C_WriteByte(b1, 1);
    BitBang_I2C_WriteByte(b2, 2);
    BitBang_I2C_WriteByte(b3, 3);
    BitBang_I2C_WriteByte(b4, 4);
    BitBang_I2C_Stop();
}


