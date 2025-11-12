/* MY_LIS302DL.h - simple HAL driver for LIS302DL (SPI) */
#ifndef MY_LIS302DL_H
#define MY_LIS302DL_H

#include "stm32f4xx_hal.h"
#include <stdint.h>

void LIS302DL_Init(SPI_HandleTypeDef *hspi, GPIO_TypeDef *csPort, uint16_t csPin);
HAL_StatusTypeDef LIS302DL_ReadXYZ(int8_t *x, int8_t *y, int8_t *z);
uint8_t LIS302DL_ReadReg(uint8_t reg);
HAL_StatusTypeDef LIS302DL_WriteReg(uint8_t reg, uint8_t val);

#endif /* MY_LIS302DL_H */

