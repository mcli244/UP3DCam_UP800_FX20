#ifndef __I2C_H__
#define __I2C_H__

#include <stdint.h>

void I2C_Init(void);
int I2C1_Read(uint16_t slaveAddress, uint8_t *data, uint16_t size);
int I2C1_Write(uint16_t slaveAddress, uint8_t *data, uint16_t size);
int I2C1_Read_Reg(uint16_t slaveAddress, uint16_t reg, uint8_t regWidth, uint8_t *data, uint16_t size);
int I2C1_Write_Reg(uint16_t slaveAddress, uint16_t reg, uint8_t regWidth, uint8_t *data, uint16_t size);
int I2C2_Read(uint16_t slaveAddress, uint8_t *data, uint16_t size);
int I2C2_Write(uint16_t slaveAddress, uint8_t *data, uint16_t size);
int I2C1_Scan(void);
int I2C1_Probe(uint16_t slaveAddress);
#endif /*__I2C_H__*/