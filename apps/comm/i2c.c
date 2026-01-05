#include "i2c.h"
#include "cy_pdl.h"
#include "app_version.h"
#include "cy_debug.h"
#include "cy_fx_common.h"
#include "cybsp.h"



#define I2C1_SCB        (SCB0)
#define I2C2_SCB        (SCB2)

static cy_stc_scb_i2c_context_t i2c1_context;
static cy_stc_scb_i2c_context_t i2c2_context;

static cy_en_scb_i2c_status_t Cy_I2C_MasterRead(CySCB_Type *base, uint16_t dev_addr, uint8_t *data,
                        uint16_t size, bool send_stop, cy_stc_scb_i2c_context_t *context)
{
    uint32_t timeout = 10;

    cy_en_scb_i2c_command_t ack = CY_SCB_I2C_ACK;

    /* Start transaction, send dev_addr */
    cy_en_scb_i2c_status_t status = (context->state == CY_SCB_I2C_IDLE)
        ? Cy_SCB_I2C_MasterSendStart(base, dev_addr, CY_SCB_I2C_READ_XFER, timeout,  context)
        : Cy_SCB_I2C_MasterSendReStart(base, dev_addr, CY_SCB_I2C_READ_XFER, timeout,  context);

    if (status == CY_SCB_I2C_SUCCESS)
    {
        while (size > 0) {
            if (size == 1)
            {
                ack = CY_SCB_I2C_NAK;
            }
            status = Cy_SCB_I2C_MasterReadByte(base, ack, (uint8_t *)data, timeout,  context);
            if (status != CY_SCB_I2C_SUCCESS)
            {
                DBG_APP_ERR("I2C Read Byte Error: %d\r\n", status);
                break;
            }
            --size;
            ++data;
        }
    }

    if (send_stop)
    {
        /* SCB in I2C mode is very time sensitive. In practice we have to request STOP after */
        /* each block, otherwise it may break the transmission */
        Cy_SCB_I2C_MasterSendStop(base, timeout,  context);
    }
    return status;
} //End of Cy_I2C_MasterRead()

static cy_en_scb_i2c_status_t Cy_I2C_MasterWrite(CySCB_Type *base, uint16_t dev_addr, const uint8_t *data, 
                                            uint16_t size, bool send_stop, cy_stc_scb_i2c_context_t *context)
{
    /* Clean-up hardware before transfer. Note RX FIFO is empty at here. */
    Cy_SCB_ClearMasterInterrupt(base, CY_SCB_I2C_MASTER_INTR_ALL);
    Cy_SCB_ClearTxFifo(base);
    cy_en_scb_i2c_status_t status;
    status = (context->state == CY_SCB_I2C_IDLE)
        ? Cy_SCB_I2C_MasterSendStart(base, dev_addr, CY_SCB_I2C_WRITE_XFER, 0, context)
        : Cy_SCB_I2C_MasterSendReStart(base, dev_addr, CY_SCB_I2C_WRITE_XFER,0, context);

    if (status == CY_SCB_I2C_SUCCESS)
    {
        while (size > 0)
        {
            status = Cy_SCB_I2C_MasterWriteByte(base, *data, 0, context);
            if (status != CY_SCB_I2C_SUCCESS)
            {
                DBG_APP_ERR("I2C Write Byte Error: %d\r\n", status);
                break;
            }
            --size;
            ++data;
        }
    }

    if (send_stop)
    {
        /* SCB in I2C mode is very time sensitive. In practice we have to request STOP after */
        /* each block, otherwise it may break the transmission */
        Cy_SCB_I2C_MasterSendStop(base, 0, context);
    }

    return status;
}// End of Cy_I2C_MasterWrite()

static cy_en_scb_i2c_status_t Cy_I2C_MasterWriteReg(CySCB_Type *base, uint16_t dev_addr, uint16_t reg, uint8_t regWidth, const uint8_t *data, 
                                            uint16_t size, bool send_stop, cy_stc_scb_i2c_context_t *context)
{
    /* Clean-up hardware before transfer. Note RX FIFO is empty at here. */
    Cy_SCB_ClearMasterInterrupt(base, CY_SCB_I2C_MASTER_INTR_ALL);
    Cy_SCB_ClearTxFifo(base);
    cy_en_scb_i2c_status_t status;
    status = (context->state == CY_SCB_I2C_IDLE)
        ? Cy_SCB_I2C_MasterSendStart(base, dev_addr, CY_SCB_I2C_WRITE_XFER, 0, context)
        : Cy_SCB_I2C_MasterSendReStart(base, dev_addr, CY_SCB_I2C_WRITE_XFER,0, context);

    if (status == CY_SCB_I2C_SUCCESS)
    {
        for(uint8_t i=0; i<regWidth; i++)
        {
            uint8_t reg_byte = (regWidth == 2) ? (reg >> ((1 - i) * 8)) : (reg & 0xFF);
            status = Cy_SCB_I2C_MasterWriteByte(base, reg_byte, 0, context);
            if (status != CY_SCB_I2C_SUCCESS)
            {
                DBG_APP_ERR("I2C Write Reg Byte Error: %d\r\n", status);
                return status;
            }
        }
        while (size > 0)
        {
            status = Cy_SCB_I2C_MasterWriteByte(base, *data, 0, context);
            if (status != CY_SCB_I2C_SUCCESS)
            {
                DBG_APP_ERR("I2C Write Byte Error: %d\r\n", status);
                break;
            }
            --size;
            ++data;
        }
    }

    if (send_stop)
    {
        /* SCB in I2C mode is very time sensitive. In practice we have to request STOP after */
        /* each block, otherwise it may break the transmission */
        Cy_SCB_I2C_MasterSendStop(base, 0, context);
    }

    return status;
}// End of Cy_I2C_MasterWrite()

void I2C_Init(void)
{
    static uint8_t isI2CInitialized = 0;

    if(isI2CInitialized)
        return;
    
    DBG_APP_INFO("I2C Init\r\n");
    Cy_SCB_I2C_Init (I2C1_SCB, &scb_0_config, &i2c1_context);
    Cy_SCB_I2C_Init (I2C2_SCB, &scb_2_config, &i2c2_context);

    Cy_SCB_ClearRxFifo(I2C1_SCB);
    Cy_SCB_ClearTxFifo(I2C1_SCB);
    Cy_SCB_ClearRxFifo(I2C2_SCB);
    Cy_SCB_ClearTxFifo(I2C2_SCB);

    Cy_SCB_I2C_Enable (I2C1_SCB);
    Cy_SCB_I2C_Enable (I2C2_SCB);
    isI2CInitialized = 1;
    DBG_APP_INFO("I2C Init done\r\n");
}

int I2C1_Read(uint16_t slaveAddress, uint8_t *data, uint16_t size)
{
    //DBG_APP_INFO("I2C1 Read: addr 0x%02X, size %d\r\n", slaveAddress, size);
    return Cy_I2C_MasterRead(I2C1_SCB, slaveAddress, data, size, true, &i2c1_context);
} 

int I2C1_Write(uint16_t slaveAddress, uint8_t *data, uint16_t size)
{
    //DBG_APP_INFO("I2C1 Write: addr 0x%02X, size %d\r\n", slaveAddress, size);
    return Cy_I2C_MasterWrite(I2C1_SCB, slaveAddress, data, size, true, &i2c1_context);
} 

int I2C1_Read_Reg(uint16_t slaveAddress, uint16_t reg, uint8_t regWidth, uint8_t *data, uint16_t size)
{
    int ret = 0;
    uint8_t mem_addr_buf[2];
    if (regWidth == 1)
    {
        mem_addr_buf[0] = (uint8_t)reg;
    }
    else if (regWidth == 2)
    {
        mem_addr_buf[0] = (uint8_t)(reg >> 8);
        mem_addr_buf[1] = (uint8_t)reg;
    }
    else
    {
        return CY_SCB_I2C_BAD_PARAM;
    }

    ret = I2C1_Write(slaveAddress, mem_addr_buf, regWidth);
    if(ret != CY_SCB_I2C_SUCCESS)
        return ret;
    ret = I2C1_Read(slaveAddress, data, size);
   return ret;
} 

int I2C1_Write_Reg(uint16_t slaveAddress, uint16_t reg, uint8_t regWidth, uint8_t *data, uint16_t size)
{
    return Cy_I2C_MasterWriteReg(I2C1_SCB, slaveAddress, reg, regWidth, data, size, true, &i2c1_context);
} 

int I2C1_Probe(uint16_t slaveAddress)
{
    uint8_t dummy;
    //DBG_APP_INFO("I2C1 Probe: addr 0x%02X\r\n", slaveAddress);
    return Cy_I2C_MasterRead(I2C1_SCB, slaveAddress, &dummy, 1, true, &i2c1_context);
}

int I2C1_Scan(void)
{
    for(uint16_t addr=1; addr<128; addr++) {
        if(I2C1_Probe(addr) == CY_SCB_I2C_SUCCESS) {
            DBG_APP_INFO("Found device at %d\r\n", addr);
        }else{
            DBG_APP_INFO("No device at %d\r\n", addr);
        }
    }
    DBG_APP_INFO("I2C1 Scan complete\r\n");
    return 0;
}

int I2C2_Read(uint16_t slaveAddress, uint8_t *data, uint16_t size)
{
    DBG_APP_INFO("I2C2 Read: addr 0x%02X, size %d\r\n", slaveAddress, size);
    return Cy_I2C_MasterRead(I2C2_SCB, slaveAddress, data, size, true, &i2c2_context);
} 

int I2C2_Write(uint16_t slaveAddress, uint8_t *data, uint16_t size)
{
    DBG_APP_INFO("I2C2 Write: addr 0x%02X, size %d\r\n", slaveAddress, size);
    return Cy_I2C_MasterWrite(I2C2_SCB, slaveAddress, data, size, true, &i2c2_context);
} 