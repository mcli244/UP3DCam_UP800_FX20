/***************************************************************************//**
* \file cy_usb_fpga.h
* \version 1.0
*
* Defines the FPGA registers and unctions used in the FX20 USB Video Class application.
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

#ifndef CY_USB_FPGA_H_
#define CY_USB_FPGA_H_

#include "cy_usb_app.h"
#include "cy_usb_uvc_device.h"


/* When header is to be added by firmware, FPGA sends 32 bytes less per DMA buffer to leave space for the header. */
#if FPGA_ADDS_HEADER
#define GET_DMA_BUFFER_SIZE_FOR_FPGA(size)      (size)
#else
#define GET_DMA_BUFFER_SIZE_FOR_FPGA(size)      (size - CY_USB_UVC_MAX_HEADER)
#endif

/* GPIO port pins*/
#define TI180_CRESET_GPIO                       (P4_3_GPIO)
#define TI180_CRESET_GPIO_PORT                  (P4_3_PORT)
#define TI180_CRESET_GPIO_PIN                   (P4_3_PIN)

#define T180_CDONE_PIN                          (P4_4_PIN)
#define T180_CDONE_PORT                         (P4_4_PORT)

#define T180_INIT_RESET_PORT                    (P4_3_PORT)
#define T180_INIT_RESET_PIN                     (P4_3_PIN)

#define T180_PROGRAM_N_PORT                     (P6_4_PORT)
#define T120_PROGRAM_N_PIN                      (P6_4_PIN)

#define T180_FPGA_SSN_PORT                      (P6_3_PORT)
#define T180_FPGA_SSN_PIN                       (P6_3_PIN)

#define FPGA_CONFIG_MODE                        (PASSIVE_SERIAL_MODE)

#if (FPGA_CONFIG_MODE == PASSIVE_SERIAL_MODE)
/*
 * CDONE is an I/O pin for the FPGA. It can be configured as a output and pulled low to delay FPGA's User Mode entry.
 * This approach can be used if the FPGA also has a softcore SoC implementation and the SoC has to boot from SPI Flash.
 * This will create a scenario where there will be two SPI masters trying to access the same SPI Flash.
 * After sending the FPGA bin file, FX10 will keep CDONE low to hold FPGA in config mode.
 * Then FX10 will release control of the SPI pins (High-Z) and make CDONE also High-Z to allow FPGA to enter user mode and proceed to SoC boot.
 *
 * Choose CONFIG_CDONE_AS_INPUT=0 for supporting FPGA implementations with SoC (CIS_ISP).
 * Choose CONFIG_CDONE_AS_INPUT=1 for only FPGA bin files.
*/
#define EFINIX_FPGA_SOC_MERGED_FILE_SIZE          (3756522)
#define CONFIG_CDONE_AS_INPUT                     (1)
#else
#define CONFIG_CDONE_AS_INPUT                     (1)
#endif


extern bool glIsFPGAConfigured;

/* FPGA Configuration mode selection*/
typedef enum cy_en_fpgaConfigMode_t
{
    ACTIVE_SERIAL_MODE,
    PASSIVE_SERIAL_MODE
}cy_en_fpgaConfigMode_t;

/* FPGA register set */
typedef enum cy_en_fpgaRegMap_t
{
    /*Common Register Info*/
    FPGA_MAJOR_VERSION_ADDRESS             = 0x00,
    FPGA_MINOR_VERSION_ADDRESS             = 0x00,

    FPGA_UVC_U3V_SELECTION_ADDRESS         = 0x01,
    FPGA_UVC_ENABLE                        = 1,
    FPGA_U3V_ENABLE                        = 0,

    FPGA_UVC_HEADER_CTRL_ADDRESS           = 0x02,
    FPGA_UVC_HEADER_INMD                   = 2,
    FPGA_UVC_HEADER_ENABLE                 = 1,
    FPGA_UVC_HEADER_DISABLE                = 0, // FX10 will add UVC Header

    FPGA_LVDS_PHY_TRAINING_ADDRESS         = 0x03,
    FPGA_LVDS_PHY_TRAINING_DATA            = 0x39,

    FPGA_LVDS_LINK_TRAINING_BLK_P0_ADDRESS = 0x04,
    FPGA_LVDS_LINK_TRAINING_BLK_P1_ADDRESS = 0x05,
    FPGA_LVDS_LINK_TRAINING_BLK_P2_ADDRESS = 0x06,
    FPGA_LVDS_LINK_TRAINING_BLK_P3_ADDRESS = 0x07,

    FPGA_ACTIVE_DIVICE_MASK_ADDRESS        = 0x08,
    FPGA_LOW_PWR_MODE_ADDRESS              = 0x09,

    FPGA_PHY_LINK_CONTROL_ADDRESS          = 0x0A,
    FPGA_TRAINING_DISABLE                  = 0x00,
    FPGA_PHY_CONTROL                       = 0x01, // PHY Training is required
    FPGA_LINK_CONTROL                      = 0x02, //  Link Training is required

    P0_TRAINING_DONE                       = 0X40, // Port 0 training is completed
    P1_TRAINING_DONE                       = 0X80, // Port 1 training is completed

    FPGA_EXT_CONTROLLER_STATUS_ADDRESS     = 0X0B,
    DMA_READY_STATUS                       = 0x01, // DMA Ready flag status
    DDR_CONFIG_STATUS                      = 0x02, // DDR configuration status
    DDR_BUSY_STATUS                        = 0x04, // DDR Controller busy status
    DDR_CMD_QUEUE_FULL_STATUS              = 0x08, // Command queue full status
    DATPATH_IDLE_STATUS                    = 0x10, // Datapath is idle or not


    /*Device related Info*/
    DEVICE0_OFFSET                         = 0x20,
    DEVICE1_OFFSET                         = 0x3C,
    DEVICE2_OFFSET                         = 0x58,
    DEVICE3_OFFSET                         = 0x74,
    DEVICE4_OFFSET                         = 0x90,
    DEVICE5_OFFSET                         = 0xAC,
    DEVICE6_OFFSET                         = 0xC8,
    DEVICE7_OFFSET                         = 0xE4,

    FPGA_DEVICE_STREAM_ENABLE_ADDRESS      = 0x00,
    CAMERA_APP_DISABLE                     = 0x00,
    DMA_CH_RESET                           = 0x01,
    CAMERA_APP_ENABLE                      = 0x02,
    APP_STOP_NOTIFICATION                  = 0x04,

    FPGA_DEVICE_STREAM_MODE_ADDRESS        = 0x01,
    NO_CONVERSION                          = 0,
    INTERLEAVED_MODE                       = 0x01,
    STILL_CAPTURE                          = 0x02,
    MONO_8_CONVERSION                      = 0x04,
    YUV422_420_CONVERSION                  = 0x08,

    DEVICE_IMAGE_HEIGHT_LSB_ADDRESS        = 0x02,
    DEVICE_IMAGE_HEIGHT_MSB_ADDRESS        = 0x03,
    DEVICE_IMAGE_WIDTH_LSB_ADDRESS         = 0x04,
    DEVICE_IMAGE_WIDTH_MSB_ADDRESS         = 0x05,

    DEVICE_FPS_ADDRESS                     = 0x06,

    DEVICE_PIXEL_WIDTH_ADDRESS             = 0x07,
    _8_BIT_PIXEL                           = 8,
    _12BIT_PIXEL                           = 12,
    _16BIT_PIXEL                           = 16,
    _24BIT_PIXEL                           = 24,
    _36BIT_PIXEL                           = 36,

    DEVICE_SOURCE_TYPE_ADDRESS             = 0x08,
    INTERNAL_COLORBAR                      = 0x00,
    HDMI_SOURCE                            = 0x01,
    MIPI_SOURCE                            = 0x02,

    DEVICE_FLAG_STATUS_ADDRESS             = 0x09,
    SLAVE_FIFO_ALMOST_EMPTY                = 0x01, // Slave FIFO almost empty status
    INTER_MED_FIFO_EMPTY                   = 0x02, // Intermediate FIFO empty status
    INTER_MED_FIFO_FULL                    = 0x04, // Intermediate FIFO full status
    DDR_FULL_FRAME_WRITE_COMPLETE          = 0x10, // DDR write status (Full frame write complete)
    DDR_FULL_FRAME_READ_COMPLETE           = 0x20, // DDR write status (Full frame read complete)

    DEVICE_MIPI_STATUS_ADDRESS             = 0x0A,

    DEVICE_HDMI_SOURCE_INFO_ADDRESS        = 0x0B,
    HDMI_DISCONECT                         = 0x00, // Source connection status
    THIN_MIPI                              = 0x00,
    HDMI_CONNECT                           = 0x01, // Source connection status
    HDMI_DUAL_CH                           = 0x02, // 0 for single channel and 1 for dual channel
    SONY_CIS                               = 0x10, // Enable CIS ISP IP (Valid for only MIPI source)
    SONY_MIPI                              = 0x20, // Enable Crop Algorithm (Valid for only MIPI source)

    DEVICE_U3V_STREAM_MODE_ADDRESS         = 0x0C,
    DEVICE_U3V_CHUNK_MODE_ADDRESS          = 0x0D,
    DEVICE_U3V_TRIGGER_MODE_ADDRESS        = 0x0E,
    DEVICE_ACTIVE_TREAD_INFO_ADDRESS       = 0x0F,
    DEVICE_THREAD1_INFO_ADDRESS            = 0x10,
    DEVICE_THREAD2_INFO_ADDRESS            = 0x11,
    DEVICE_THREAD1_SOCKET_INFO_ADDRESS     = 0x12,
    DEVICE_THREAD2_SOCKET_INFO_ADDRESS     = 0x13,

    DEVICE_FLAG_INFO_ADDRESS               = 0x14,
    FX10_READY_TO_REC_DATA                 = 0x08,
    NEW_UVC_PACKET_START                   = 0x02,
    NEW_FRAME_START                        = 0x01,

    DEVICE_COUNTER_CRC_INFO_ADDRESS        = 0x15,
    DEVICE_BUFFER_SIZE_LSB_ADDRESS         = 0x16,
    DEVICE_BUFFER_SIZE_MSB_ADDRESS         = 0x17,

} cy_en_fpgaRegMap_t;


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
uint32_t Cy_UVC_SendResolution (uint16_t width, uint16_t height, uint16_t fps, uint8_t device_offset);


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
cy_en_scb_i2c_status_t Cy_UVC_StreamStartStop(uint8_t device_offset, uint8_t IsStreamStart);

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
uint32_t Cy_UVC_SetVideoResolution (uint8_t format_index, uint8_t resolution_index, uint8_t device_offset, uint8_t devSpeed);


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
cy_en_scb_i2c_status_t Cy_ConfigFpgaRegister (void);

/*****************************************************************************
* Function Name: Cy_FPGAPhyLnkTraining(void)
******************************************************************************
*
*  I2C wRites to FPGA to set up Phy & Link trianing patterns
*
* Parameters:
*
*
* Return:
*  0 for read success, error code for unsuccess.
*****************************************************************************/
cy_en_scb_i2c_status_t Cy_FPGAPhyLnkTraining (void);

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
cy_en_scb_i2c_status_t Cy_FPGAGetVersion(cy_stc_usb_app_ctxt_t *pAppCtxt);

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
cy_en_scb_i2c_status_t Cy_FPGAPhyTrainingStatus(uint8_t phyTrainingStatus);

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
void Cy_FPGAConfigPins(cy_stc_usb_app_ctxt_t *pAppCtxt, cy_en_fpgaConfigMode_t mode);

/*******************************************************************************
* Function name: Cy_FPGAConfigure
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
bool Cy_FPGAConfigure(cy_stc_usb_app_ctxt_t *pAppCtxt, cy_en_fpgaConfigMode_t mode);


cy_en_scb_i2c_status_t Cy_FPGAConfigDMABuffSize(uint32_t dmaBufferSize);



#endif /* CY_USB_FPGA_H_ */
