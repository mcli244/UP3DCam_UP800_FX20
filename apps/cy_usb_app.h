/***************************************************************************//**
* \file cy_usb_app.h
* \version 1.0
*
* Defines the interfaces used in the FX20 USB Video Class application.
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

#ifndef _CY_USB_APP_H_
#define _CY_USB_APP_H_

#include "cy_pdl.h"
#include "cy_debug.h"
#include "cy_usbhs_dw_wrapper.h"
#include "cy_usb_uvc_device.h"

#if defined(__cplusplus)
extern "C" {
#endif

/*
   Select the default USB connection speed from amongst:
   CY_USBD_USB_DEV_SS_GEN2X2, CY_USBD_USB_DEV_SS_GEN2, CY_USBD_USB_DEV_SS_GEN1X2,
   CY_USBD_USB_DEV_SS_GEN1, CY_USBD_USB_DEV_HS and CY_USBD_USB_DEV_FS.
 */
/* TODO: LAB1-6: Change USB speed to USB Gen2 (CY_USBD_USB_DEV_SS_GEN2) */
#define USB_CONN_TYPE                   (CY_USBD_USB_DEV_SS_GEN2)

/*Audio Macros*/
/* TODO: LAB4-1: Enable Audio (USB Audio Class Interface) */
#define CY_AUDIO_ENABLE						        (0)

#define STEREO_ENABLE						        (1)
#define UAC_IN_ENDPOINT                             (0x03)          /* IN endpoint used for UAC audio stream. */
#define UAC_CONTROL_INTF_NUM                        (0x02)          /* Index of UAC control interface. */
#define UAC_STREAM_INTF_NUM                         (0x03)          /* Index of UAC stream interface. */

/* Number of buffers used for PDM data transfer. */ 
#define PDM_APP_BUFFER_CNT              		    (4u)
#define CY_USB_PDM_MSG_READ_COMPLETE                (0x20)
#define CY_USB_PDM_MSG_WRITE_COMPLETE               (0x21)
#define UAC_EP_MAX_PKT_SIZE                         (192)           /* Max. packet size for audio streaming EP. */

#if CY_AUDIO_ENABLE
#define CY_AUDIO_INTERFACE_LENGTH_SS                (0x69)
#define CY_AUDIO_INTERFACE_LENGTH_HS                (0x63)
#define CY_NUM_INTERFACES_UAC                       (2)
#else
#define CY_AUDIO_INTERFACE_LENGTH_SS                (0)
#define CY_AUDIO_INTERFACE_LENGTH_HS                (0)
#define CY_NUM_INTERFACES_UAC                       (0)
#endif /*CY_AUDIO_ENABLE*/

#if STEREO_ENABLE
#define UAC_XFER_BUF_SIZE                           (UAC_EP_MAX_PKT_SIZE * 2)
#else
#define UAC_XFER_BUF_SIZE                           (UAC_EP_MAX_PKT_SIZE)
#endif /* STEREO_ENABLE */



#define RED                             "\033[0;31m"
#define CYAN                            "\033[0;36m"
#define COLOR_RESET                     "\033[0m"

#define LOG_COLOR(...)                  Cy_Debug_AddToLog(1,CYAN);\
                                        Cy_Debug_AddToLog(1,__VA_ARGS__); \
                                        Cy_Debug_AddToLog(1,COLOR_RESET);

#define LOG_ERROR(...)                  Cy_Debug_AddToLog(1,RED);\
                                        Cy_Debug_AddToLog(1,__VA_ARGS__); \
                                        Cy_Debug_AddToLog(1,COLOR_RESET);

#define LOG_CLR(CLR, ...)               Cy_Debug_AddToLog(1,CLR);\
                                        Cy_Debug_AddToLog(1,__VA_ARGS__); \
                                        Cy_Debug_AddToLog(1,COLOR_RESET);


#define LOG_TRACE()                     LOG_COLOR("-->[%s]:%d\r\n",__func__,__LINE__);

#define DELAY_MICRO(us)                 Cy_SysLib_DelayUs(us)
#define DELAY_MILLI(ms)                 Cy_SysLib_Delay(ms)

#define PHY_TRAINING_PATTERN_BYTE       (0x39)
#define LINK_TRAINING_PATTERN_BYTE      (0xAA55AA55)

#define FPS_DEFAULT                     (FPS_65)

#define SET_BIT(byte, mask)                (byte) |= (mask)
#define CLR_BIT(byte, mask)                (byte) &= ~(mask)
#define CHK_BIT(byte, mask)                (byte) & (mask)


#if !LVDS_LB_EN

/* Choose video source */
#define VIDEO_SOURCE
#define SOURCE_COLORBAR                 (1)

#define LINK_TRAINING                   (1)

#define LINK_READY_CTL_PORT             (0)
#define LINK_READY_CTL_PIN              (cy_en_lvds_phy_gpio_index_t)(16+6)

#endif /*LVDS_LB_EN*/

#if (LVDS_LB_EN && FPGA_ENABLE)
#error LOG_COLOR(RED, "INVALID: LVDS_LB_EN WITH FPGA_ENABLE");
#endif /* LVDS_LB_EN && FPGA_ENABLE */

#if (LVDS_LB_EN && FPGA_ADDS_HEADER)
#error LOG_COLOR(RED, "INVALID: LVDS_LB_EN WITH FPGA_ADDS_HEADER");
#endif /* LVDS_LB_EN && FPGA_ENABLE */





#define ASSERT(condition, value)        Cy_CheckStatus(__func__, __LINE__, condition, value, true);
#define ASSERT_NON_BLOCK(condition, value) Cy_CheckStatus(__func__, __LINE__, condition, value, false);
#define ASSERT_AND_HANDLE(condition, value, failureHandler) Cy_Cy_CheckStatusAndHandleFailure(__func__, __LINE__, condition, value, false, Cy_FailHandler);

/* Loopback program color bands*/
#define BAND1_COLOR_YUYV                0x1ac8bfc8    // Blue
#define BAND2_COLOR_YUYV                0x4aca55ca    // Green
#define BAND3_COLOR_YUYV                0xf3969f96    // Pink
#define BAND4_COLOR_YUYV                0xff4c544c    // Red
#define BAND5_COLOR_YUYV                0x80ff80ff    // White
#define BAND6_COLOR_YUYV                0x94ff00ff    // Yellow
#define BAND7_COLOR_YUYV                0x9e40d340    // Violet
#define BAND8_COLOR_YUYV                0x80008000    // Black

#define COLORBAR_BAND_COUNT_4K          60            // 16 color bands per line
#define COLORBAR_BAND_COUNT_1080P       60            // 8 color bands per line
#define COLORBAR_BAND_COUNT_720P        40            // 8 color bands per line
#define COLORBAR_BAND_COUNT_480P        20            // 8 color bands per line
#define LOOPBACK_MEM_BUF_SIZE           0xF0C0

/* P4.0 is used for VBus detect functionality. */
#define VBUS_DETECT_GPIO_PORT           (P4_0_PORT)
#define VBUS_DETECT_GPIO_PIN            (P4_0_PIN)
#define VBUS_DETECT_GPIO_INTR           (ioss_interrupts_gpio_dpslp_4_IRQn)
#define VBUS_DETECT_STATE               (0u)

#define LVCMOS_GPIF_CTRLBUS_BITMAP      (0x0000038F)
#define LVCMOS_GPIF_CTRLBUS_BITMAP_WL   (0x000C008F)

typedef struct cy_stc_usb_app_ctxt_ cy_stc_usb_app_ctxt_t;

/* USBD layer return code shared between USBD layer and Application layer. */
typedef enum cy_en_usb_app_ret_code_
{
    CY_USB_APP_STATUS_SUCCESS=0,
    CY_USB_APP_STATUS_FAILURE,
}cy_en_usb_app_ret_code_t;

/*
 * USB application data structure which is bridge between USB system and device
 * functionality.
 * It maintains some usb system information which comes from USBD and it also
 * maintains info about functionality.
 */
struct cy_stc_usb_app_ctxt_
{
    uint8_t firstInitDone;
    cy_en_usb_device_state_t devState;
    cy_en_usb_device_state_t prevDevState;
    cy_en_usb_speed_t devSpeed;
    uint8_t devAddr;
    uint8_t activeCfgNum;
    cy_en_usb_enum_method_t enumMethod;
    uint8_t prevAltSetting;
    cy_en_usb_speed_t desiredSpeed;

    cy_stc_app_endp_dma_set_t endpInDma[CY_USB_MAX_ENDP_NUMBER];
    cy_stc_app_endp_dma_set_t endpOutDma[CY_USB_MAX_ENDP_NUMBER];
    DMAC_Type *pCpuDmacBase;
    DW_Type *pCpuDw0Base;
    DW_Type *pCpuDw1Base;

    cy_stc_hbdma_mgr_context_t *pHbDmaMgrCtxt;
    cy_stc_usb_usbd_ctxt_t *pUsbdCtxt;
    cy_stc_hbdma_channel_t *hbBulkInChannel;

    cy_stc_hbdma_channel_t *HDebugCmdInChannel;
    cy_stc_hbdma_channel_t *HDebugCmdOutChannel;
    cy_stc_hbdma_channel_t *HFpgaUpgradeInChannel;
    cy_stc_hbdma_channel_t *HFpgaUpgradeOutChannel;
    cy_stc_hbdma_channel_t *HStreamInChannel;
    cy_stc_hbdma_channel_t *HStreamOutChannel;
    uint8_t debugCmdInEpNum; 
    uint8_t debugCmdOutEpNum; 
    uint8_t fpgaUpgradeInEpNum;
    uint8_t fpgaUpgradeOutEpNum;
    uint8_t streamInEpNum;
    uint8_t streamOutEpNum;

    /* UVC specific fields. */
    uint8_t uvcInEpNum;                         /** Index of UVC streaming endpoint. */
    uint8_t uvcPendingBufCnt;                   /** Number of data buffers which are pending to be streamed. */
    bool uvcFlowCtrlFlag;                       /** Flag indicating that UVC channel is in flow control. */

    /* Global Task handles */
    TaskHandle_t uvcDevicetaskHandle;           /** UVC application task. */
    QueueHandle_t uvcMsgQueue;                  /** Message queue used to send messages to the UVC task. */

    bool isLpmEnabled;                          /** Whether LPM transitions are enabled. */
    uint32_t lpmEnableTime;                     /** Timestamp at which LPM should be re-enabled. */

    bool usbConnectDone;
    bool vbusChangeIntr;                        /** VBus change interrupt received flag. */
    bool vbusPresent;                           /** VBus presence indicator flag. */
    bool usbConnected;                          /** Whether USB connection is enabled. */
    TimerHandle_t vbusDebounceTimer;            /** VBus change debounce timer handle. */
    uint32_t *pUsbEvtLogBuf;
    TimerHandle_t evtLogTimer;                  /** Timer to print eventLog. */
#if CY_AUDIO_ENABLE
    /* UAC interface specific fields. */
    cy_stc_hbdma_channel_t *pPDMToUsbChn;       /** PDM to USB DMA channel handle. */
    uint8_t *pPDMRxBuffer[PDM_APP_BUFFER_CNT];  /** Pointer of buffers to read PDM data into. */
    uint16_t pdmRxDataLen[PDM_APP_BUFFER_CNT];  /** Amount of data in each PDM RX buffer. */
    uint8_t  pdmRxBufIndex;                     /** Index of current PDM read buffer. */
    uint8_t  nxtAudioTxBufIndex;                /** Index of next audio buffer to be sent on USB EP. */
    uint8_t  pdmRxFreeBufCount;                 /** Number of free PDM RX buffers. */
    bool     pdmInXferPending;                  /** Whether a write has been queued on IN EP. */
    uint8_t  pdmPendingDmaFlag;                 /** Flag indicating whether DMA transfer is pending on
                                                    each PDM RX channel. */
    TaskHandle_t  uacAppTaskHandle;             /** Handle to the UAC application task. */
    QueueHandle_t uacMsgQueue;                  /** Handle to UAC application message queue. */
    TimerHandle_t pdmActivateTimer;             /** Handle of timer used to activate PDM channels. */
#endif /* CY_AUDIO_ENABLE */
    TimerHandle_t fpsTimer;
    uint8_t fpgaVersion;
    uint8_t glpassiveSerialMode;
    uint8_t *qspiWriteBuffer;
    uint8_t *qspiReadBuffer;

    uint32_t glfps;
    uint32_t glDmaBufCnt;
    uint32_t glDmaBufCnt_prv;
    uint32_t curFrameSize;
    volatile uint32_t glProd;
    volatile uint32_t glCons;
    uint32_t glProdCount;
    uint32_t glConsCount;
    uint32_t glFrameSizeTransferred;
    uint32_t glFrameSize;
    volatile uint8_t glPrintFlag;
    volatile uint32_t glFrameCount;
    volatile uint32_t glPartialBufSize;
};

typedef struct
{
    uint8_t *pBuffer;
    uint8_t start;
    uint8_t end;
    uint8_t dataMode;
    uint8_t dataSrc;
    uint8_t ctrlByte;
    uint16_t repeatCount;
    uint32_t dataL;
    uint32_t dataH;
    uint32_t ctrlBusVal;
    uint32_t lbPgmCount;
} cy_stc_lvds_loopback_config_t;

typedef struct
{
    uint32_t dataWord0;
    uint32_t dataWord1;
    uint32_t dataWord2;
    uint32_t dataWord3;
} cy_stc_lvds_loopback_mem_t;

typedef enum cy_en_streamControl_t
{
    STOP,
    START
}cy_en_streamControl_t;

extern cy_stc_hbdma_channel_t lvdsLbPgmChannel;
extern uint8_t glPhyLinkTrainControl;


/*****************************************************************************
* Function Name: Cy_UVC_AppGpifIntr
******************************************************************************
* Summary:
* GPIF error handler
*
* Parameters:
* \param pApp
* application layer context pointer
*
* Return:
* void
*****************************************************************************/
void Cy_UVC_AppGpifIntr(void *pApp);

/*****************************************************************************
* Function Name: Cy_LVDS_InitLbPgm
******************************************************************************
* Summary:
* Function to initialize Link Loopback
*
* \param buffStat
* HBDMA buffer status
*
* \param lbPgmConfig
* loopback config
*
* \return
* None
*
 *******************************************************************************/
void Cy_LVDS_InitLbPgm(cy_stc_hbdma_buff_status_t *buffStat, cy_stc_lvds_loopback_config_t *lbPgmConfig);

/*****************************************************************************
* Function Name: Cy_HbDma_LoopbackCb
******************************************************************************
* Summary:
* HBDMA callback function to commit data to loopback channel
*
* \param handle
* HBDMA channel handle
*
* \param cy_en_hbdma_cb_type_t
* HBDMA channel type
*
* \param pbufStat
* fHBDMA buffer status
*
* \param userCtx
* user context
*
* \return
* None
*
 *******************************************************************************/
void Cy_HbDma_LoopbackCb(cy_stc_hbdma_channel_t *handle, cy_en_hbdma_cb_type_t type, cy_stc_hbdma_buff_status_t *pbufStat, void *userCtx);

/*****************************************************************************************
* Function Name: Cy_USB_AppInit
*****************************************************************************************
* Summary:
* This function Initializes application related data structures, register callback
* creates task for device function.
*
* \param pAppCtxt
* application layer context pointer.
*
* \param pUsbdCtxt
* USBD layer Context pointer
*
* \param pCpuDmacBase
* DMAC base address
*
* \param pCpuDw0Base
* DataWire 0 base address
*
* \param pCpuDw1Base
* DataWire 1 base address
*
* \param pHbDmaMgrCtxt
* HBDMA Manager Context
*
* \return
* None
*
 ************************************************************************************ */
void Cy_USB_AppInit(cy_stc_usb_app_ctxt_t *pAppCtxt, cy_stc_usb_usbd_ctxt_t *pUsbdCtxt, DMAC_Type *pCpuDmacBase, DW_Type *pCpuDw0Base, DW_Type *pCpuDw1Base, cy_stc_hbdma_mgr_context_t *pHbDmaMgrCtxt);

/*****************************************************************************
* Function Name: Cy_USB_AppRegisterCallback
******************************************************************************
* Summary:
*  This function will register all calback with USBD layer.
*
* \param pAppCtxt
* application layer context pointer.
*
* \return
* None
*
*******************************************************************************/
void Cy_USB_AppRegisterCallback(cy_stc_usb_app_ctxt_t *pAppCtxt);

/****************************************************************************
* Function Name: Cy_USB_AppSetCfgCallback
******************************************************************************
* Summary:
* Callback function will be invoked by USBD when set configuration is received
*
* \param pUserCtxt
* application layer context pointer.
*
* \param pUsbdCtxt
* USBD layer context pointer.
*
* \param pMsg
* USB Message
*
* \return
* None
*
 *******************************************************************************/
void Cy_USB_AppSetCfgCallback(void *pUserCtxt, cy_stc_usb_usbd_ctxt_t *pUsbdCtxt, cy_stc_usb_cal_msg_t *pMsg);

/****************************************************************************
* Function Name: Cy_USB_AppBusResetCallback
******************************************************************************
* Summary:
* Callback function will be invoked by USBD when bus detects RESET
*
* \param pAppCtxt
* application layer context pointer.
*
* \param pUsbdCtxt
* USBD layer context pointer
*
* \param pMsg
* USB Message
*
* \return
* None
*
 *******************************************************************************/
void Cy_USB_AppBusResetCallback(void *pAppCtxt, cy_stc_usb_usbd_ctxt_t *pUsbdCtxt, cy_stc_usb_cal_msg_t *pMsg);

/****************************************************************************
* Function Name: Cy_USB_AppBusResetDoneCallback
******************************************************************************
* Summary:
* Callback function will be invoked by USBD when RESET is completed
*
* \param pAppCtxt
* application layer context pointer.
*
* \param pUsbdCtxt
* USBD layer context pointer
*
* \param pMsg
* USB Message
*
* \return
* None
*
 *******************************************************************************/
void Cy_USB_AppBusResetDoneCallback(void *pAppCtxt, cy_stc_usb_usbd_ctxt_t *pUsbdCtxt, cy_stc_usb_cal_msg_t *pMsg);

/****************************************************************************
* Function Name: Cy_USB_AppBusSpeedCallback
******************************************************************************
* Summary:
* Callback function will be invoked by USBD when speed is identified or
* speed change is detected
*
* \param pAppCtxt
* application layer context pointer.
*
* \param pUsbdCtxt
* USBD context
*
* \param pMsg
* USB Message
*
* \return
* None
*
 *******************************************************************************/
void Cy_USB_AppBusSpeedCallback(void *pAppCtxt, cy_stc_usb_usbd_ctxt_t *pUsbdCtxt, cy_stc_usb_cal_msg_t *pMsg);

/****************************************************************************
* Function Name: Cy_USB_AppSetupCallback
******************************************************************************
* Summary:
* Callback function will be invoked by USBD when SETUP packet is received
*
* \param pAppCtxt
* application layer context pointer.
*
* \param pUsbdCtxt
* USBD context
*
* \param pMsg
* USB Message
*
* \return
* None
*
 *******************************************************************************/
void Cy_USB_AppSetupCallback(void *pAppCtxt, cy_stc_usb_usbd_ctxt_t *pUsbdCtxt, cy_stc_usb_cal_msg_t *pMsg);

/*******************************************************************************
* Function name: Cy_USB_AppSuspendCallback
****************************************************************************//**
*
* Callback function will be invoked by USBD when Suspend signal/message is detected
*
* \param pAppCtxt
* application layer context pointer.
*
* \param pUsbdCtxt
* USBD context
*
* \param pMsg
* USB Message
*
* \return
* None
*
********************************************************************************/
void Cy_USB_AppSuspendCallback(void *pAppCtxt, cy_stc_usb_usbd_ctxt_t *pUsbdCtxt, cy_stc_usb_cal_msg_t *pMsg);

/*******************************************************************************
* Function name: Cy_USB_AppResumeCallback
****************************************************************************//**
*
* Callback function will be invoked by USBD when Resume signal/message is detected
*
* \param pAppCtxt
* application layer context pointer.
*
* \param pUsbdCtxt
* USBD context
*
* \param pMsg
* USB Message
*
* \return
* None
*
********************************************************************************/
void Cy_USB_AppResumeCallback (void *pAppCtxt, cy_stc_usb_usbd_ctxt_t *pUsbdCtxt, cy_stc_usb_cal_msg_t *pMsg);

/****************************************************************************
* Function Name: Cy_USB_AppSetIntfCallback
******************************************************************************
* Summary:
* Callback function will be invoked by USBD when SET Interface is called
*
* \param pAppCtxt
* application layer context pointer.
*
* \param pUsbdCtxt
* USBD context
*
* \param pMsg
* USB Message
*
* \return
* None
*
 *******************************************************************************/
void Cy_USB_AppSetIntfCallback(void *pAppCtxt, cy_stc_usb_usbd_ctxt_t *pUsbdCtxt, cy_stc_usb_cal_msg_t *pMsg);


/*******************************************************************************
* Function name: Cy_USB_AppL1SleepCallback
****************************************************************************//**
*
* This Function will be called by USBD layer when L1 Sleep message comes.
*
* \param pAppCtxt
* application layer context pointer.
*
* \param pUsbdCtxt
* USBD context
*
* \param pMsg
* USB Message
*
* \return
* None
*
********************************************************************************/
void Cy_USB_AppL1SleepCallback(void *pAppCtxt, cy_stc_usb_usbd_ctxt_t *pUsbdCtxt, cy_stc_usb_cal_msg_t *pMsg);

/*******************************************************************************
* Function name: Cy_USB_AppL1ResumeCallback
****************************************************************************//**
*
* This Function will be called by USBD layer when L1 Resume message comes.
*
* \param pAppCtxt
* application layer context pointer.
*
* \param pUsbdCtxt
* USBD context
*
* \param pMsg
* USB Message
*
* \return
* None
*
********************************************************************************/
void Cy_USB_AppL1ResumeCallback(void *pAppCtxt, cy_stc_usb_usbd_ctxt_t *pUsbdCtxt, cy_stc_usb_cal_msg_t *pMsg);

/*******************************************************************************
* Function name: Cy_USB_AppZlpCallback
****************************************************************************//**
*
* This Function will be called by USBD layer when ZLP message comes
*
* \param pUsbApp
* application layer context pointer.
*
* \param pUsbdCtxt
* USBD context
*
* \param pMsg
* USB Message
*
* \return
* None
*
********************************************************************************/
void Cy_USB_AppZlpCallback(void *pUsbApp, cy_stc_usb_usbd_ctxt_t *pUsbdCtxt, cy_stc_usb_cal_msg_t *pMsg);

/*******************************************************************************
* Function name: Cy_USB_AppSlpCallback
****************************************************************************//**
*
* This Function will be called by USBD layer when SLP message comes.
*
* \param pUsbApp
* application layer context pointer.
*
* \param pUsbdCtxt
* USBD context
*
* \param pMsg
* USB Message
*
* \return
* None
*
********************************************************************************/
void Cy_USB_AppSlpCallback(void *pUsbApp, cy_stc_usb_usbd_ctxt_t *pUsbdCtxt, cy_stc_usb_cal_msg_t *pMsg);

/*******************************************************************************
* Function name: Cy_USB_AppSetFeatureCallback
****************************************************************************//**
*
* This Function will be called by USBD layer when SET Feature message comes.
*
* \param pUsbApp
* application layer context pointer.
*
* \param pUsbdCtxt
* USBD context
*
* \param pMsg
* USB Message
*
* \return
* None
*
********************************************************************************/
void Cy_USB_AppSetFeatureCallback(void *pUsbApp, cy_stc_usb_usbd_ctxt_t *pUsbdCtxt, cy_stc_usb_cal_msg_t *pMsg);

/*******************************************************************************
* Function name: Cy_USB_AppClearFeatureCallback
****************************************************************************//**
*
* This Function will be called by USBD layer when Clear Feature message comes.
*
* \param pUsbApp
* application layer context pointer.
*
* \param pUsbdCtxt
* USBD context
*
* \param pMsg
* USB Message
*
* \return
* None
*
********************************************************************************/
void Cy_USB_AppClearFeatureCallback(void *pUsbApp, cy_stc_usb_usbd_ctxt_t *pUsbdCtxt, cy_stc_usb_cal_msg_t *pMsg);

/*******************************************************************************
* Function name: CyApp_RegisterUsbDescriptors
****************************************************************************//**
*
* This function register USB descriptor with USBD layer
*
* \param pAppCtxt
* application layer context pointer.
*
* \param usbSpeed
* USBD speed
*
* \return
* None
*
********************************************************************************/
void CyApp_RegisterUsbDescriptors(cy_stc_usb_app_ctxt_t *pAppCtxt, cy_en_usb_speed_t usbSpeed);

/*******************************************************************************
* Function name: Cy_USB_AppQueueWrite
****************************************************************************//**
*
* Queue USBHS Write on the USB endpoint
*
* \param pAppCtxt
* application layer context pointer.
*
* \param endpNumber
* Endpoint number
*
* \param pBuffer
* Data Buffer Pointer
*
* \param dataSize
* DataSize to send on USB bus
*
* \return
* None
*
********************************************************************************/
void Cy_USB_AppQueueWrite(cy_stc_usb_app_ctxt_t *pAppCtxt, uint8_t endpNumber, uint8_t *pBuffer, uint16_t dataSize);

/*******************************************************************************
* Function name: Cy_USB_AppQueueRead
****************************************************************************//**
*
* Function to queue read operation on an OUT endpoint.
*
* \param pAppCtxt
* application layer context pointer.
*
* \param endpNumber
* USB endpoint number
*
* \param pBuffer
* data buffer pointer
*
* \param dataSize
* data size
*
* \return
* None
*
********************************************************************************/
void Cy_USB_AppQueueRead (cy_stc_usb_app_ctxt_t *pAppCtxt, uint8_t endpNumber, uint8_t *pBuffer, uint16_t dataSize);

/*******************************************************************************
* Function name: Cy_USB_AppReadShortPacket
****************************************************************************//**
*
* Function to modify an ongoing DMA read operation to take care of a short packet.
*
* \param pAppCtxt
* application layer context pointer.
*
* \param endpNumber
* USB endpoint number
*
* \param pktSize
* data packet size
*
*
* \return
* Total size of data in the DMA buffer including data which was already read by the channel
*
********************************************************************************/
uint16_t Cy_USB_AppReadShortPacket(cy_stc_usb_app_ctxt_t *pAppCtxt, uint8_t endpNumber, uint16_t pktSize);

/*******************************************************************************
* Function name: Cy_USB_AppInitDmaIntr
****************************************************************************//**
*
* Function to register an ISR for the DMA channel associated with an endpoint
*
* \param endpNumber
* USB endpoint number
*
* \param endpDirection
* Endpoint direction
*
* \param userIsr
*  ISR function pointer. Can be NULL if interrupt is to be disabled.
*
* \return
* None
*
********************************************************************************/
void Cy_USB_AppInitDmaIntr(uint32_t endpNumber, cy_en_usb_endp_dir_t endpDirection, cy_israddress userIsr);

/*******************************************************************************
* Function name: Cy_USB_AppClearDmaInterrupt
****************************************************************************//**
*
* Clear DMA Interrupt
*
* \param pAppCtxt
* application layer context pointer.
*
* \param endpNumber
* Endpoint number
*
* \param endpDirection
* Endpoint direction
*
* \return
* None
*
********************************************************************************/
void Cy_USB_AppClearDmaInterrupt(cy_stc_usb_app_ctxt_t *pAppCtxt, uint32_t endpNumber, cy_en_usb_endp_dir_t endpDirection);

/*****************************************************************************
* Function Name: Cy_UVC_AppHandleSendCompletion
******************************************************************************
* Summary:
* Function that handles DMA transfer completion on the USB-HS BULK-IN
* endpoint. This is equivalent to the receipt of a cosnume event in the USB-SS use
* case.
*
* \param pAppCtxt
* application layer context pointer.
*
* \return
* None
*
 *******************************************************************************/
void Cy_UVC_AppHandleSendCompletion(cy_stc_usb_app_ctxt_t *pUsbApp);

/*****************************************************************************
 * Function Name: Cy_UVC_DataWire_ISR
 *****************************************************************************
 *
 * Handler for interrupts from the DataWire channel used to receive UVC  data
 *
 * Parameters:
 *  None
 *
 * Return:
 *  void
 ****************************************************************************/
void Cy_UVC_DataWire_ISR(void);

/*****************************************************************************
 * Function Name: Cy_USB_SSConnectionEnable
 *****************************************************************************
 * Summary
 *  PSVP specific USB connect function.
 *
 * Parameters:
 *  \param pAppCtxt
 *  Pointer to application context structure.
 *
 * Return:
 *  void
 ****************************************************************************/
bool Cy_USB_SSConnectionEnable(cy_stc_usb_app_ctxt_t *pAppCtxt);

/*****************************************************************************
 * Function Name: Cy_USB_SSConnectionDisable
 *****************************************************************************
 * Summary
 *  PSVP specific USB disconnect function.
 *
 * Parameters:
 *  \param pAppCtxt
 *  Pointer to application context structure.
 *
 * Return:
 *  void
 ****************************************************************************/
void Cy_USB_SSConnectionDisable(cy_stc_usb_app_ctxt_t *pAppCtxt);

/*****************************************************************************
 * Function Name: Cy_LVDS_LVCMOS_Init
 *****************************************************************************
 * Summary
 *  Initialize the LVDS interface. Currently, only the SIP #0 is being initialized
 *  and configured to allow transfers into the HBW SRAM through DMA.
 *
 * Parameters:
 *  None
 *
 * Return:
 *  void
 ****************************************************************************/
void Cy_LVDS_LVCMOS_Init(void);

/*****************************************************************************
 * Function Name: Cy_Update_LvdsLinkClock
 *****************************************************************************
 * Summary
 *  This function updates the clock which the LVCMOS link layer is using while
 *  operating in link loopback mode. If the active USB connection is USB-HS,
 *  the clock needs to be slowed down so that there is no overflow happening
 *  on the interface.
 *
 * Parameters:
 *  isHs: Whether active USB connection is USB-HS.
 *
 * Return:
 *  void
 ****************************************************************************/
void Cy_Update_LvdsLinkClock(bool isHs);

/****************************************************************************
* Function Name: Cy_USB_AppConfigureEndp
******************************************************************************
* Summary:
*  Configure all endpoints used by application (except EP0)
*
* \param pUsbdCtxt
* USBD layer context pointer
*
* \param pEndpDscr
* Endpoint descriptor pointer
*
* \return
* None
*
 *******************************************************************************/
void Cy_USB_AppConfigureEndp(cy_stc_usb_usbd_ctxt_t *pUsbdCtxt, uint8_t *pEndpDscr);

/*****************************************************************************
 * Function Name: Cy_USB_AppSetupEndpDmaParamsSs
 ******************************************************************************
 * Summary:
 *  Perform high bandwidth DMA initialization associated with a USB endpoint.
 *
 * Parameters:
 *  \param pUsbApp
 *  Pointer to application context structure.
 *
 *  \param pEndpDscr
 * Endpoint descriptor
 *
 * Return:
 *  void
 *****************************************************************************/
void Cy_USB_AppSetupEndpDmaParams(cy_stc_usb_app_ctxt_t *pUsbApp, uint8_t *pEndpDscr);


/*******************************************************************************
* Function name: Cy_CheckStatus
****************************************************************************//**
*
* Description: Function that handles prints error log
*
* \param function
* Pointer to function
*
* \param line
* Line number where error is seen
*
* \param condition
*  condition of failure
*
* \param value
*  error code
*
* \param isBlocking
*  blocking function
*
* \return
* None
*
********************************************************************************/
void Cy_CheckStatus(const char *function, uint32_t line, uint8_t condition, uint32_t value, uint8_t isBlocking);

/*******************************************************************************
* Function name: Cy_USB_FailHandler
****************************************************************************//**
*
* Description: Error Handler
*
*
* \return
* None
*
********************************************************************************/
void Cy_FailHandler(void);

/*******************************************************************************
* Function name: Cy_CheckStatusHandleFailure
****************************************************************************//**
*
* Description: Function that handles prints error log
*
* \param function
* Pointer to function
*
* \param line
* LineNumber where error is seen
*
* \param condition
* Line number where error is seen
*
* \param value
*  error code
*
* \param isBlocking
*  blocking function
*
* \param failureHandler
*  failure handler function
*
* \return
* None
*
********************************************************************************/
void Cy_CheckStatusAndHandleFailure(const char *function, uint32_t line, uint8_t condition, uint32_t value, uint8_t isBlocking, void (*failureHandler)());


/*****************************************************************************
 * Function Name: Cy_PDM_AppMxPdmInit(void)
 *****************************************************************************
 * Summary
 *  Initialize the PDM module as required for the USB audio class interface.
 *
 * Parameters:
 *  None
 *
 * Return:
 *  void
 ****************************************************************************/
void Cy_PDM_AppMxPdmInit(void);

/*****************************************************************************
 * Function Name: Cy_PDM_AppMxPdmDeinit(void)
 *****************************************************************************
 * Summary
 *  Disable the PDM receive functionality when the audio stream is stopped.
 *
 * Parameters:
 *  None
 *
 * Return:
 *  void
 ****************************************************************************/
void Cy_PDM_AppMxPdmDeinit(void);

/*****************************************************************************
 * Function Name: Cy_UAC_AppInitDmaIntr
 ******************************************************************************
 * Summary:
 *  Enable or disable the interrupt handlers for the DataWire channels reading
 *  data out from the PDM receive FIFOs.
 *
 * Parameters:
 *  \param enable
 * Whether the interrupts are to be enabled or disabled.
 *
 * Return:
 *  void
 *****************************************************************************/
void Cy_UAC_AppInitDmaIntr(bool enable);

/*****************************************************************************
 * Function Name: Cy_PDM_InEpDma_ISR(void)
 ******************************************************************************
 * Summary:
 *  Interrupt service routine for completion of data transfer on USB 2.x
 *  IN endpoint used for audio streaming.
 *
 * Parameters:
 *  void
 *
 * Return:
 *  void
 *****************************************************************************/
void Cy_PDM_InEpDma_ISR(void);


/*****************************************************************************
 * Function Name: Cy_UAC_AppInit
 ******************************************************************************
 * Summary:
 *  Perform all UAC specific application initialization.
 *
 * Parameters:
 *  \param pAppCtxt
 * Handle to the application context data structure.
 *
 * Return:
 *  void
 *****************************************************************************/
void Cy_UAC_AppInit(cy_stc_usb_app_ctxt_t *pAppCtxt);
/*****************************************************************************
 * Function Name: Cy_PDM_AppQueueRead
 ******************************************************************************
 * Summary:
 * Initiate DataWire transfer to read data from PDM receive FIFO(s) to RAM
 * buffers allocated as part of DMA channels.
 *
 * Parameters:
 *  \param pAppCtxt
 * Pointer to application context structure.
 *
 *  \param dataLength
 * Length of data (in bytes) to read from each RX FIFO.
 *
 * Return:
 *  void
 *****************************************************************************/
void Cy_PDM_AppQueueRead(cy_stc_usb_app_ctxt_t *pAppCtxt, uint32_t dataLength);
/*****************************************************************************
 * Function Name: Cy_UAC_AppSetIntfHandler
 ******************************************************************************
 * Summary:
 *  Set Interface request handler for the UAC audio streaming interface.
 *
 * Parameters:
 *  \param pAppCtxt
 * Pointer to the application context structure.
 *
 *  \param altSetting
 * Selected alternate setting for the audio streaming interface.
 *
 * Return:
 *  void
 *****************************************************************************/
void Cy_UAC_AppSetIntfHandler(cy_stc_usb_app_ctxt_t *pAppCtxt, uint8_t altSetting);

/*****************************************************************************
* Function Name: Cy_USB_AppPrintUsbEventLog(cy_stc_usb_app_ctxt_t *pAppCtxt,
                                            cy_stc_usbss_cal_ctxt_t *pSSCal)
******************************************************************************
* Summary:
*  Function to print out the USB event log buffer content.
*
* Parameters:
*  \param pAppCtxt
*  Pointer to application context data structure.
*  \param pSSCal
*  Pointer to SSCAL context data structure.
*
* Return:
*  void
*****************************************************************************/


#if defined(__cplusplus)
}
#endif

#endif /* _CY_USB_APP_H_ */

/* End of File */

