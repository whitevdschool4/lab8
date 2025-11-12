/*
 * MY_LIS3DSH.c
 *
 *  Created on: Nov 4, 2025
 *      Author: Андрій
 */


/* MY_LIS302DL.c - simple blocking SPI driver for LIS302DL */
#include "MY_LIS3DSH.h"
#include <string.h>

/* LIS302DL registers (from datasheet) */
#define LIS_REG_WHO_AM_I   0x0F
#define LIS_REG_CTRL_REG1  0x20
#define LIS_REG_CTRL_REG2  0x21
#define LIS_REG_CTRL_REG3  0x22
#define LIS_REG_STATUS     0x27
#define LIS_REG_OUT_X      0x29
#define LIS_REG_OUT_Y      0x2B
#define LIS_REG_OUT_Z      0x2D

/* SPI read/write handling:
   SPI command format described in datasheet: for 4-wire SPI, send addr (7 bits) + R/W bit.
   For multi-byte increment, set MS bit (bit1) in command when doing bursts.
   Here we do single-byte reads/writes for LIS302DL (OUT_X/Y/Z are single bytes). */

static SPI_HandleTypeDef *lis_hspi = NULL;
static GPIO_TypeDef *lis_cs_port = NULL;
static uint16_t lis_cs_pin = 0;

static inline void CS_LOW(void)  { HAL_GPIO_WritePin(lis_cs_port, lis_cs_pin, GPIO_PIN_RESET); }
static inline void CS_HIGH(void) { HAL_GPIO_WritePin(lis_cs_port, lis_cs_pin, GPIO_PIN_SET); }

/* Write single register */
HAL_StatusTypeDef LIS302DL_WriteReg(uint8_t reg, uint8_t val)
{
    if (!lis_hspi) return HAL_ERROR;
    uint8_t tx[2];
    tx[0] = reg & 0x7F; /* write: R/W bit = 0 */
    tx[1] = val;
    CS_LOW();
    HAL_StatusTypeDef st = HAL_SPI_Transmit(lis_hspi, tx, 2, 100);
    CS_HIGH();
    return st;
}

/* Read single register */
uint8_t LIS302DL_ReadReg(uint8_t reg)
{
    if (!lis_hspi) return 0xFF;
    uint8_t addr = reg | 0x80; /* set READ bit */
    uint8_t rx = 0xFF;
    CS_LOW();
    if (HAL_SPI_Transmit(lis_hspi, &addr, 1, 100) != HAL_OK) { CS_HIGH(); return 0xFF; }
    if (HAL_SPI_Receive(lis_hspi, &rx, 1, 100) != HAL_OK) { CS_HIGH(); return 0xFF; }
    CS_HIGH();
    return rx;
}

/* Init: set lis_hspi and CS pin, enable axes and active mode.
   Example value CTRL_REG1 = 0x47 sets ODR=400Hz, PD=1 (active), FS=0/1 depending,
   and enables X/Y/Z. Many examples set 0x47 to enable active 400Hz and axes. */
void LIS302DL_Init(SPI_HandleTypeDef *hspi, GPIO_TypeDef *csPort, uint16_t csPin)
{
    lis_hspi = hspi;
    lis_cs_port = csPort;
    lis_cs_pin = csPin;
    /* ensure CS high */
    HAL_GPIO_WritePin(lis_cs_port, lis_cs_pin, GPIO_PIN_SET);
    HAL_Delay(10);

    /* Try to read WHO_AM_I (0x0F) - expected 0x3B for LIS302DL */
    uint8_t who = LIS302DL_ReadReg(LIS_REG_WHO_AM_I);
    (void)who; /* optional: log via UART to check */

    /* CTRL_REG1: power on, enable axes, choose ODR (0x47 commonly used to set 400Hz + axes enabled) */
    LIS302DL_WriteReg(LIS_REG_CTRL_REG1, 0x47);

    /* Optionally configure other registers (CTRL_REG2/3) if needed */
    HAL_Delay(10);
}

/* Read X/Y/Z (each is one signed byte) */
HAL_StatusTypeDef LIS302DL_ReadXYZ(int8_t *x, int8_t *y, int8_t *z)
{
    if (!lis_hspi) return HAL_ERROR;
    uint8_t rx;
    rx = LIS302DL_ReadReg(LIS_REG_OUT_X);
    if (rx == 0xFF) return HAL_ERROR;
    if (x) *x = (int8_t)rx;

    rx = LIS302DL_ReadReg(LIS_REG_OUT_Y);
    if (rx == 0xFF) return HAL_ERROR;
    if (y) *y = (int8_t)rx;

    rx = LIS302DL_ReadReg(LIS_REG_OUT_Z);
    if (rx == 0xFF) return HAL_ERROR;
    if (z) *z = (int8_t)rx;

    return HAL_OK;
}
