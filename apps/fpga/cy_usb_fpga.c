/***************************************************************************//**
* \file cy_usb_fpga.c
* \version 1.0
*
* Implements the I2C data handling
*
*******************************************************************************
* \copyright
* (c) (2025), Cypress Semiconductor Corporation (an Infineon company) or
* an affiliate of Cypress Semiconductor Corporation.
*
* SPDX-License-Identifier: Apache-2.0
*
* Licensed under the Apache License, Version 2.0 (the "License");
* you may not use this file except in compliance with the License.
* You may obtain a copy of the License at
*
*     http://www.apache.org/licenses/LICENSE-2.0
*
* Unless required by applicable law or agreed to in writing, software
* distributed under the License is distributed on an "AS IS" BASIS,
* WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
* See the License for the specific language governing permissions and
* limitations under the License.
*******************************************************************************/

#include "cy_usb_uvc_device.h"
#include "cy_usb_app.h"
#include "cy_usb_fpga.h"
#include "cy_usb_i2c.h"
#include "cy_usb_qspi.h"

#if FPGA_ENABLE


bool glIsFPGAConfigured = false;
cy_stc_externalFlashMetadata_t glFpgaFileMetadata;
cy_en_flash_index_t glFlashMode = SPI_FLASH_0;
cy_en_smif_slave_select_t glSlaveSelectMode = CY_SMIF_SLAVE_SELECT_0;

/*****************************************************************************
* Function Name: Cy_UVC_SendResolution
******************************************************************************
* Summary:
*  I2C writes to FGPA to set current video resolution
*
* Parameters:
*
*
* Return:
*  0 for read success, error code for unsuccess.
*****************************************************************************/
uint32_t Cy_UVC_SendResolution (uint16_t width, uint16_t height, uint16_t fps, uint8_t device_offset)
{
    cy_en_scb_i2c_status_t  status = CY_SCB_I2C_SUCCESS;

    status = Cy_I2C_Write(FPGASLAVE_ADDR,device_offset+DEVICE_IMAGE_WIDTH_MSB_ADDRESS,CY_USB_GET_MSB(width),
                                              FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);
    ASSERT_NON_BLOCK(status == CY_SCB_I2C_SUCCESS, status);

    status = Cy_I2C_Write(FPGASLAVE_ADDR,device_offset+DEVICE_IMAGE_WIDTH_LSB_ADDRESS,CY_USB_GET_LSB(width),
                                              FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);
    ASSERT_NON_BLOCK(status == CY_SCB_I2C_SUCCESS, status);

    status = Cy_I2C_Write(FPGASLAVE_ADDR,device_offset+DEVICE_IMAGE_HEIGHT_MSB_ADDRESS,CY_USB_GET_MSB(height),
                                              FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);
    ASSERT_NON_BLOCK(status == CY_SCB_I2C_SUCCESS, status);

    status = Cy_I2C_Write(FPGASLAVE_ADDR,device_offset+DEVICE_IMAGE_HEIGHT_LSB_ADDRESS,CY_USB_GET_LSB(height),
                                              FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);
    ASSERT_NON_BLOCK(status == CY_SCB_I2C_SUCCESS, status);

    status = Cy_I2C_Write(FPGASLAVE_ADDR,device_offset+FPGA_DEVICE_STREAM_MODE_ADDRESS,NO_CONVERSION,
                                              FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);
    ASSERT_NON_BLOCK(status == CY_SCB_I2C_SUCCESS, status);

    status = Cy_I2C_Write(FPGASLAVE_ADDR,device_offset+DEVICE_FPS_ADDRESS,fps,
                                              FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);
    ASSERT_NON_BLOCK(status == CY_SCB_I2C_SUCCESS, status);
    DBG_APP_INFO("I2C status = 0x%x FPS :%d \n\r",status, fps);
    return status;
} /* End of Cy_UVC_SendResolution() */

/*****************************************************************************
* Function Name: Cy_UVC_StreamStartStop
******************************************************************************
* Summary:
* Starts/Stops FPGA data streaming
*
* Parameters:
* \param device_offset
* device number (fpga implementation specific)
*
* \param IsStreamStart
* Pass 1 to start streaming from fpga elase 0
*
* Return:
*  0 for read success, error code for unsuccess.
*****************************************************************************/
cy_en_scb_i2c_status_t Cy_UVC_StreamStartStop(uint8_t device_offset, uint8_t IsStreamStart)
{
    cy_en_scb_i2c_status_t status = CY_SCB_I2C_SUCCESS;

    if(IsStreamStart)
    {
        status = Cy_I2C_Write(FPGASLAVE_ADDR,(device_offset+FPGA_DEVICE_STREAM_ENABLE_ADDRESS),CAMERA_APP_ENABLE,
                                            FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);
    }
    else
    {
        status = Cy_I2C_Write(FPGASLAVE_ADDR,(device_offset+FPGA_DEVICE_STREAM_ENABLE_ADDRESS),CAMERA_APP_DISABLE,
                                            FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);
    }


    if(status == CY_SCB_I2C_SUCCESS)
    {
        DBG_APP_INFO("Cy_UVC_StreamStartStop: Video App started = %d device_offset 0x%x\n\r",IsStreamStart, device_offset);
    }
    else
    {
        DBG_APP_ERR(" Cy_UVC_StreamStartStop: Video App start failed \n\r");
    }

    return status;
}/* End of Cy_UVC_StreamStartStop() */


/*****************************************************************************
* Function Name: Cy_UVC_SetVideoResolution
******************************************************************************
* Summary:
*  Read the i2c
*
* Parameters:
* \param format_index
* Video format Index
*
* \param resolution_index
* Video resolution Index
*
* \param device_offset
* device number (fpga implementation specific)
*
* \param devSpeed
* device USB speed
*
* Return:
*  0 for read success, error code for unsuccess.
*****************************************************************************/
uint32_t Cy_UVC_SetVideoResolution (uint8_t format_index, uint8_t resolution_index, uint8_t device_offset, uint8_t devSpeed)
{
    uint32_t status = 0;
    DBG_APP_INFO("format_index %d resolution_index %d devSpeed = %d\r\n", format_index, resolution_index, devSpeed);
    if(devSpeed >= CY_USBD_USB_DEV_SS_GEN1)
    {
        switch(resolution_index)
        {
            case CY_USB_UVC_SS_4K_FRAME_INDEX:
                /*I2C sensor reg writes can be added here*/
                status = Cy_UVC_SendResolution (CY_UVC_4K_WIDTH,  CY_UVC_4K_HEIGHT, FPS_65, device_offset);
                Cy_SysLib_DelayUs (1000);
                break;

            case CY_USB_UVC_SS_1080P_FRAME_INDEX:
                /*I2C sensor reg writes can be added here*/
                status = Cy_UVC_SendResolution (CY_UVC_1080P_WIDTH,  CY_UVC_1080P_HEIGHT, FPS_65, device_offset);
                Cy_SysLib_DelayUs (1000);
                break;
            case CY_USB_UVC_SS_480P_FRAME_INDEX:    // 
                /*I2C sensor reg writes can be added here*/
                status = Cy_UVC_SendResolution (CY_UVC_480P_WIDTH,  CY_UVC_480P_HEIGHT, FPS_120, device_offset);
                Cy_SysLib_DelayUs (1000);
                break;

            default:
                break;
        }
    }
    else
    {
        switch(resolution_index)
        {
            case CY_USB_UVC_HS_VGA_FRAME_INDEX:
                /*I2C sensor reg writes can be added here*/
                status = Cy_UVC_SendResolution (CY_UVC_VGA_WIDTH,  CY_UVC_VGA_HEIGHT, FPS_15, device_offset);
                Cy_SysLib_DelayUs (1000);
                break;
        }

    }
    return status;
} /* End of Cy_UVC_SetVideoResolution() */

/*****************************************************************************
* Function Name: Cy_ConfigFpgaRegister
******************************************************************************
* Summary:
*  FPGA Register Writes. FPGA is configured to send internally generated
*  colorbar data over FX2G3's SlaveFIFO Interface
*
* Parameters:
*
*
* Return:
*  0 for read success, error code for unsuccess.
*****************************************************************************/
cy_en_scb_i2c_status_t Cy_ConfigFpgaRegister (void)
{
    cy_en_scb_i2c_status_t status = CY_SCB_I2C_SUCCESS;
    /* Defalut resolution*/
    uint16_t width = CY_UVC_1080P_WIDTH;
    uint16_t height = CY_UVC_1080P_HEIGHT;

    /* Disable camera before configuring FPGA register */
    status = Cy_I2C_Write(FPGASLAVE_ADDR,DEVICE0_OFFSET+FPGA_DEVICE_STREAM_ENABLE_ADDRESS,CAMERA_APP_DISABLE,
                                              FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);
    ASSERT_NON_BLOCK(status == CY_SCB_I2C_SUCCESS, status);

    /* write FPGA register to enable UVC */
    status = Cy_I2C_Write(FPGASLAVE_ADDR,FPGA_UVC_U3V_SELECTION_ADDRESS,FPGA_UVC_ENABLE,
                                          FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);
    ASSERT_NON_BLOCK(status == CY_SCB_I2C_SUCCESS, status);

#if FPGA_ADDS_HEADER
#if INMD_EN

    DBG_APP_INFO("INMD Header \n\r");
    /* Enable INMD added UVC header */
    status = Cy_I2C_Write(FPGASLAVE_ADDR,FPGA_UVC_HEADER_CTRL_ADDRESS,FPGA_UVC_HEADER_INMD,
                                          FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);

#else
    DBG_APP_INFO("UVC Header by FPGA! \n\r");

    /* Enable adding UVC header by FPGA. */
    status = Cy_I2C_Write(FPGASLAVE_ADDR,FPGA_UVC_HEADER_CTRL_ADDRESS,FPGA_UVC_HEADER_ENABLE,
                                          FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);
#endif /* INMD_EN */

#else
    DBG_APP_INFO("UVC Header by FX! \n\r");
    /* Disable adding UVC header by FPGA. UVC header is added by FX20 */
    status = Cy_I2C_Write(FPGASLAVE_ADDR,FPGA_UVC_HEADER_CTRL_ADDRESS,FPGA_UVC_HEADER_DISABLE,
                                          FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);
#endif /* FPGA_ADDS_HEADER */

    ASSERT_NON_BLOCK(status == CY_SCB_I2C_SUCCESS, status);
    Cy_SysLib_DelayUs(500);


    /* Number of active device list*/
    status = Cy_I2C_Write(FPGASLAVE_ADDR,FPGA_ACTIVE_DIVICE_MASK_ADDRESS,0x01,
                                          FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);

    ASSERT_NON_BLOCK(status == CY_SCB_I2C_SUCCESS, status);
    Cy_SysLib_DelayUs(500);

    /* write FPGA register to Disable format converstion */
    status = Cy_I2C_Write(FPGASLAVE_ADDR,DEVICE0_OFFSET+FPGA_DEVICE_STREAM_MODE_ADDRESS,NO_CONVERSION,
                                          FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);
    ASSERT_NON_BLOCK(status == CY_SCB_I2C_SUCCESS, status);

    /* Select colorbar mode by default if DYNAMIC_VIDEOSOURCE is true*/
    status = Cy_I2C_Write(FPGASLAVE_ADDR,DEVICE0_OFFSET+DEVICE_SOURCE_TYPE_ADDRESS,INTERNAL_COLORBAR,
                                          FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);
    ASSERT_NON_BLOCK(status == CY_SCB_I2C_SUCCESS, status);

    /* Inform active threads*/
    status = Cy_I2C_Write(FPGASLAVE_ADDR,DEVICE0_OFFSET+DEVICE_ACTIVE_TREAD_INFO_ADDRESS,1,
                                          FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);
    ASSERT_NON_BLOCK(status == CY_SCB_I2C_SUCCESS, status);

    /* inform active sockets*/
    status = Cy_I2C_Write(FPGASLAVE_ADDR,DEVICE0_OFFSET+DEVICE_THREAD2_SOCKET_INFO_ADDRESS,0,
                                          FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);
    ASSERT_NON_BLOCK(status == CY_SCB_I2C_SUCCESS, status);

    /* Thread 2 information*/
    status = Cy_I2C_Write(FPGASLAVE_ADDR,DEVICE0_OFFSET+DEVICE_THREAD2_INFO_ADDRESS,0,
                                          FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);
    ASSERT_NON_BLOCK(status == CY_SCB_I2C_SUCCESS, status);


    /* Thread 1 information*/
    status = Cy_I2C_Write(FPGASLAVE_ADDR,DEVICE0_OFFSET+DEVICE_THREAD1_INFO_ADDRESS,0,
                                          FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);
    ASSERT_NON_BLOCK(status == CY_SCB_I2C_SUCCESS, status);

    /* Thread 1 socket information*/
    status = Cy_I2C_Write(FPGASLAVE_ADDR,DEVICE0_OFFSET+DEVICE_THREAD1_SOCKET_INFO_ADDRESS,0,
                                          FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);
    ASSERT_NON_BLOCK(status == CY_SCB_I2C_SUCCESS, status);

    /* Clear FPGA register during power up, this will get update when firmware detects HDMI */
    status = Cy_I2C_Write(FPGASLAVE_ADDR,DEVICE0_OFFSET+DEVICE_HDMI_SOURCE_INFO_ADDRESS,HDMI_DISCONECT,
                                          FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);
    ASSERT_NON_BLOCK(status == CY_SCB_I2C_SUCCESS, status);


    /* Update default resolution width size used by Firmware */
    status = Cy_I2C_Write(FPGASLAVE_ADDR,DEVICE0_OFFSET+DEVICE_IMAGE_WIDTH_MSB_ADDRESS,CY_GET_MSB(width),
                                              FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);
    ASSERT_NON_BLOCK(status == CY_SCB_I2C_SUCCESS, status);

    status = Cy_I2C_Write(FPGASLAVE_ADDR,DEVICE0_OFFSET+DEVICE_IMAGE_WIDTH_LSB_ADDRESS,CY_GET_LSB(width),
                                              FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);
    ASSERT_NON_BLOCK(status == CY_SCB_I2C_SUCCESS, status);

    /* Update default resolution height size used by Firmware */
    status = Cy_I2C_Write(FPGASLAVE_ADDR,DEVICE0_OFFSET+DEVICE_IMAGE_HEIGHT_MSB_ADDRESS,CY_GET_MSB(height),
                                              FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);
    ASSERT_NON_BLOCK(status == CY_SCB_I2C_SUCCESS, status);

    status = Cy_I2C_Write(FPGASLAVE_ADDR,DEVICE0_OFFSET+DEVICE_IMAGE_HEIGHT_LSB_ADDRESS,CY_GET_LSB(height),
                                              FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);
    ASSERT_NON_BLOCK(status == CY_SCB_I2C_SUCCESS, status);

    /* default fps*/
    status = Cy_I2C_Write(FPGASLAVE_ADDR,DEVICE0_OFFSET+DEVICE_FPS_ADDRESS,FPS_DEFAULT,
                                          FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);
    ASSERT_NON_BLOCK(status == CY_SCB_I2C_SUCCESS, status);

    return status;
} /* End of Cy_ConfigFpgaRegister() */


cy_en_scb_i2c_status_t Cy_FPGAConfigDMABuffSize(uint32_t dmaBufferSize)
{
    cy_en_scb_i2c_status_t  status = CY_SCB_I2C_SUCCESS;
    DBG_APP_INFO("DMA Buffer Size (bytes) %d \n\r",dmaBufferSize);

    /* Update DMA buffer size used by Firmware */
    status = Cy_I2C_Write(FPGASLAVE_ADDR,DEVICE0_OFFSET + DEVICE_BUFFER_SIZE_MSB_ADDRESS,
                                        CY_GET_MSB(dmaBufferSize),
                                        FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);
    ASSERT_NON_BLOCK(status == CY_SCB_I2C_SUCCESS, status);

    status = Cy_I2C_Write(FPGASLAVE_ADDR,DEVICE0_OFFSET+DEVICE_BUFFER_SIZE_LSB_ADDRESS,
                                        CY_GET_LSB(dmaBufferSize),
                                        FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);
    ASSERT_NON_BLOCK(status == CY_SCB_I2C_SUCCESS, status);

    return status;
}




/*****************************************************************************
* Function Name: Cy_FPGAPhyLnkTraining
******************************************************************************
* Summary:
*  I2C wRites to FPGA to set up Phy & Link trianing patterns
*
* Parameters:
*
*
* Return:
*  0 for read success, error code for unsuccess.
*****************************************************************************/
cy_en_scb_i2c_status_t Cy_FPGAPhyLnkTraining (void)
{
    cy_en_scb_i2c_status_t  status = CY_SCB_I2C_SUCCESS;
    /* write FPGA register to Disable format converstion */

    status = Cy_I2C_Write(FPGASLAVE_ADDR,DEVICE0_OFFSET+FPGA_DEVICE_STREAM_ENABLE_ADDRESS,CAMERA_APP_DISABLE,
                                              FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);
    ASSERT_NON_BLOCK(status == CY_SCB_I2C_SUCCESS, status);
    Cy_SysLib_DelayUs(10);
#if LINK_TRAINING
    SET_BIT (glPhyLinkTrainControl, FPGA_LINK_CONTROL|FPGA_PHY_CONTROL);

    status = Cy_I2C_Write(FPGASLAVE_ADDR,FPGA_PHY_LINK_CONTROL_ADDRESS,glPhyLinkTrainControl,
                                          FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);
    ASSERT_NON_BLOCK(status == CY_SCB_I2C_SUCCESS, status);
    Cy_SysLib_DelayUs(10);

    status = Cy_I2C_Write(FPGASLAVE_ADDR, FPGA_LVDS_PHY_TRAINING_ADDRESS, PHY_TRAINING_PATTERN_BYTE,
                           FPGA_I2C_ADDRESS_WIDTH, FPGA_I2C_DATA_WIDTH);
    ASSERT_NON_BLOCK(status == CY_SCB_I2C_SUCCESS, status);
    Cy_SysLib_DelayUs(10);

    status = Cy_I2C_Write(FPGASLAVE_ADDR,FPGA_LVDS_LINK_TRAINING_BLK_P0_ADDRESS,CY_USB_DWORD_GET_BYTE0(LINK_TRAINING_PATTERN_BYTE),
                                          FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);
    ASSERT_NON_BLOCK(status == CY_SCB_I2C_SUCCESS, status);
    Cy_SysLib_DelayUs (10);

    status = Cy_I2C_Write(FPGASLAVE_ADDR,FPGA_LVDS_LINK_TRAINING_BLK_P1_ADDRESS,CY_USB_DWORD_GET_BYTE1(LINK_TRAINING_PATTERN_BYTE),
                                          FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);
    ASSERT_NON_BLOCK(status == CY_SCB_I2C_SUCCESS, status);
    Cy_SysLib_DelayUs (10);

    status = Cy_I2C_Write(FPGASLAVE_ADDR,FPGA_LVDS_LINK_TRAINING_BLK_P2_ADDRESS,CY_USB_DWORD_GET_BYTE2(LINK_TRAINING_PATTERN_BYTE),
                                          FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);
    ASSERT_NON_BLOCK(status == CY_SCB_I2C_SUCCESS, status);
    Cy_SysLib_DelayUs (10);

    status = Cy_I2C_Write(FPGASLAVE_ADDR,FPGA_LVDS_LINK_TRAINING_BLK_P3_ADDRESS,CY_USB_DWORD_GET_BYTE3(LINK_TRAINING_PATTERN_BYTE),
                                          FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);
    ASSERT_NON_BLOCK(status == CY_SCB_I2C_SUCCESS, status);
    Cy_SysLib_DelayUs (10);
#endif /* LINK_TRAINING */

    return status;
} /* End of Cy_FPGAPhyLnkTraining() */


/*****************************************************************************
* Function Name: Cy_FPGAGetVersion
******************************************************************************
* Summary:
*  Function to read FPGA version
*
* Parameters:
*  \param pAppCtxt
* application layer context pointer
*
* Return:
* i2c status
*****************************************************************************/
cy_en_scb_i2c_status_t Cy_FPGAGetVersion(cy_stc_usb_app_ctxt_t *pAppCtxt)
{
    cy_en_scb_i2c_status_t status = CY_SCB_I2C_SUCCESS;
    uint8_t fpgaStatus = 0;

    status = Cy_I2C_Read(FPGASLAVE_ADDR, FPGA_MAJOR_VERSION_ADDRESS, &(pAppCtxt->fpgaVersion),
                           FPGA_I2C_ADDRESS_WIDTH, FPGA_I2C_DATA_WIDTH);
    ASSERT_NON_BLOCK(status == CY_SCB_I2C_SUCCESS, status);

    DBG_APP_INFO("FPGA version: %x\r\n",pAppCtxt->fpgaVersion);

    status = Cy_I2C_Read(FPGASLAVE_ADDR, DEVICE0_OFFSET+DEVICE_FLAG_STATUS_ADDRESS,
                          &fpgaStatus, FPGA_I2C_ADDRESS_WIDTH, FPGA_I2C_DATA_WIDTH);
    ASSERT_NON_BLOCK(CY_SCB_I2C_SUCCESS == status, status);
    DBG_APP_INFO("FPGA Status Register = 0x%x\r\n",fpgaStatus);

    return status;
} /* End of Cy_FPGAGetVersion() */


/*****************************************************************************
* Function Name: Cy_FPGAPhyTrainingStatus
******************************************************************************
* Summary:
*  Function to send PHY training status to FPGA
*
* Parameters:
*  \param phyTrainingStatus
*  PHY Training status
*
* Return:
* I2C status
*****************************************************************************/
cy_en_scb_i2c_status_t Cy_FPGAPhyTrainingStatus(uint8_t phyTrainingStatus)
{
    cy_en_scb_i2c_status_t status = CY_SCB_I2C_SUCCESS;

    status = Cy_I2C_Write(FPGASLAVE_ADDR,FPGA_PHY_LINK_CONTROL_ADDRESS,phyTrainingStatus,
                                  FPGA_I2C_ADDRESS_WIDTH,FPGA_I2C_DATA_WIDTH);
    ASSERT_NON_BLOCK(status == CY_SCB_I2C_SUCCESS, status);

    return status;
} /* End of Cy_FPGAGetVersion() */

/*******************************************************************************
* Function name: Cy_FPGAConfigPins
****************************************************************************//**
*
* Description: Function to initialize FPGA configuration pins
*
* \param pAppCtxt
* application layer context pointer
*
* \param mode
* FPGA configuration mode
*
*
* \return
* void
*
********************************************************************************/
void Cy_FPGAConfigPins(cy_stc_usb_app_ctxt_t *pAppCtxt, cy_en_fpgaConfigMode_t mode)
{
    cy_en_gpio_status_t status = CY_GPIO_SUCCESS;
    cy_stc_gpio_pin_config_t pinCfg;
    memset((void *)&pinCfg, 0, sizeof(pinCfg));

    /* Configure output GPIOs. */
    pinCfg.driveMode = CY_GPIO_DM_STRONG_IN_OFF;
    pinCfg.hsiom = HSIOM_SEL_GPIO;

    pinCfg.hsiom     = P8_4_GPIO;
    pinCfg.driveMode = CY_GPIO_DM_STRONG_IN_OFF;
    status = Cy_GPIO_Pin_Init(P8_4_PORT, P8_4_PIN, &pinCfg);
    ASSERT_NON_BLOCK(status == CY_GPIO_SUCCESS, status);

    pinCfg.hsiom     = P8_5_GPIO;
    pinCfg.driveMode = CY_GPIO_DM_STRONG_IN_OFF;
    status = Cy_GPIO_Pin_Init(P8_5_PORT, P8_5_PIN, &pinCfg);
    ASSERT_NON_BLOCK(status == CY_GPIO_SUCCESS, status);

    status = Cy_GPIO_Pin_Init(T180_INIT_RESET_PORT, T180_INIT_RESET_PIN, &pinCfg);
    ASSERT_NON_BLOCK(status == CY_GPIO_SUCCESS, status);

    Cy_GPIO_Clr(T180_INIT_RESET_PORT, T180_INIT_RESET_PIN);

    status = Cy_GPIO_Pin_Init(T180_FPGA_SSN_PORT, T180_FPGA_SSN_PIN, &pinCfg);
    ASSERT_NON_BLOCK(status == CY_GPIO_SUCCESS, status);

    if(mode == ACTIVE_SERIAL_MODE)
    {
        /*FPGA's SSL_N should be HIGH for Active Serial*/
        Cy_GPIO_Set(T180_FPGA_SSN_PORT, T180_FPGA_SSN_PIN);
    }
    else
    {
        Cy_GPIO_Clr(T180_FPGA_SSN_PORT, T180_FPGA_SSN_PIN);
    }

    status = Cy_GPIO_Pin_Init(T180_PROGRAM_N_PORT, T120_PROGRAM_N_PIN, &pinCfg);
    ASSERT_NON_BLOCK(status == CY_GPIO_SUCCESS, status);

    /* PROGRAM# is connected to CSI pin of FPGA. CSI pin should be always HIGH */
    Cy_GPIO_Set(T180_PROGRAM_N_PORT, T120_PROGRAM_N_PIN);


#if CONFIG_CDONE_AS_INPUT
    /* Configure input GPIO. */
    pinCfg.driveMode = CY_GPIO_DM_HIGHZ;
    pinCfg.hsiom = HSIOM_SEL_GPIO;
    status = Cy_GPIO_Pin_Init(T180_CDONE_PORT, T180_CDONE_PIN, &pinCfg);
#else
    status = Cy_GPIO_Pin_Init(T180_CDONE_PORT, T180_CDONE_PIN, &pinCfg);
    Cy_GPIO_Clr(T180_CDONE_PORT, T180_CDONE_PIN);
#endif
    ASSERT_NON_BLOCK(status == CY_GPIO_SUCCESS, status);
}

/*******************************************************************************
* Function name: Cy_FPGAConfigure(cy_stc_usb_app_ctxt_t *pAppCtxt, cy_en_fpgaConfigMode_t mode)
****************************************************************************//**
*
* Description: Function to initialize initiate FPGA configuration
*
* \param pAppCtxt
* application layer context pointer
*
* \param mode
* fpga configuration mode
*
*
* \return
* void
*
********************************************************************************/
bool Cy_FPGAConfigure(cy_stc_usb_app_ctxt_t *pAppCtxt, cy_en_fpgaConfigMode_t mode)
{
    uint32_t cdoneVal = 0;
    uint32_t maxWait = 1000;

    if(mode == ACTIVE_SERIAL_MODE)
    {
        Cy_QSPI_ConfigureSMIFPins(false);

        DBG_APP_INFO("Starting Active Serial FPGA Configuration\r\n");

        Cy_GPIO_Set(T180_INIT_RESET_PORT, T180_INIT_RESET_PIN);

        Cy_SysLib_Delay(2000);

        cdoneVal = false;
        while (cdoneVal == false)
        {
            /*Check if CDONE is LOW*/
            cdoneVal = Cy_GPIO_Read(T180_CDONE_PORT, T180_CDONE_PIN);
            Cy_SysLib_Delay(1);
            maxWait--;
            if (!maxWait)
            {
                break;
            }
        }

        if (cdoneVal)
        {
            glIsFPGAConfigured = true;
            LOG_COLOR("FPGA Configuration Done \n\r");
        }
        else
        {
            /*Keep the FPGA in reset if the config fails. This is to prevent the FPGA
             *from taking control of the SPI lines which prevents FX10's access to QSPI Flash */
            Cy_GPIO_Clr(T180_INIT_RESET_PORT, T180_INIT_RESET_PIN);
            LOG_ERROR("FPGA Configuration Failed! \n\r");
        }

        /*Re-init SMIF pins. This should not affect the RISC-V boot
         *also as there is sufficient delay of 2 seconds*/
        Cy_QSPI_ConfigureSMIFPins(true);
    }
    else
    {
#if CONFIG_CDONE_AS_INPUT
        uint32_t bitFileSize = EFINIX_MAX_CONFIG_FILE_SIZE;
#else
        uint32_t bitFileSize = EFINIX_FPGA_SOC_MERGED_FILE_SIZE;
#endif

        DBG_APP_TRACE(" Bit file Size %x \n\r",bitFileSize);

        uint32_t bitFileStartAddress = 0;
        cy_en_smif_status_t status = CY_SMIF_SUCCESS;

        uint8_t addrArray[3];

        Cy_QSPI_Read(CY_APP_QSPI_METADATA_ADDRESS, (uint8_t *)&glFpgaFileMetadata,
        CY_APP_QSPI_METADATA_SIZE, glFlashMode);


        if(glFpgaFileMetadata.startSignature == CY_APP_QSPI_METADATA_SIGNATURE)
        {
            DBG_APP_TRACE("Metadata details: FPGA File Size:0x%x FPGA File Start:0x%x\r\n",
                    glFpgaFileMetadata.fpgaFileSize,
                    glFpgaFileMetadata.fpgaFileStartAddress);
            bitFileStartAddress = glFpgaFileMetadata.fpgaFileStartAddress;
        }
        else
        {
            bitFileStartAddress = 0x00;
        }

        Cy_SPI_AddressToArray(bitFileStartAddress, addrArray, CY_APP_QSPI_NUM_ADDRESS_BYTES);

        DBG_APP_INFO("Passive Serial FPGA Config: offset 0x%x\r\n",bitFileStartAddress);
        Cy_GPIO_Clr(T180_INIT_RESET_PORT, T180_INIT_RESET_PIN);


        Cy_SysLib_Delay(2);

#if CONFIG_CDONE_AS_INPUT
        cdoneVal = true;
        maxWait = 1000;
        while (cdoneVal == true)
        {
            /*Check if CDONE is LOW*/
            cdoneVal = Cy_GPIO_Read(T180_CDONE_PORT, T180_CDONE_PIN);
            Cy_SysLib_Delay(1);
            maxWait--;
            if (!maxWait)
            {
                break;
            }
        }
#else
        Cy_GPIO_Clr(T180_CDONE_PORT, T180_CDONE_PIN);
#endif

        status = Cy_SMIF_TransmitCommand(SMIF0,
                                CY_APP_QSPI_QREAD_CMD,
                                CY_SMIF_WIDTH_SINGLE,
                                addrArray,
                                CY_APP_QSPI_NUM_ADDRESS_BYTES,
                                CY_SMIF_WIDTH_QUAD,
                                glSlaveSelectMode,
                                CY_SMIF_TX_NOT_LAST_BYTE,
                                &qspiContext);
        ASSERT_NON_BLOCK(status == CY_SMIF_SUCCESS, status);

        status = Cy_SMIF_TransmitCommand(SMIF0,
                                CY_APP_QSPI_QREAD_MODE_CMD,
                                CY_SMIF_WIDTH_QUAD,
                                NULL,
                                CY_SMIF_CMD_WITHOUT_PARAM,
                                CY_SMIF_WIDTH_NA,
                                glSlaveSelectMode,
                                CY_SMIF_TX_NOT_LAST_BYTE,
                                &qspiContext);
        ASSERT_NON_BLOCK(status == CY_SMIF_SUCCESS, status);

        status = Cy_SMIF_SendDummyCycles(SMIF0, CY_APP_QSPI_QREAD_NUM_DUMMY_CYCLES_SFL);
        ASSERT_NON_BLOCK(status == CY_SMIF_SUCCESS, status);


        Cy_GPIO_Set(T180_INIT_RESET_PORT, T180_INIT_RESET_PIN);

        Cy_SysLib_Delay(6); /*Minimum time between deassertion of CRESET_N to first valid configuration data.*/

        // Passive x4 - One clock cycle shifts out 4 bits. Two clock cycles => 1 byte. For X bytes, X *2 clock cycles are required
        uint32_t cycles = MAX_DUMMY_CYCLES_COUNT;
        uint32_t remainingCycles = (pAppCtxt->glpassiveSerialMode == PASSIVE_x4)? bitFileSize*2 : bitFileSize;

        /* Extra clocks to get the FPGA into user mode */
        remainingCycles += DUMMY_CYCLE;


        while (remainingCycles > 0)
        {
            cycles = CY_USB_MIN(remainingCycles, MAX_DUMMY_CYCLES_COUNT);
            if (Cy_SMIF_GetCmdFifoStatus(SMIF0) < 3)
            {
                status = Cy_SMIF_SendDummyCycles(SMIF0, cycles);
                ASSERT_NON_BLOCK(status == CY_SMIF_SUCCESS, status);
                remainingCycles -= cycles;
            }
        }


#if CONFIG_CDONE_AS_INPUT
        cdoneVal = false;
        maxWait = 1000;
        while (cdoneVal == false)
        {
            /* Check if CDONE is LOW */
            cdoneVal = Cy_GPIO_Read(T180_CDONE_PORT, T180_CDONE_PIN);
            Cy_SysLib_Delay(1);
            maxWait--;
            if (!maxWait)
            {
                break;
            }
        }
#else
        cy_stc_gpio_pin_config_t pinCfg;
        memset((void *)&pinCfg, 0, sizeof(pinCfg));
        pinCfg.driveMode = CY_GPIO_DM_HIGHZ;
        pinCfg.hsiom = HSIOM_SEL_GPIO;

        Cy_QSPI_ConfigureSMIFPins(false);

        Cy_GPIO_Pin_Init(T180_CDONE_PORT, T180_CDONE_PIN, &pinCfg);
#endif

        maxWait = 1000;
        cdoneVal = false;
        while (cdoneVal == false)
        {
            /* Check if CDONE is LOW */
            cdoneVal = Cy_GPIO_Read(T180_CDONE_PORT, T180_CDONE_PIN);
            Cy_SysLib_Delay(1);
            maxWait--;
            if (!maxWait)
            {
                break;
            }
        }


        if (cdoneVal)
        {
            glIsFPGAConfigured = true;
            LOG_COLOR("FPGA Configuration Done \n\r");

        }
        else
        {
            LOG_ERROR("FPGA Configuration Failed \n\r");
        }

#if (!CONFIG_CDONE_AS_INPUT)
        DELAY_MILLI(3000);
        /*Re-init SMIF pins. This should not affect the RISC-V boot
         *also as there is sufficient delay of 3 seconds and SOC SPI activity was seen for <2 secs*/
        Cy_QSPI_ConfigureSMIFPins(true);
#endif
    }
    return glIsFPGAConfigured;
}

#endif /* FPGA_ENABLE */

