/***************************************************************************//**
* \file cy_usb_app.c
* \version 1.0
*
* Implements the USB data handling part of the USB Video Class application.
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

#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"
#include "cy_pdl.h"
#include "cy_device.h"
#include "cy_usb_common.h"
#include "cy_usbhs_cal_drv.h"
#include "cy_usbss_cal_drv.h"
#include "cy_hbdma.h"
#include "cy_hbdma_mgr.h"
#include "cy_usb_usbd.h"
#include "cy_usbhs_dw_wrapper.h"
#include "cy_usb_uvc_device.h"
#include "cy_usb_app.h"
#include "cy_debug.h"
#include "cy_lvds.h"
#include "cy_usb_i2c.h"
#include "cy_usb_qspi.h"
#include "cy_usb_fpga.h"

/* Buffer counter for different resolution */
uint16_t cy_uvc_commitLength = 0, cy_uvc_buffer_counter = 1;

/* Default Frame Index is  1080P  as 1st index */
// uint16_t cy_uvc_currentFrameIndex = CY_USB_UVC_SS_1080P_FRAME_INDEX;
// uint16_t cy_usb_full_buffer_no = CY_USB_FULL_BUFFER_NO_1920_1080;
// uint16_t cy_usb_no_bytes_last_buffer = CY_USB_NO_BYTE_LAST_BUFFER_1920_1080;
// uint16_t cy_usb_colorbar_size = COLORBAR_BAND_COUNT_1080P;
uint16_t cy_uvc_currentFrameIndex = CY_USB_UVC_SS_480P_FRAME_INDEX;
uint16_t cy_usb_full_buffer_no = CY_USB_FULL_BUFFER_NO_SS_640_480;
uint16_t cy_usb_no_bytes_last_buffer = CY_USB_NO_BYTE_LAST_BUFFER_SS_640_480;
uint16_t cy_usb_colorbar_size = COLORBAR_BAND_COUNT_480P;

bool glIsFPGARegConfigured = false;
static volatile bool cy_uvc_IsApplnActive = false;

#if LVDS_LB_EN
volatile uint32_t lvdsConsCount = 0;
volatile bool lvdsLpbkBlocked = false;
cy_stc_hbdma_channel_t lvdsLbPgmChannel;
#endif /* LVDS_LB_EN */

#if FPGA_ENABLE
extern bool glIsLVDSPhyTrainingDone;
extern bool glIsLVDSLink0TrainingDone;
extern bool glIsLVDSLink1TrainingDone;
extern cy_stc_hbdma_buf_mgr_t HBW_BufMgr;
#endif

#include <ctype.h>
#include <stdio.h>
#include <string.h>

void hexdump(const char *prefix ,const void *data, size_t size) {
    const unsigned char *p = (const unsigned char *)data;
    char line[512]; 
    size_t i, j;

    for (i = 0; i < size; i += 16) {
        char *ptr = line;
		if(prefix)	
			ptr += sprintf(ptr, "%s ", prefix);
		ptr += sprintf(ptr, "%08x  ", i);
        for (j = 0; j < 16; j++) {
            if (i + j < size)
                ptr += sprintf(ptr, "%02x ", p[i + j]);
            else
                ptr += sprintf(ptr, "   ");
            if (j == 7)
                ptr += sprintf(ptr, " ");
        }

        ptr += sprintf(ptr, " |");
        for (j = 0; j < 16 && i + j < size; j++) {
            unsigned char c = p[i + j];
            *ptr++ = isprint(c) ? c : '.';
        }
        *ptr++ = '|';
		*ptr++ = '\r';
        *ptr++ = '\n';
        *ptr = '\0';

		DBG_APP_INFO("%s", line);
    }
}

/*****************************************************************************
* Function Name: Cy_UVC_AppStart
******************************************************************************
* Summary:
* Start the data stream channel/s
*
* Parameters:
* \param pAppCtxt
* application layer context pointer
*
* \param format_index
* Video format index
*
* \param frame_index
* Video resolution index
*
* \param DeviceIndex
* device number (fpga implementation specific)
*
* Return:
* 0 for read success, error code for unsuccess
*****************************************************************************/
static cy_en_hbdma_mgr_status_t Cy_UVC_AppStart(cy_stc_usb_app_ctxt_t *pAppCtxt,uint32_t format_index, uint32_t frame_index, uint16_t DeviceIndex)
{
    cy_en_hbdma_mgr_status_t mgrStatus = CY_HBDMA_MGR_SUCCESS;
    DBG_APP_INFO("AppStart format_index:%d frame_index:%d DeviceIndex:%d\r\n", format_index, frame_index, DeviceIndex);

    if (DEVICE0_OFFSET == DeviceIndex)
    {
        mgrStatus = Cy_HBDma_Channel_Enable(pAppCtxt->hbBulkInChannel, 0);
        ASSERT_NON_BLOCK(mgrStatus == CY_HBDMA_MGR_SUCCESS, mgrStatus);

        pAppCtxt->glfps                  = 0;
        pAppCtxt->glDmaBufCnt            = 0;
        pAppCtxt->glDmaBufCnt_prv        = 0;
        pAppCtxt->glFrameSizeTransferred = 0;
        pAppCtxt->glFrameSize            = 0;
    }

#if FPGA_ENABLE
    if (Cy_UVC_SetVideoResolution(format_index, frame_index, DeviceIndex, pAppCtxt->devSpeed) != 0)
    {
        DBG_APP_ERR("Error Sending Resolution\r\n");
    }
    if (!cy_uvc_IsApplnActive)
    {
        Cy_LVDS_GpifSMSwitch(LVDSSS_LVDS, 0, 255, 0, 0, 12, 2 );
        DBG_APP_TRACE("Cy_LVDS_GpifSMSwitch line %d\r\n", __LINE__);
    }

    /* TODO: LAB2-3: Uncomment the below line to notify the FPGA to start sending the video stream. */
#if 1
    Cy_UVC_StreamStartStop(DeviceIndex, START);
#endif

#endif /* FPGA_ENABLE */

    cy_uvc_IsApplnActive = true;
    return mgrStatus;
}

/*****************************************************************************
* Function Name: Cy_UVC_AppStop
******************************************************************************
* Summary:
* Stop the data stream channels
*
* Parameters:
* \param pAppCtxt
* application layer context pointer
*
* \param pUsbdCtxt
* USBD layer context pointer
*
* \param wIndex
* USB streaming endpoint number
*
* Return:
* void
*****************************************************************************/
static void Cy_UVC_AppStop(cy_stc_usb_app_ctxt_t *pAppCtxt, cy_stc_usb_usbd_ctxt_t *pUsbdCtxt, uint16_t wIndex)
{
    cy_en_hbdma_mgr_status_t status = CY_HBDMA_MGR_SUCCESS;
    uint32_t epNumber = ((uint32_t)wIndex & 0x7FUL);
    uint8_t index = 0;
    cy_stc_hbdma_sock_t sckStat;

    DBG_APP_INFO("App Stop: Ep=0x%x\r\n",epNumber);

    if((cy_uvc_IsApplnActive == true) && (pAppCtxt->hbBulkInChannel != NULL))
    {
        /* Wait for DMA sockets to stall */
        for(index = 0; index < pAppCtxt->hbBulkInChannel->prodSckCount; index++)
        {
            do {
                Cy_HBDma_GetSocketStatus(pAppCtxt->pHbDmaMgrCtxt->pDrvContext, pAppCtxt->hbBulkInChannel->prodSckId[index], &sckStat);
            } while(((_FLD2VAL(LVDSSS_LVDS_ADAPTER_DMA_SCK_STATUS_STATE,sckStat.status)) != 0x1));

            DBG_APP_INFO("DMA Socket %x is stalled\r\n", pAppCtxt->hbBulkInChannel->prodSckId[index]);
        }
    }

#if FPGA_ENABLE
    uint16_t DeviceIndex = 0x00;
    if(UVC_STREAM_ENDPOINT == epNumber)
        DeviceIndex = DEVICE0_OFFSET;

    Cy_UVC_StreamStartStop(DeviceIndex, STOP);
#endif /* FPGA_ENABLE */

    if (UVC_STREAM_ENDPOINT == epNumber)
    {
        /* Reset the DMA channel through which data is received from the LVDS side. */
        status = Cy_HBDma_Channel_Reset(pAppCtxt->hbBulkInChannel);
        ASSERT_NON_BLOCK(CY_HBDMA_MGR_SUCCESS == status,status);

        cy_uvc_IsApplnActive             = false;
        pAppCtxt->uvcPendingBufCnt       = 0;
        pAppCtxt->glfps                  = 0;
        pAppCtxt->glDmaBufCnt            = 0;
        pAppCtxt->glDmaBufCnt_prv        = 0;
        pAppCtxt->glFrameSizeTransferred = 0;
        pAppCtxt->glFrameSize            = 0;
        DBG_APP_INFO("UVC DMA Reset and Variable CLeared\r\n");
    }
    /* On USB 2.0 connection, reset the DataWire channel used to send data to the EPM. */
    if (pAppCtxt->devSpeed <= CY_USBD_USB_DEV_HS)
    {
        Cy_USBHS_App_ResetEpDma(&(pAppCtxt->endpInDma[epNumber]));
    }

    /* Flush and reset the endpoint and clear the STALL bit. */
    Cy_USBD_FlushEndp(pUsbdCtxt, epNumber, CY_USB_ENDP_DIR_IN);
    Cy_USBD_ResetEndp(pUsbdCtxt, epNumber, CY_USB_ENDP_DIR_IN, false);
    Cy_USB_USBD_EndpSetClearStall(pUsbdCtxt, epNumber, CY_USB_ENDP_DIR_IN, false);
}

/* UVC Probe Control Settings for a USB 3.0 connection. */
/* 3840*2160 @60 fps */
USB3_DESC_ATTRIBUTES uint8_t cy_uvc_probectrl_4K[CY_USB_UVC_MAX_PROBE_SETTING];
uint8_t cy_uvc_probectrl_4K_[]= {
    /* TODO: LAB1-3: Uncomment the below code to add probe control structure for added resolution */
#if 1
    0x00, 0x00,                                 /* bmHint : no hint */
    0x01,                                       /* Video format index: 1 */
    CY_USB_UVC_SS_4K_FRAME_INDEX,               /* Video frame index: 2 */
    CY_USB_DWORD_GET_BYTE0(FPS_65_NS),
    CY_USB_DWORD_GET_BYTE1(FPS_65_NS),
    CY_USB_DWORD_GET_BYTE2(FPS_65_NS),
    CY_USB_DWORD_GET_BYTE3(FPS_65_NS),          /* Desired frame interval in the unit of 100ns: 60 fps */
    0x00, 0x00,                                 /* Key frame rate in key frame/video frame units */
    0x00, 0x00,                                 /* PFrame rate in PFrame / key frame units */
    0x00, 0x00,                                 /* Compression quality control */
    0x00, 0x00,                                 /* Window size for average bit rate*/
    0x00, 0x00,                                 /* Internal video streaming i/f latency in ms */

    /* Max video frame size in bytes: 3840*2160*2 */
    CY_USB_DWORD_GET_BYTE0(CY_UVC_4K_FRAME_SIZE),
    CY_USB_DWORD_GET_BYTE1(CY_UVC_4K_FRAME_SIZE),
    CY_USB_DWORD_GET_BYTE2(CY_UVC_4K_FRAME_SIZE),
    CY_USB_DWORD_GET_BYTE3(CY_UVC_4K_FRAME_SIZE),

    /* No. of bytes device sends in a single payload. */
#if (FPGA_ADDS_HEADER)
    /* When FPGA adds the UVC header, a single header is provided for the entire frame. */
    CY_USB_DWORD_GET_BYTE0(CY_USB_FULL_FRAME_SIZE_4K),
    CY_USB_DWORD_GET_BYTE1(CY_USB_FULL_FRAME_SIZE_4K),
    CY_USB_DWORD_GET_BYTE2(CY_USB_FULL_FRAME_SIZE_4K),
    CY_USB_DWORD_GET_BYTE3(CY_USB_FULL_FRAME_SIZE_4K),
#else
    /* When firmware adds the UVC header, a 32 byte header is added in each DMA buffer. */
    CY_USB_DWORD_GET_BYTE0(CY_USB_UVC_STREAM_BUF_SIZE),
    CY_USB_DWORD_GET_BYTE1(CY_USB_UVC_STREAM_BUF_SIZE),
    CY_USB_DWORD_GET_BYTE2(CY_USB_UVC_STREAM_BUF_SIZE),
    CY_USB_DWORD_GET_BYTE3(CY_USB_UVC_STREAM_BUF_SIZE),
#endif /* FPGA_ADDS_HEADER */

    0x00, 0x60, 0xE3, 0x16,                     /* Device Clock */
    0x00, 0x00, 0x00, 0x00                      /* Framing and format information. */
#endif
};

/* 1920*1080 @30 fps */
USB3_DESC_ATTRIBUTES uint8_t cy_uvc_probectrl_1080p[CY_USB_UVC_MAX_PROBE_SETTING];
uint8_t cy_uvc_probectrl_1080p_[]= {
    0x00, 0x00,                                 /* bmHint : no hint */
    0x01,                                       /* Video format index: 1 */
    CY_USB_UVC_SS_1080P_FRAME_INDEX,            /* Video frame index: 1 */
    CY_USB_DWORD_GET_BYTE0(FPS_65_NS),
    CY_USB_DWORD_GET_BYTE1(FPS_65_NS),
    CY_USB_DWORD_GET_BYTE2(FPS_65_NS),
    CY_USB_DWORD_GET_BYTE3(FPS_65_NS),          /* Desired frame interval in the unit of 100ns: 60 fps */
    0x00, 0x00,                                 /* Key frame rate in key frame/video frame units */
    0x00, 0x00,                                 /* PFrame rate in PFrame / key frame units */
    0x00, 0x00,                                 /* Compression quality control */
    0x00, 0x00,                                 /* Window size for average bit rate*/
    0x00, 0x00,                                 /* Internal video streaming i/f latency in ms */

    /* Maximum video frame size in bytes: 1920*1080*2 */
    CY_USB_DWORD_GET_BYTE0(CY_UVC_1080P_FRAME_SIZE),
    CY_USB_DWORD_GET_BYTE1(CY_UVC_1080P_FRAME_SIZE),
    CY_USB_DWORD_GET_BYTE2(CY_UVC_1080P_FRAME_SIZE),
    CY_USB_DWORD_GET_BYTE3(CY_UVC_1080P_FRAME_SIZE),

    /* No. of bytes device sends in a single payload. */
#if (FPGA_ADDS_HEADER)
    /* When FPGA adds the UVC header, a single header is provided for the entire frame. */
    CY_USB_DWORD_GET_BYTE0(CY_USB_FULL_FRAME_SIZE_1080P),
    CY_USB_DWORD_GET_BYTE1(CY_USB_FULL_FRAME_SIZE_1080P),
    CY_USB_DWORD_GET_BYTE2(CY_USB_FULL_FRAME_SIZE_1080P),
    CY_USB_DWORD_GET_BYTE3(CY_USB_FULL_FRAME_SIZE_1080P),
#else
    /* When firmware adds the UVC header, a 32 byte header is added in each DMA buffer. */
    CY_USB_DWORD_GET_BYTE0(CY_USB_UVC_STREAM_BUF_SIZE),
    CY_USB_DWORD_GET_BYTE1(CY_USB_UVC_STREAM_BUF_SIZE),
    CY_USB_DWORD_GET_BYTE2(CY_USB_UVC_STREAM_BUF_SIZE),
    CY_USB_DWORD_GET_BYTE3(CY_USB_UVC_STREAM_BUF_SIZE),
#endif /* FPGA_ADDS_HEADER */

    0x00, 0x60, 0xE3, 0x16,                     /* Device Clock */
    0x00, 0x00, 0x00, 0x00                      /* Framing and format information. */
};

/* 610*480 @120 fps */
USB3_DESC_ATTRIBUTES uint8_t cy_uvc_probectrl_480p[CY_USB_UVC_MAX_PROBE_SETTING];
uint8_t cy_uvc_probectrl_480p_[]= {
    0x00, 0x00,                                 /* bmHint : no hint */
    0x01,                                       /* Video format index: 1 */
    CY_USB_UVC_SS_480P_FRAME_INDEX,            /* Video frame index: 1 */
    CY_USB_DWORD_GET_BYTE0(FPS_120_NS),
    CY_USB_DWORD_GET_BYTE1(FPS_120_NS),
    CY_USB_DWORD_GET_BYTE2(FPS_120_NS),
    CY_USB_DWORD_GET_BYTE3(FPS_120_NS),          /* Desired frame interval in the unit of 100ns: 60 fps */
    0x00, 0x00,                                 /* Key frame rate in key frame/video frame units */
    0x00, 0x00,                                 /* PFrame rate in PFrame / key frame units */
    0x00, 0x00,                                 /* Compression quality control */
    0x00, 0x00,                                 /* Window size for average bit rate*/
    0x00, 0x00,                                 /* Internal video streaming i/f latency in ms */

    /* Maximum video frame size in bytes: 1920*1080*2 */
    CY_USB_DWORD_GET_BYTE0(CY_UVC_VGA_FRAME_SIZE),
    CY_USB_DWORD_GET_BYTE1(CY_UVC_VGA_FRAME_SIZE),
    CY_USB_DWORD_GET_BYTE2(CY_UVC_VGA_FRAME_SIZE),
    CY_USB_DWORD_GET_BYTE3(CY_UVC_VGA_FRAME_SIZE),

    /* No. of bytes device sends in a single payload. */
#if (FPGA_ADDS_HEADER)
    /* When FPGA adds the UVC header, a single header is provided for the entire frame. */
    CY_USB_DWORD_GET_BYTE0(CY_USB_FULL_FRAME_SIZE_480P),
    CY_USB_DWORD_GET_BYTE1(CY_USB_FULL_FRAME_SIZE_480P),
    CY_USB_DWORD_GET_BYTE2(CY_USB_FULL_FRAME_SIZE_480P),
    CY_USB_DWORD_GET_BYTE3(CY_USB_FULL_FRAME_SIZE_480P),
#else
    /* When firmware adds the UVC header, a 32 byte header is added in each DMA buffer. */
    CY_USB_DWORD_GET_BYTE0(CY_USB_UVC_STREAM_BUF_SIZE),
    CY_USB_DWORD_GET_BYTE1(CY_USB_UVC_STREAM_BUF_SIZE),
    CY_USB_DWORD_GET_BYTE2(CY_USB_UVC_STREAM_BUF_SIZE),
    CY_USB_DWORD_GET_BYTE3(CY_USB_UVC_STREAM_BUF_SIZE),
#endif /* FPGA_ADDS_HEADER */

    0x00, 0x60, 0xE3, 0x16,                     /* Device Clock */
    0x00, 0x00, 0x00, 0x00                      /* Framing and format information. */
};

/* USBHS: 640*480  @15 fps */
USB3_DESC_ATTRIBUTES uint8_t cy_uvc_probectrl_HS_VGA[CY_USB_UVC_MAX_PROBE_SETTING];
uint8_t cy_uvc_probectrl_HS_VGA_[] = {
    0x00, 0x00,                                 /* bmHint : no hint */
    0x01,                                       /* Use 1st Video format index */
    CY_USB_UVC_HS_VGA_FRAME_INDEX,              /* Use 1st Video frame index */
    0x2A, 0x2C, 0x0A, 0x00,                     /* Desired frame interval in the unit of 100ns: 15 fps */
    0x00, 0x00,                                 /* Key frame rate in key frame/video frame units*/
    0x00, 0x00,                                 /* PFrame rate in PFrame / key frame units */
    0x00, 0x00,                                 /* Compression quality control */
    0x00, 0x00,                                 /* Window size for average bit rate */
    0x00, 0x00,                                 /* Internal video streaming i/f latency in ms */

    CY_USB_DWORD_GET_BYTE0(CY_UVC_VGA_FRAME_SIZE),
    CY_USB_DWORD_GET_BYTE1(CY_UVC_VGA_FRAME_SIZE),
    CY_USB_DWORD_GET_BYTE2(CY_UVC_VGA_FRAME_SIZE),
    CY_USB_DWORD_GET_BYTE3(CY_UVC_VGA_FRAME_SIZE), /* Max video frame size in bytes: 640*480*2 */

    /* No. of bytes device sends in a single payload. */
#if (FPGA_ADDS_HEADER)
    /* When FPGA adds the UVC header, a single header is provided for the entire frame. */
    CY_USB_DWORD_GET_BYTE0(CY_USB_FULL_FRAME_SIZE_VGA),
    CY_USB_DWORD_GET_BYTE1(CY_USB_FULL_FRAME_SIZE_VGA),
    CY_USB_DWORD_GET_BYTE2(CY_USB_FULL_FRAME_SIZE_VGA),
    CY_USB_DWORD_GET_BYTE3(CY_USB_FULL_FRAME_SIZE_VGA),
#else
    /* When firmware adds the UVC header, a 32 byte header is added in each DMA buffer. */
    CY_USB_DWORD_GET_BYTE0(CY_USB_UVC_STREAM_BUF_SIZE_HS),
    CY_USB_DWORD_GET_BYTE1(CY_USB_UVC_STREAM_BUF_SIZE_HS),
    CY_USB_DWORD_GET_BYTE2(CY_USB_UVC_STREAM_BUF_SIZE_HS),
    CY_USB_DWORD_GET_BYTE3(CY_USB_UVC_STREAM_BUF_SIZE_HS),
#endif /* FPGA_ADDS_HEADER */

    0x00, 0x60, 0xE3, 0x16,                     /* Device Clock */
    0x00, 0x00, 0x00, 0x00                      /* Framing and format information. */
};

/* Video Probe Commit Control */
USB3_DESC_ATTRIBUTES uint8_t cy_uvc_commitctrl[CY_USB_UVC_MAX_PROBE_SETTING_ALIGNED];

/* Whether SET_CONFIG is complete or not. */
static volatile bool cy_uvc_devconfigured = false;

/* UVC Header */
USB3_DESC_ATTRIBUTES uint8_t cy_uvc_header[CY_USB_UVC_MAX_HEADER];
uint8_t cy_uvc_header_[] = {
    32,                                 /* Header Length */
    0x8C,                               /* Bit field header field */
    0x00, 0x00, 0x00, 0x00,             /* Presentation time stamp field */
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, /* Source clock reference field */
    0x00, 0x00, 0x00, 0x00, 0x00,       /* Zero padding for 32 byte align */
    0x00, 0x00, 0x00, 0x00, 0x00,       /* Zero padding for 32 byte align */
    0x00, 0x00, 0x00, 0x00, 0x00,       /* Zero padding for 32 byte align */
    0x00, 0x00, 0x00, 0x00, 0x00        /* Zero padding for 32 byte align */
};

HBDMA_BUF_ATTRIBUTES uint32_t Ep0TestBuffer[32U];
HBDMA_BUF_ATTRIBUTES uint32_t SetSelDataBuffer[8];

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
void
Cy_UVC_AppGpifIntr(void *pApp)
{
    cy_stc_usb_app_ctxt_t *pAppCtxt;
    pAppCtxt = (cy_stc_usb_app_ctxt_t*)pApp;

    /* Reset the DMA channel through which data is received from the LVDS side. */
    Cy_HBDma_Channel_Reset(pAppCtxt->hbBulkInChannel);

    /* Flush and reset the endpoint and clear the STALL bit. */
    Cy_USBD_FlushEndp(pAppCtxt->pUsbdCtxt, pAppCtxt->uvcInEpNum, CY_USB_ENDP_DIR_IN);
    Cy_USBD_ResetEndp(pAppCtxt->pUsbdCtxt, pAppCtxt->uvcInEpNum, CY_USB_ENDP_DIR_IN, false);
    Cy_USB_USBD_EndpSetClearStall(pAppCtxt->pUsbdCtxt, pAppCtxt->uvcInEpNum,CY_USB_ENDP_DIR_IN, false);
    pAppCtxt->uvcPendingBufCnt = 0;
    Cy_USBD_SendAckSetupDataStatusStage(pAppCtxt->pUsbdCtxt);

    return;
}

#if LVDS_LB_EN
void Cy_LVDS_InitLbPgm(cy_stc_hbdma_buff_status_t *buffStat, cy_stc_lvds_loopback_config_t *lbPgmConfig)
{
    cy_stc_lvds_loopback_mem_t lbPgm;
    lbPgm.dataWord0 =   ((0x00000001) |
                        (lbPgmConfig->start << 1) |
                        (lbPgmConfig->end << 2) |
                        (lbPgmConfig->dataMode << 4) |
                        (lbPgmConfig->repeatCount << 8) |
                        (lbPgmConfig->dataSrc << 20));
    lbPgm.dataWord1 =   ((lbPgmConfig->ctrlByte) |
                        (lbPgmConfig->ctrlBusVal << 12));
    lbPgm.dataWord2 = lbPgmConfig->dataL;
    lbPgm.dataWord3 = lbPgmConfig->dataH;
    lbPgmConfig->pBuffer = buffStat->pBuffer + lbPgmConfig->lbPgmCount * 16;
    memcpy(lbPgmConfig->pBuffer, &lbPgm, 16);
    lbPgmConfig->lbPgmCount += 1;
}

void Cy_LVDS_CommitColorbarData(void)
{
    uint32_t loop = 0, lineCount = 0;
    cy_stc_hbdma_buff_status_t buffStat;
    cy_stc_lvds_loopback_config_t lbPgmConfig =
    {
        .lbPgmCount = 0,
        .pBuffer = NULL,
        .start = 0,
        .end = 0,
        .dataMode = 0x00,
        .dataSrc = 0x00,
        .ctrlByte = 0x01,
        .repeatCount = 0x0001,
        .dataL = 0x00000000,
        .dataH = 0xDEADBEEF,
        .ctrlBusVal = 0x00000000
    };

    if (Cy_HBDma_Channel_GetBuffer(&lvdsLbPgmChannel, &buffStat) != CY_HBDMA_MGR_SUCCESS) {
        DBG_APP_ERR("GetLpbkBuf 1 failed\r\n");
        return;
    }

    lbPgmConfig.pBuffer = buffStat.pBuffer;

    /* Start command */
    lbPgmConfig.start = 1;
    Cy_LVDS_InitLbPgm(&buffStat, &lbPgmConfig);

    /* Few cycles of IDLE */
    lbPgmConfig.start = 0;
    for(loop = 0; loop < 10; loop++)
    {
        Cy_LVDS_InitLbPgm(&buffStat, &lbPgmConfig);
    }

    /* DATA control byte*/
    lbPgmConfig.ctrlByte = 0x80;
    for (lineCount = 0; lineCount < (480 / cy_usb_colorbar_size); lineCount++)
    {
        /* BAND1 of colorbar */
        lbPgmConfig.dataL = BAND1_COLOR_YUYV;
        lbPgmConfig.dataH = BAND1_COLOR_YUYV;
        for(loop = 0; loop < cy_usb_colorbar_size; loop++)
        {
            Cy_LVDS_InitLbPgm(&buffStat, &lbPgmConfig);
        }

        /* BAND2 of colorbar */
        lbPgmConfig.dataL = BAND2_COLOR_YUYV;
        lbPgmConfig.dataH = BAND2_COLOR_YUYV;
        for(loop = 0; loop < cy_usb_colorbar_size; loop++)
        {
            Cy_LVDS_InitLbPgm(&buffStat, &lbPgmConfig);
        }

        /* BAND3 of colorbar */
        lbPgmConfig.dataL = BAND3_COLOR_YUYV;
        lbPgmConfig.dataH = BAND3_COLOR_YUYV;
        for(loop = 0; loop < cy_usb_colorbar_size; loop++)
        {
            Cy_LVDS_InitLbPgm(&buffStat, &lbPgmConfig);
        }

        /* BAND4 of colorbar */
        lbPgmConfig.dataL = BAND4_COLOR_YUYV;
        lbPgmConfig.dataH = BAND4_COLOR_YUYV;
        for(loop = 0; loop < cy_usb_colorbar_size; loop++)
        {
            Cy_LVDS_InitLbPgm(&buffStat, &lbPgmConfig);
        }

        /* BAND5 of colorbar */
        lbPgmConfig.dataL = BAND5_COLOR_YUYV;
        lbPgmConfig.dataH = BAND5_COLOR_YUYV;
        for(loop = 0; loop < cy_usb_colorbar_size; loop++)
        {
            Cy_LVDS_InitLbPgm(&buffStat, &lbPgmConfig);
        }

        /* BAND6 of colorbar */
        lbPgmConfig.dataL = BAND6_COLOR_YUYV;
        lbPgmConfig.dataH = BAND6_COLOR_YUYV;
        for(loop = 0; loop < cy_usb_colorbar_size; loop++)
        {
            Cy_LVDS_InitLbPgm(&buffStat, &lbPgmConfig);
        }

        /* BAND7 of colorbar */
        lbPgmConfig.dataL = BAND7_COLOR_YUYV;
        lbPgmConfig.dataH = BAND7_COLOR_YUYV;
        for(loop = 0; loop < cy_usb_colorbar_size; loop++)
        {
            Cy_LVDS_InitLbPgm(&buffStat, &lbPgmConfig);
        }

        /* BAND8 of colorbar */
        lbPgmConfig.dataL = BAND8_COLOR_YUYV;
        lbPgmConfig.dataH = BAND8_COLOR_YUYV;
        for(loop = 0; loop < cy_usb_colorbar_size; loop++)
        {
            Cy_LVDS_InitLbPgm(&buffStat, &lbPgmConfig);
        }
    }

    /* End of program command */
    lbPgmConfig.end = 0x1;
    lbPgmConfig.ctrlByte = 0x01;
    lbPgmConfig.repeatCount = 0x00000000;
    Cy_LVDS_InitLbPgm(&buffStat, &lbPgmConfig);

    /* Commit the data into buffer */
    buffStat.count = 16 * (lbPgmConfig.lbPgmCount);
    Cy_HBDma_Channel_CommitBuffer(&lvdsLbPgmChannel, &buffStat);
}
#endif /*LVDS_LB_EN*/

/*****************************************************************************
* Function Name: Cy_USB_App_KeepLinkActive
******************************************************************************
* Summary:
* Function to keep USB link active
*
* Parameters:
* \param pAppCtxt
* application layer context pointer
*
* Return:
* void
*****************************************************************************/
static void Cy_USB_App_KeepLinkActive (cy_stc_usb_app_ctxt_t *pAppCtxt)
{
#if USB3_LPM_ENABLE
    if (pAppCtxt->isLpmEnabled) {
        /* Disable LPM for 100 ms after any DMA transfers have been completed. */
        DBG_APP_INFO("Disabling LPM\r\n");
        Cy_USBD_LpmDisable(pAppCtxt->pUsbdCtxt);
        pAppCtxt->isLpmEnabled  = false;
    }

    pAppCtxt->lpmEnableTime = Cy_USBD_GetTimerTick() + 100;
#endif /* USB3_LPM_ENABLE */
}

/*****************************************************************************
* Function Name: Cy_UVC_AppAddHeader
******************************************************************************
* Summary:
* UVC header addition function
*
* Parameters:
* \param buffer_p
* Buffer pointer
*
*\param frameInd
* Video fram ID
*
* Return:
* void
*****************************************************************************/
void Cy_UVC_AppAddHeader(
    uint8_t *buffer_p, /* Buffer pointer */
    uint8_t frameInd   /* EOF or normal frame indication */
)
{
    // memcpy(buffer_p, (uint8_t *)cy_uvc_header, CY_USB_UVC_MAX_HEADER);
    // buffer_p[0] = 0xA5;
    // buffer_p[1] = 0x12;
    // buffer_p[2] = 0X34;
    // buffer_p[3] = 0xA5;
    // /* Copy header to buffer */
    // memcpy(buffer_p, (uint8_t *)cy_uvc_header, CY_USB_UVC_MAX_HEADER);

    // /* Check if last packet of the frame. */
    // if (frameInd == CY_USB_UVC_HEADER_EOF)
    // {
    //     /* Modify UVC header to toggle Frame ID */
    //     cy_uvc_header[1] ^= CY_USB_UVC_HEADER_FRAME_ID;

    //     /* Indicate End of Frame in the buffer */
    //     buffer_p[1] |= CY_USB_UVC_HEADER_EOF;
    // }
} /* end of function */

/*****************************************************************************
* Function Name: Cy_USB_AppDisableEndpDma
******************************************************************************
* Summary:
* This function de-inits all active USB DMA channels as part of USB disconnect process.
*
* Parameters:
* \param pAppCtxt
* application layer context pointer
*
* Return:
* void
*****************************************************************************/
void
Cy_USB_AppDisableEndpDma (cy_stc_usb_app_ctxt_t *pAppCtxt)
{
    uint8_t i;

#if LVDS_LB_EN
    /*
     * We need to stop the loopback source channel first so that data does not accumulate on the
     * ingress thread interface after the streaming channel is reset. We want to ensure that the
     * loopback source is stopped cleanly at the end of a buffer. Since the transfer of each
     * loopback DMA buffer takes the order of 68 us, we set a flag indicating that no more data
     * should be committed and then wait for 150 us (more than 2 * 68 us). By this time, it
     * is guaranteed that the socket will reach an idle state.
     */
    pAppCtxt->uvcFlowCtrlFlag = false;

    lvdsLpbkBlocked = true;
    Cy_SysLib_DelayUs(150);

    Cy_HBDma_Channel_Reset(&lvdsLbPgmChannel);
    Cy_HBDma_Channel_Enable(&lvdsLbPgmChannel, 0);
    lvdsConsCount = 0;
#endif /* LVDS_LB_EN */

    /* On USB 2.x connections, make sure the DataWire channels are disabled and reset. */
    if (pAppCtxt->devSpeed <= CY_USBD_USB_DEV_HS) {
        for (i = 1; i < CY_USB_MAX_ENDP_NUMBER; i++) {
            if (pAppCtxt->endpInDma[i].valid) {
                /* DeInit the DMA channel and disconnect the triggers. */
                Cy_USBHS_App_DisableEpDmaSet(&(pAppCtxt->endpInDma[i]));
            }

            if (pAppCtxt->endpOutDma[i].valid) {
                /* DeInit the DMA channel and disconnect the triggers. */
                Cy_USBHS_App_DisableEpDmaSet(&(pAppCtxt->endpOutDma[i]));
            }
        }
    }

    /* Disable and destroy the High BandWidth DMA channels. */
    if (pAppCtxt->hbBulkInChannel != NULL) {
        Cy_HBDma_Channel_Disable(pAppCtxt->hbBulkInChannel);
        Cy_HBDma_Channel_Destroy(pAppCtxt->hbBulkInChannel);
        pAppCtxt->hbBulkInChannel = NULL;

        /* Flush the EPM in case of USB 3.x connection. */
        if (pAppCtxt->devSpeed >= CY_USBD_USB_DEV_SS_GEN1) {
            Cy_USBD_FlushEndp(pAppCtxt->pUsbdCtxt, pAppCtxt->uvcInEpNum, CY_USB_ENDP_DIR_IN);
        }
    }

#if CY_AUDIO_ENABLE
    if (pAppCtxt->pPDMToUsbChn != NULL) {
        Cy_HBDma_Channel_Disable(pAppCtxt->pPDMToUsbChn);
        Cy_HBDma_Channel_Destroy(pAppCtxt->pPDMToUsbChn);
        pAppCtxt->pPDMToUsbChn = NULL;

        /* Flush the EPM in case of USB 3.x connection. */
        if (pAppCtxt->devSpeed >= CY_USBD_USB_DEV_SS_GEN1) {
            Cy_USBD_FlushEndp(pAppCtxt->pUsbdCtxt, UAC_IN_ENDPOINT, CY_USB_ENDP_DIR_IN);
        }
    }
#endif /* CY_AUDIO_ENABLE */

}

/*****************************************************************************
* Function Name: Cy_UVC_AppGetCurRqtHandler
******************************************************************************
* Summary:
* This function handles the GET_CUR request addresses to the UVC video streaming interface.
*
* Parameters:
* \param pAppCtxt
* application layer context pointer
*
* \param wLength
* wLength field of control request
*
* \param wValue
* wValue field of control request
*
* Return:
* void
*****************************************************************************/
void Cy_UVC_AppGetCurRqtHandler (cy_stc_usb_app_ctxt_t *pAppCtxt)
{
    cy_en_usbd_ret_code_t retStatus = CY_USBD_STATUS_SUCCESS;

    if (pAppCtxt->devSpeed > CY_USBD_USB_DEV_HS)
    {
        switch (cy_uvc_currentFrameIndex) {
            case CY_USB_UVC_SS_1080P_FRAME_INDEX:
                retStatus = Cy_USB_USBD_SendEndp0Data(pAppCtxt->pUsbdCtxt,
                        (uint8_t *)cy_uvc_probectrl_1080p, CY_USB_UVC_MAX_PROBE_SETTING);
                break;
            
            case CY_USB_UVC_SS_480P_FRAME_INDEX:
                retStatus = Cy_USB_USBD_SendEndp0Data(pAppCtxt->pUsbdCtxt,
                        (uint8_t *)cy_uvc_probectrl_480p, CY_USB_UVC_MAX_PROBE_SETTING);
                break;

            /* TODO: LAB1-4: Uncomment below code to handle GET_CUR Requests for added resolution */
#if 1
            case CY_USB_UVC_SS_4K_FRAME_INDEX:
                retStatus = Cy_USB_USBD_SendEndp0Data(pAppCtxt->pUsbdCtxt,
                        (uint8_t *)cy_uvc_probectrl_4K, CY_USB_UVC_MAX_PROBE_SETTING);
                break;
#endif

            default:
                DBG_APP_ERR("Invalid frame index: %d\r\n", cy_uvc_currentFrameIndex);
                Cy_USB_USBD_EndpSetClearStall(pAppCtxt->pUsbdCtxt, 0x00, CY_USB_ENDP_DIR_IN, true);
                break;
        }

        if (retStatus != CY_USBD_STATUS_SUCCESS)
        {
            DBG_APP_ERR("Error SendEndp0Data\r\n");
        }
    }
    else
    {
        if (cy_uvc_currentFrameIndex == CY_USB_UVC_HS_VGA_FRAME_INDEX)
        {
            retStatus = Cy_USB_USBD_SendEndp0Data(pAppCtxt->pUsbdCtxt,
                    (uint8_t *)cy_uvc_probectrl_HS_VGA, CY_USB_UVC_MAX_PROBE_SETTING);
        }
        else
        {
            DBG_APP_ERR("Invalid frame index: %d\r\n", cy_uvc_currentFrameIndex);
            Cy_USB_USBD_EndpSetClearStall(pAppCtxt->pUsbdCtxt, 0x00, CY_USB_ENDP_DIR_IN, true);
        }

        if (retStatus != CY_USBD_STATUS_SUCCESS)
        {
            DBG_APP_ERR("Error SendEndp0Data\r\n");
        }
    }
}
/*****************************************************************************
* Function Name: Cy_UVC_AppSetCurRqtHandler
******************************************************************************
* Summary:
* This function handles the SET_CUR request addresses to the UVC video streaming interface.
*
* Parameters:
* \param pAppCtxt
* application layer context pointer
*
* \param wLength
* wLength field of control request
*
* \param wValue
* wValue field of control request
*
* Return:
* void
*****************************************************************************/
void Cy_UVC_AppSetCurRqtHandler (cy_stc_usb_app_ctxt_t *pAppCtxt, uint16_t wLength, uint16_t wValue)
{
    cy_stc_usb_usbd_ctxt_t *pUsbdCtxt = pAppCtxt->pUsbdCtxt;
    cy_en_usbd_ret_code_t retStatus;
    cy_stc_usbd_app_msg_t xMsg;
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    uint16_t loopCnt = 250u;
    cy_en_hbdma_mgr_status_t status = 0;

    DBG_APP_TRACE("UVC_SET_CUR_REQ\r\n");

    /* Read the data out commit ctrl buffer */
    retStatus = Cy_USB_USBD_RecvEndp0Data(pUsbdCtxt, (uint8_t*)cy_uvc_commitctrl, wLength);
    if (retStatus == CY_USBD_STATUS_SUCCESS)
    {
        /* Wait until receive DMA transfer has been completed. */
        while ((!Cy_USBD_IsEp0ReceiveDone(pUsbdCtxt)) && (loopCnt--)) {
            Cy_SysLib_DelayUs(10);
        }

        if (!Cy_USBD_IsEp0ReceiveDone(pUsbdCtxt)) {
            DBG_APP_ERR("SET_CUR data timed out\r\n");
            Cy_USB_USBD_RetireRecvEndp0Data(pUsbdCtxt);
            Cy_USB_USBD_EndpSetClearStall(pUsbdCtxt, 0x00, CY_USB_ENDP_DIR_IN, true);
            return;
        }

        hexdump("SET_CUR commitctrl Data:", cy_uvc_commitctrl, wLength);

        cy_uvc_currentFrameIndex = cy_uvc_commitctrl[3];
        if (wValue == CY_USB_UVC_VC_RQT_ERROR_CODE_CONTROL){
            DBG_APP_TRACE("CY_USB_UVC_VC_RQT_ERROR_CODE_CONTROL\r\n");
            // TODO: lxj reset fpga
            uint8_t state = cy_uvc_commitctrl[0];
            DBG_APP_INFO("### Warning FPGA Reset State:%x Do nothing!!\r\n", state);

            // cy_uvc_currentFrameIndex = 0xff; // invalid frame index
            cy_uvc_currentFrameIndex = 2; // invalid frame index
        }
        DBG_APP_TRACE("SET_CUR cy_uvc_currentFrameIndex:%x\r\n", cy_uvc_currentFrameIndex);

        /* Reset the Counter */
        cy_uvc_buffer_counter = 1;

        if (pAppCtxt->devSpeed > CY_USBD_USB_DEV_HS)
        {
            switch (cy_uvc_currentFrameIndex) {
                case CY_USB_UVC_SS_480P_FRAME_INDEX:
                    memcpy(&cy_uvc_probectrl_480p[2], &cy_uvc_commitctrl[2], CY_USB_UVC_PROBE_CONTROL_UPDATE_SIZE);
                    cy_usb_full_buffer_no = CY_USB_FULL_BUFFER_NO_SS_640_480;
                    cy_usb_colorbar_size = COLORBAR_BAND_COUNT_480P;
                    cy_usb_no_bytes_last_buffer = CY_USB_NO_BYTE_LAST_BUFFER_SS_640_480;
                    pAppCtxt->curFrameSize = CY_UVC_480P_FRAME_SIZE;
                    LOG_COLOR("Video Resolution SS 640 x 480 \r\n");
                    break;
                
                case CY_USB_UVC_SS_1080P_FRAME_INDEX:
                    memcpy(&cy_uvc_probectrl_1080p[2], &cy_uvc_commitctrl[2], CY_USB_UVC_PROBE_CONTROL_UPDATE_SIZE);
                    cy_usb_full_buffer_no = CY_USB_FULL_BUFFER_NO_1920_1080;
                    cy_usb_colorbar_size = COLORBAR_BAND_COUNT_1080P;
                    cy_usb_no_bytes_last_buffer = CY_USB_NO_BYTE_LAST_BUFFER_1920_1080;
                    pAppCtxt->curFrameSize = CY_UVC_1080P_FRAME_SIZE;
                    LOG_COLOR("Video Resolution 1920 x 1080 \r\n");
                    break;

                /* TODO: LAB1-5: Uncomment below code to enable selection of 4K video resolution. */
#if 1
                case CY_USB_UVC_SS_4K_FRAME_INDEX:
                    memcpy(&cy_uvc_probectrl_4K[2], &cy_uvc_commitctrl[2], CY_USB_UVC_PROBE_CONTROL_UPDATE_SIZE);
                    cy_usb_full_buffer_no = CY_USB_FULL_BUFFER_NO_3840_2160;
                    cy_usb_colorbar_size = COLORBAR_BAND_COUNT_4K;
                    cy_usb_no_bytes_last_buffer = CY_USB_NO_BYTE_LAST_BUFFER_3840_2160;
                    pAppCtxt->curFrameSize = CY_UVC_4K_FRAME_SIZE;
                    LOG_COLOR("Video Resolution 3840 x 2160 \r\n");
                    break;
#endif

                default:
                    DBG_APP_ERR("Invalid frame index: %d\r\n", cy_uvc_currentFrameIndex);
                    cy_uvc_currentFrameIndex = CY_USB_UVC_SS_480P_FRAME_INDEX;
                    cy_usb_full_buffer_no = CY_USB_FULL_BUFFER_NO_SS_640_480;
                    cy_usb_colorbar_size = COLORBAR_BAND_COUNT_480P;
                    cy_usb_no_bytes_last_buffer = CY_USB_NO_BYTE_LAST_BUFFER_SS_640_480;
                    pAppCtxt->curFrameSize = CY_UVC_480P_FRAME_SIZE;
                    break;
            }
        }
        else
        {
            if (cy_uvc_currentFrameIndex == CY_USB_UVC_HS_VGA_FRAME_INDEX)
            {
                memcpy(&cy_uvc_probectrl_HS_VGA[2], &cy_uvc_commitctrl[2], CY_USB_UVC_PROBE_CONTROL_UPDATE_SIZE);
                cy_usb_full_buffer_no = CY_USB_FULL_BUFFER_NO_640_480;
                cy_usb_colorbar_size = COLORBAR_BAND_COUNT_480P;
                cy_usb_no_bytes_last_buffer = CY_USB_NO_BYTE_LAST_BUFFER_640_480;
                pAppCtxt->curFrameSize = CY_UVC_VGA_FRAME_SIZE;
                LOG_COLOR("Video Resolution 640 x 480 \r\n");
            }
            else
            {
                DBG_APP_ERR("Invalid frame index: %d\r\n", cy_uvc_currentFrameIndex);
                cy_uvc_currentFrameIndex = CY_USB_UVC_HS_VGA_FRAME_INDEX;
            }
        }

#if INMD_EN
        Cy_LVDS_GpifClearFwTrig(LVDSSS_LVDS, 0);
#endif /* INMD_EN */

        if (pAppCtxt->devSpeed >= CY_USBD_USB_DEV_SS_GEN1) {
            /* Allow data from multiple DMA buffers to be combined into one burst. */
            Cy_USBD_SetEpBurstMode(pAppCtxt->pUsbdCtxt, pAppCtxt->uvcInEpNum, CY_USB_ENDP_DIR_IN, true);
        }

        if (wValue == CY_USB_UVC_VS_COMMIT_CONTROL)
        {
            DBG_APP_TRACE("CY_USB_UVC_VS_COMMIT_CONTROL\r\n");
            if(cy_uvc_commitctrl[0] == 0)   // stream off
            {
                xMsg.type = CY_USB_UVC_VIDEO_STREAM_STOP_EVENT;
                xMsg.data[0] = 3;
                status = xQueueSendFromISR(pAppCtxt->uvcMsgQueue, &(xMsg), &(xHigherPriorityTaskWoken));
                ASSERT_NON_BLOCK(pdTRUE == status,status);
                // Cy_USBD_SendACkSetupDataStatusStage(pUsbdCtxt);
            }
            else
            {   
                /* Reset the Counter */
                cy_uvc_buffer_counter = 1;
                // status = Cy_UVC_AppStart(pAppCtxt,cy_uvc_commitctrl[2],cy_uvc_commitctrl[3], DEVICE0_OFFSET);
                status = Cy_UVC_AppStart(pAppCtxt, 0, CY_USB_UVC_SS_4K_FRAME_INDEX, DEVICE0_OFFSET);
                if(status == CY_HBDMA_MGR_SUCCESS)
                {
                    /* Notify the task that Channel enable complete. */
                    xMsg.type = CY_USB_UVC_VIDEO_STREAMING_START;
                    xQueueSendFromISR(pAppCtxt->uvcMsgQueue, &(xMsg), &(xHigherPriorityTaskWoken));
                }
            }

            
        }
    }
    else
    {
        DBG_APP_ERR("Error RecvEndp0Data\r\n");
    }
}

/***********************************************************************************************
* Function Name: Cy_UVC_AppDeviceTaskHandler
**************************************************************************************************
* Summary:
* Application task handler
*
* Parameters:
* \param pTaskParam
* task param
*
* Return:
* void
************************************************************************************************/
void Cy_UVC_AppDeviceTaskHandler(void *pTaskParam)
{
    cy_stc_usb_app_ctxt_t *pAppCtxt = (cy_stc_usb_app_ctxt_t *)pTaskParam;
    cy_stc_usbd_app_msg_t queueMsg;
    BaseType_t xStatus;
    cy_en_usbss_lnk_power_mode_t curLinkState;
    uint32_t lpEntryTime = 0;
    uint16_t wIndex;

    vTaskDelay(250);
    /* Reset Frame Id in UVC Header */
    cy_uvc_header_[1] = CY_USB_UVC_HEADER_DEFAULT_BFH;
        /*  All UVC control structures copied from flash to the HBW SRAM buffers */
    memcpy (cy_uvc_probectrl_4K, cy_uvc_probectrl_4K_, sizeof(cy_uvc_probectrl_4K_));
    memcpy (cy_uvc_probectrl_1080p, cy_uvc_probectrl_1080p_, sizeof(cy_uvc_probectrl_1080p_));
    memcpy (cy_uvc_probectrl_480p, cy_uvc_probectrl_480p_, sizeof(cy_uvc_probectrl_480p_));
    memcpy (cy_uvc_probectrl_HS_VGA, cy_uvc_probectrl_HS_VGA_, sizeof(cy_uvc_probectrl_HS_VGA_));
    memcpy (cy_uvc_header, cy_uvc_header_, sizeof(cy_uvc_header_));

#if FPGA_ENABLE
    Cy_FPGAConfigPins(pAppCtxt,FPGA_CONFIG_MODE);
    Cy_QSPI_Start(pAppCtxt,&HBW_BufMgr);
    Cy_SPI_FlashInit(SPI_FLASH_0, true, false);;

    Cy_FPGAConfigure(pAppCtxt,FPGA_CONFIG_MODE);
    Cy_FPGAPhyLnkTraining();
    Cy_FPGAGetVersion(pAppCtxt);

    if(!glIsFPGARegConfigured)
    {
        if(0 == Cy_ConfigFpgaRegister())
        {
            glIsFPGARegConfigured = true;
            LOG_COLOR("FPGA Configured\n\r");
        }
        else
        {
            LOG_ERROR("Failed to configure FPGA via I2C \r\n");
        }
    }
#endif /* FPGA_ENABLE */

    vTaskDelay(250);

    /* Initialize the LVDS interface. */
    Cy_LVDS_LVCMOS_Init();
    vTaskDelay(500);

    /* If VBus is present, enable the USB connection. */
    pAppCtxt->vbusPresent = (Cy_GPIO_Read(VBUS_DETECT_GPIO_PORT, VBUS_DETECT_GPIO_PIN) == VBUS_DETECT_STATE);
    if (pAppCtxt->vbusPresent) {
        Cy_USB_SSConnectionEnable(pAppCtxt);
    }

    DBG_APP_INFO("UvcDeviceThreadCreated\r\n");

#if USB3_LPM_ENABLE
    if ((pAppCtxt->isLpmEnabled == false) && (pAppCtxt->lpmEnableTime != 0)) {
        Cy_USBSS_Cal_GetLinkPowerState(pAppCtxt->pUsbdCtxt->pSsCalCtxt, &curLinkState);
        if (
                (Cy_USBD_GetTimerTick() >= pAppCtxt->lpmEnableTime) &&
                (curLinkState != CY_USBSS_LPM_U3)
           ) {
            DBG_APP_INFO("LPM re-enable\r\n");
            pAppCtxt->isLpmEnabled  = true;
            pAppCtxt->lpmEnableTime = 0;
            Cy_USBD_LpmEnable(pAppCtxt->pUsbdCtxt);
        }
    }
#endif /* USB3_LPM_ENABLE */


    for (;;)
    {
        /*
         * Wait until some data is received from the queue.
         * Timeout after 100 ms.
         */

        xStatus = xQueueReceive(pAppCtxt->uvcMsgQueue, &queueMsg, 100);
        if (xStatus == pdPASS) {

        DBG_APP_TRACE("### UVC App Task: Received msg type=%d\r\n", queueMsg.type);
        switch (queueMsg.type) {
            case CY_USB_UVC_VBUS_CHANGE_INTR:
                /* Start the debounce timer. */
                xTimerStart(pAppCtxt->vbusDebounceTimer, 0);
                break;

            case CY_USB_UVC_VBUS_CHANGE_DEBOUNCED:
                /* Check whether VBus state has changed. */
                pAppCtxt->vbusPresent = (Cy_GPIO_Read(VBUS_DETECT_GPIO_PORT, VBUS_DETECT_GPIO_PIN) == VBUS_DETECT_STATE);

                if (pAppCtxt->vbusPresent) {
                    if (!pAppCtxt->usbConnected) {
                        DBG_APP_INFO("Enabling USB connection due to VBus detect\r\n");
                        Cy_USB_SSConnectionEnable(pAppCtxt);
                    }
                } else {
                    if (pAppCtxt->usbConnected) {
                        Cy_USB_AppDisableEndpDma(pAppCtxt);
                        DBG_APP_INFO("Disabling USB connection due to VBus removal\r\n");
                        Cy_USB_SSConnectionDisable(pAppCtxt);
                    }
                }
                break;

            case CY_USB_UVC_VIDEO_STREAMING_START:
#if LVDS_LB_EN
                if ((lvdsConsCount == 0) && (cy_uvc_IsApplnActive == true))
                {
                    Cy_Update_LvdsLinkClock(pAppCtxt->devSpeed == CY_USBD_USB_DEV_HS);
                    DBG_APP_INFO("Starting LVDS Link Loop back\r\n");
                    pAppCtxt->uvcFlowCtrlFlag = false;
                    Cy_HBDma_Channel_Reset(&lvdsLbPgmChannel);
                    Cy_HBDma_Channel_Enable(&lvdsLbPgmChannel, 0);
                    lvdsLpbkBlocked = false;
                    Cy_LVDS_CommitColorbarData();
                    Cy_LVDS_CommitColorbarData();
                    LVDSSS_LVDS->GPIF[1].GPIF_WAVEFORM_CTRL_STAT |= LVDSSS_LVDS_GPIF_GPIF_WAVEFORM_CTRL_STAT_CPU_LAMBDA_Msk;
                }
#endif /* LVDS_LB_EN */
                Cy_USBD_AddEvtToLog(pAppCtxt->pUsbdCtxt, CY_USB_UVC_EVT_VSTREAM_START);
                break;

            case CY_USB_UVC_DEVICE_GET_CUR_RQT:
                Cy_UVC_AppGetCurRqtHandler(pAppCtxt);
                break;

            case CY_USB_UVC_DEVICE_SET_CUR_RQT:
                Cy_UVC_AppSetCurRqtHandler(pAppCtxt, queueMsg.data[0], queueMsg.data[1]);
                Cy_USBD_AddEvtToLog(pAppCtxt->pUsbdCtxt, CY_USB_UVC_EVT_SET_CUR_REQ);
                break;

            case CY_USB_UVC_VIDEO_STREAM_STOP_EVENT:
                DBG_APP_TRACE("CY_USB_UVC_VIDEO_STREAM_STOP_EVENT\r\n");
                wIndex = (uint16_t)queueMsg.data[0];
                Cy_UVC_AppStop(pAppCtxt,pAppCtxt->pUsbdCtxt, wIndex);
                break;

            case CY_USB_PRINT_FPS:
                DBG_APP_INFO("UVC FPS: %d\n\r", queueMsg.data[0]);
                DBG_APP_TRACE("UVC Bytes Transferred: %d\n\r", queueMsg.data[1]);
            break;

            default:
                break;
        } /* end of switch() */

        curLinkState = CY_USBSS_LPM_UNKNOWN;
        if ((cy_uvc_devconfigured) && (pAppCtxt->devSpeed >= CY_USBD_USB_DEV_SS_GEN1)) {
            Cy_USBSS_Cal_GetLinkPowerState(pAppCtxt->pUsbdCtxt->pSsCalCtxt, &curLinkState);
        }

        /*
         * If the link has been in USB2-L1 or in USB3-U2 for more than 0.5 second, initiate LPM exit so that
         * transfers do not get delayed significantly.
         */
        if (
                ((curLinkState == CY_USBSS_LPM_U2) && (!(pAppCtxt->pUsbdCtxt->pSsCalCtxt->forceLPMAccept))) ||
                (
                 (pAppCtxt->devSpeed <= CY_USBD_USB_DEV_HS) &&
                 ((MXS40USBHSDEV_USBHSDEV->DEV_PWR_CS & USBHSDEV_DEV_PWR_CS_L1_SLEEP) != 0)
                )
           ) {
            if ((Cy_USBD_GetTimerTick() - lpEntryTime) > 500UL) {
                lpEntryTime = Cy_USBD_GetTimerTick();
                Cy_USBD_GetUSBLinkActive(pAppCtxt->pUsbdCtxt);
            }
        } else {
            lpEntryTime = Cy_USBD_GetTimerTick();
        }
    }
    }
}

/***********************************************************************************************
* Function Name: Cy_USB_PrintFpsCb
**************************************************************************************************
* Summary:
* This function is called once per second. The number of frames transferred since the last
* call is calculated and sent to the task thread for printing as transfer rate (frames per
* second).
*
* Parameters:
* \param xTimer
* timer handle
*
* Return:
* void
************************************************************************************************/
void
Cy_USB_PrintFpsCb(TimerHandle_t xTimer)
{
    cy_stc_usb_app_ctxt_t *pAppCtxt;

    /* Retrieve pAppCtxt */
    pAppCtxt = ( cy_stc_usb_app_ctxt_t *)pvTimerGetTimerID(xTimer);

    if (pAppCtxt->devState == CY_USB_DEVICE_STATE_CONFIGURED) {
#if FPGA_ENABLE
        if(glIsLVDSPhyTrainingDone == false)
        {
            LOG_ERROR("Phy Training Failed..Reset the board and try again \r\n");
        }

        if(glIsLVDSLink0TrainingDone == false || glIsLVDSLink1TrainingDone == false)
        {
            LOG_ERROR("Link Training Failed \r\n");
        }
#endif /*FPGA_ENABLE */

#if (!FPGA_ADDS_HEADER)
        cy_stc_usbd_app_msg_t xMsg;
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;

        if (cy_uvc_IsApplnActive == true)
        {
            xMsg.type = CY_USB_PRINT_FPS;
            xMsg.data[0] = pAppCtxt->glfps;
            xMsg.data[1] = pAppCtxt->glFrameSize;
            pAppCtxt->glfps = 0;
            xQueueSendFromISR(pAppCtxt->uvcMsgQueue, &(xMsg), &(xHigherPriorityTaskWoken));
        }
#else

        /* TODO: LAB3-3: Uncomment below code to enable FPS calculation and printing in AUTO DMA mode. */
#if 1
        uint32_t numBuffersReceived = 0;
        cy_stc_usbd_app_msg_t xMsg;
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        uint32_t dmaBufferSize = GET_DMA_BUFFER_SIZE_FOR_FPGA(CY_USB_UVC_STREAM_BUF_SIZE);

        if(CY_USBD_USB_DEV_HS == pAppCtxt->devSpeed)
        {
            dmaBufferSize = GET_DMA_BUFFER_SIZE_FOR_FPGA(CY_USB_UVC_STREAM_BUF_SIZE_HS);
        }
        if (cy_uvc_IsApplnActive == true)
        {
            /* Read the current socket count and then clear it. */
            numBuffersReceived = LVDSSS_LVDS->ADAPTER_DMA[0].SCK[0].SCK_COUNT;
            LVDSSS_LVDS->ADAPTER_DMA[0].SCK[0].SCK_COUNT = 0;

            /* Socket count represents number of buffers transferred.
             * Multiply by the buffer size and then divide by frame size to calculate the number of frames
             * transferred.
             */
            pAppCtxt->glfps = ((numBuffersReceived * dmaBufferSize) / pAppCtxt->curFrameSize);
            xMsg.type = CY_USB_PRINT_FPS;
            xMsg.data[0] = pAppCtxt->glfps;
            xMsg.data[1] = pAppCtxt->curFrameSize;
            xQueueSendFromISR(pAppCtxt->uvcMsgQueue, &(xMsg), &(xHigherPriorityTaskWoken));

            pAppCtxt->glfps = 0;
        }
#endif

#endif /* !FPGA_ADDS_HEADER */
    }
}   /* end of function() */

/*****************************************************************************
* Function Name: Cy_USB_VbusDebounceTimerCb
******************************************************************************
* Summary:
* Timer used to do debounce on VBus changed interrupt notification.
*
* \param xTimer
* Timer Handle
*
* \return
* None
*
 *******************************************************************************/
void
Cy_USB_VbusDebounceTimerCb (TimerHandle_t xTimer)
{
    cy_stc_usb_app_ctxt_t *pAppCtxt = (cy_stc_usb_app_ctxt_t *)pvTimerGetTimerID(xTimer);
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    cy_stc_usbd_app_msg_t xMsg;

    DBG_APP_INFO("VbusDebounce_CB\r\n");
    if (pAppCtxt->vbusChangeIntr) {
        /* Notify the VCOM task that VBus debounce is complete. */
        xMsg.type = CY_USB_UVC_VBUS_CHANGE_DEBOUNCED;
        xQueueSendFromISR(pAppCtxt->uvcMsgQueue, &(xMsg), &(xHigherPriorityTaskWoken));

        /* Clear and re-enable the interrupt. */
        pAppCtxt->vbusChangeIntr = false;
        Cy_GPIO_ClearInterrupt(VBUS_DETECT_GPIO_PORT, VBUS_DETECT_GPIO_PIN);
        Cy_GPIO_SetInterruptMask(VBUS_DETECT_GPIO_PORT, VBUS_DETECT_GPIO_PIN, 1);
    }
}   /* end of function  */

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
void Cy_USB_AppInit(cy_stc_usb_app_ctxt_t *pAppCtxt,
                    cy_stc_usb_usbd_ctxt_t *pUsbdCtxt, DMAC_Type *pCpuDmacBase,
                    DW_Type *pCpuDw0Base, DW_Type *pCpuDw1Base,
                    cy_stc_hbdma_mgr_context_t *pHbDmaMgrCtxt)
{
    uint32_t index;
    BaseType_t status = pdFALSE;
    cy_stc_app_endp_dma_set_t *pEndpInDma;
    cy_stc_app_endp_dma_set_t *pEndpOutDma;

    pAppCtxt->devState = CY_USB_DEVICE_STATE_DISABLE;
    pAppCtxt->prevDevState = CY_USB_DEVICE_STATE_DISABLE;
    pAppCtxt->devSpeed = CY_USBD_USB_DEV_FS;
    pAppCtxt->devAddr = 0x00;
    pAppCtxt->activeCfgNum = 0x00;
    pAppCtxt->prevAltSetting = 0x00;
    pAppCtxt->enumMethod = CY_USB_ENUM_METHOD_FAST;
    pAppCtxt->pHbDmaMgrCtxt = pHbDmaMgrCtxt;

    for (index = 0x00; index < CY_USB_MAX_ENDP_NUMBER; index++)
    {
        pEndpInDma = &(pAppCtxt->endpInDma[index]);
        memset((void *)pEndpInDma, 0, sizeof(cy_stc_app_endp_dma_set_t));

        pEndpOutDma = &(pAppCtxt->endpOutDma[index]);
        memset((void *)pEndpOutDma, 0, sizeof(cy_stc_app_endp_dma_set_t));
    }

    pAppCtxt->pCpuDmacBase = pCpuDmacBase;
    pAppCtxt->pCpuDw0Base = pCpuDw0Base;
    pAppCtxt->pCpuDw1Base = pCpuDw1Base;
    pAppCtxt->pUsbdCtxt = pUsbdCtxt;
    pAppCtxt->uvcPendingBufCnt = 0;
    pAppCtxt->uvcFlowCtrlFlag = false;

    /*
     * Callbacks registered with USBD layer. These callbacks will be called
     * based on appropriate event.
     */
    Cy_USB_AppRegisterCallback(pAppCtxt);

    if (!(pAppCtxt->firstInitDone))
    {
        pAppCtxt->vbusChangeIntr = false;
        pAppCtxt->vbusPresent    = false;
        pAppCtxt->usbConnected   = false;

        /* Create the message queue and register it with the kernel. */
        pAppCtxt->uvcMsgQueue = xQueueCreate(CY_USB_UVC_DEVICE_MSG_QUEUE_SIZE,
                CY_USB_UVC_DEVICE_MSG_SIZE);
        if (pAppCtxt->uvcMsgQueue == NULL) {
            DBG_APP_ERR("QueuecreateFail\r\n");
            return;
        }

        vQueueAddToRegistry(pAppCtxt->uvcMsgQueue, "UVCDeviceMsgQueue");

        /* Create task and check status to confirm task created properly. */
        status = xTaskCreate(Cy_UVC_AppDeviceTaskHandler, "UvcDeviceTask", 2048,
                             (void *)pAppCtxt, 5, &(pAppCtxt->uvcDevicetaskHandle));
        if (status != pdPASS)
        {
            DBG_APP_ERR("TaskcreateFail\r\n");
            return;
        }

#if CY_AUDIO_ENABLE
        Cy_UAC_AppInit(pAppCtxt);
#endif /* CY_AUDIO_ENABLE */

        pAppCtxt->vbusDebounceTimer = xTimerCreate("VbusDebounceTimer", 200, pdFALSE,
                (void *)pAppCtxt, Cy_USB_VbusDebounceTimerCb);
        if (pAppCtxt->vbusDebounceTimer == NULL) {
            DBG_APP_ERR("TimerCreateFail\r\n");
            return;
        }
        DBG_APP_TRACE("VBus debounce timer created\r\n");

        pAppCtxt->fpsTimer = xTimerCreate("fpsTimer", 1000, pdTRUE,
                                             (void *)pAppCtxt,
                                             Cy_USB_PrintFpsCb);
        if (pAppCtxt->fpsTimer == NULL) {
            DBG_APP_ERR("FPS timer Create Fail\r\n");
            return;
        } else {
            /* Start the debounce timer. */
            DBG_APP_TRACE("FPS Timer Start\r\n");
            xTimerStart(pAppCtxt->fpsTimer, 0);
        }

        pAppCtxt->firstInitDone = 0x01;
    }

    /* Zero out the EP0 test buffer. */
    memset((uint8_t *)Ep0TestBuffer, 0, sizeof(Ep0TestBuffer));

    return;
} /* end of function. */

/*****************************************************************************
* Function Name: Cy_USB_AppSetAddressCallback
******************************************************************************
* Summary:
*  This Function will be called by USBD layer when  a USB address has been assigned to the device.
*
* \param pAppCtxt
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
void
Cy_USB_AppSetAddressCallback (void *pUsbApp, cy_stc_usb_usbd_ctxt_t *pUsbdCtxt,
                       cy_stc_usb_cal_msg_t *pMsg)
{
    cy_stc_usb_app_ctxt_t *pAppCtxt = (cy_stc_usb_app_ctxt_t *)pUsbApp;

    DBG_APP_TRACE("### Set Address Callback: New Address = %d\r\n", pUsbdCtxt->devAddr);

    /* Update the state variables. */
    pAppCtxt->devState     = CY_USB_DEVICE_STATE_ADDRESS;
    pAppCtxt->prevDevState = CY_USB_DEVICE_STATE_DEFAULT;
    pAppCtxt->devAddr      = pUsbdCtxt->devAddr;
    pAppCtxt->devSpeed     = Cy_USBD_GetDeviceSpeed(pUsbdCtxt);

    /* Check the type of USB connection and register appropriate descriptors. */
    CyApp_RegisterUsbDescriptors(pAppCtxt, pAppCtxt->devSpeed);
}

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
void Cy_USB_AppRegisterCallback(cy_stc_usb_app_ctxt_t *pAppCtxt)
{
    cy_stc_usb_usbd_ctxt_t *pUsbdCtxt = pAppCtxt->pUsbdCtxt;

    Cy_USBD_RegisterCallback(pUsbdCtxt, CY_USB_USBD_CB_RESET,
                             Cy_USB_AppBusResetCallback);
    Cy_USBD_RegisterCallback(pUsbdCtxt, CY_USB_USBD_CB_RESET_DONE,
                             Cy_USB_AppBusResetDoneCallback);
    Cy_USBD_RegisterCallback(pUsbdCtxt, CY_USB_USBD_CB_BUS_SPEED,
                             Cy_USB_AppBusSpeedCallback);
    Cy_USBD_RegisterCallback(pUsbdCtxt, CY_USB_USBD_CB_SETUP,
                             Cy_USB_AppSetupCallback);
    Cy_USBD_RegisterCallback(pUsbdCtxt, CY_USB_USBD_CB_SUSPEND,
                             Cy_USB_AppSuspendCallback);
    Cy_USBD_RegisterCallback(pUsbdCtxt, CY_USB_USBD_CB_RESUME,
                             Cy_USB_AppResumeCallback);
    Cy_USBD_RegisterCallback(pUsbdCtxt, CY_USB_USBD_CB_SET_CONFIG,
                             Cy_USB_AppSetCfgCallback);
    Cy_USBD_RegisterCallback(pUsbdCtxt, CY_USB_USBD_CB_SET_INTF,
                             Cy_USB_AppSetIntfCallback);
    Cy_USBD_RegisterCallback(pUsbdCtxt, CY_USB_USBD_CB_L1_SLEEP,
                             Cy_USB_AppL1SleepCallback);
    Cy_USBD_RegisterCallback(pUsbdCtxt, CY_USB_USBD_CB_L1_RESUME,
                             Cy_USB_AppL1ResumeCallback);
    Cy_USBD_RegisterCallback(pUsbdCtxt, CY_USB_USBD_CB_ZLP,
                             Cy_USB_AppZlpCallback);
    Cy_USBD_RegisterCallback(pUsbdCtxt, CY_USB_USBD_CB_SLP,
                             Cy_USB_AppSlpCallback);
    Cy_USBD_RegisterCallback(pUsbdCtxt, CY_USB_USBD_CB_SETADDR,
                             Cy_USB_AppSetAddressCallback);
    return;
} /* end of function. */

/*****************************************************************************
* Function Name: CyUvcAppHandleProduceEvent
******************************************************************************
* Summary:
*  Function that handles a produce event indicating receipt of data through
*  the LVDS ingress socket.
*
* \param pAppCtxt
* application layer context pointer.
*
* \param pChHandle
* Pointer to DMA channel structure.
*
* \return
* None
*
 *******************************************************************************/
static void
Cy_UVC_AppHandleProduceEvent (
        cy_stc_usb_app_ctxt_t  *pUsbApp,
        cy_stc_hbdma_channel_t *pChHandle)
{
    cy_en_hbdma_mgr_status_t   status;
    cy_stc_hbdma_buff_status_t buffStat;

    /* Wait for a free buffer. */
    status = Cy_HBDma_Channel_GetBuffer(pChHandle, &buffStat);
    if (status != CY_HBDMA_MGR_SUCCESS)
    {
        DBG_APP_ERR("HB-DMA GetBuffer Error\r\n");
        return;
    }

#if ((FPGA_ENABLE) && (FPGA_ADDS_HEADER))
    /* Header is already added by FPGA. Forward the data as it is. */
    cy_uvc_commitLength = buffStat.count;
#else
    /* UVC header needs to be added by firmware. */
    pUsbApp->glDmaBufCnt = buffStat.count;
    pUsbApp->glFrameSizeTransferred += pUsbApp->glDmaBufCnt;

    /* Add headers on every frame. Need to check if the EOF bit has to be set. */
    if (cy_uvc_buffer_counter <= cy_usb_full_buffer_no)
    {
        /* Not the end of frame. */
        Cy_UVC_AppAddHeader(buffStat.pBuffer - CY_USB_UVC_MAX_HEADER, CY_USB_UVC_HEADER_FRAME);
        cy_uvc_buffer_counter++;
        if(CY_USBD_USB_DEV_HS == pUsbApp->devSpeed)
        {
            cy_uvc_commitLength = CY_USB_UVC_STREAM_BUF_SIZE_HS;
        }
        else
        {
            cy_uvc_commitLength = CY_USB_UVC_STREAM_BUF_SIZE;
        }
    }
    else
    {
        /* Short packet: End of frame. */
        Cy_UVC_AppAddHeader(buffStat.pBuffer - CY_USB_UVC_MAX_HEADER, CY_USB_UVC_HEADER_EOF);
#if LVDS_LB_EN
        cy_uvc_commitLength = cy_usb_no_bytes_last_buffer + CY_USB_UVC_MAX_HEADER;
#else
        cy_uvc_commitLength = buffStat.count + CY_USB_UVC_MAX_HEADER;
#endif /*LVDS_LB_EN*/

        cy_uvc_buffer_counter = 1;
        pUsbApp->glFrameSize = pUsbApp->glFrameSizeTransferred;
        pUsbApp->glFrameSizeTransferred = 0;
        pUsbApp->glfps++;
    }

    buffStat.count   = cy_uvc_commitLength;
    buffStat.size    = (cy_uvc_commitLength + 31) & 0xFFE0;     /* Round size up to a multiple of 32 bytes. */
    buffStat.pBuffer = buffStat.pBuffer - CY_USB_UVC_MAX_HEADER;
#endif /* ((FPGA_ENABLE) && (FPGA_ADDS_HEADER)) */

    /* Commit the buffer for transfer */
    if (pUsbApp->devSpeed >= CY_USBD_USB_DEV_SS_GEN1)
    {
        status = Cy_HBDma_Channel_CommitBuffer(pChHandle, &buffStat);
        if (status != CY_HBDMA_MGR_SUCCESS)
        {
            DBG_APP_ERR("HB-DMA CommitBuffer Error\r\n");
        }

        Cy_USB_App_KeepLinkActive(pUsbApp);
    }
    else
    {
        Cy_USB_AppQueueWrite(pUsbApp, pUsbApp->uvcInEpNum, buffStat.pBuffer, cy_uvc_commitLength);
    }
}

#if LVDS_LB_EN
/*****************************************************************************
* Function Name: Cy_UVC_AppCommitColorbarData
******************************************************************************
* Summary:
*  Function that commits loopback data patterns that inject the colorbar
* data pattern into the LVDS ingress socket..
*
* \param pAppCtxt
* application layer context pointer.
*
* \param pChHandle
* Pointer to DMA channel structure.
*
* \return
* None
*
 *******************************************************************************/
static void
Cy_UVC_AppCommitColorbarData (
        cy_stc_usb_app_ctxt_t  *pUsbApp,
        cy_stc_hbdma_channel_t *pChHandle)
{
    cy_stc_hbdma_buff_status_t lbBuffStat;

    if (lvdsLpbkBlocked) {
        DBG_APP_TRACE("Skip data commit due to streaming stop\r\n");
        return;
    }

    /* Two buffers of the producer socket are required to fill one buffer of the streaming socket. */
    if (Cy_HBDma_Channel_GetBuffer(pChHandle, &lbBuffStat) != CY_HBDMA_MGR_SUCCESS) {
        DBG_APP_ERR("GetLpbkBuf 2 failed\r\n");
        return;
    }

    lbBuffStat.count = LOOPBACK_MEM_BUF_SIZE;
    Cy_HBDma_Channel_CommitBuffer(pChHandle, &lbBuffStat);

    if (Cy_HBDma_Channel_GetBuffer(pChHandle, &lbBuffStat) != CY_HBDMA_MGR_SUCCESS) {
        DBG_APP_ERR("GetLpbkBuf 3 failed\r\n");
        return;
    }

    lbBuffStat.count = LOOPBACK_MEM_BUF_SIZE;
    Cy_HBDma_Channel_CommitBuffer(pChHandle, &lbBuffStat);

    Cy_USB_App_KeepLinkActive(pUsbApp);
}
#endif /* LVDS_LB_EN */

/*****************************************************************************
* Function Name: CyUvcAppHandleProduceEvent
******************************************************************************
* Summary:
* Function that handles DMA transfer completion on the USB-HS BULK-IN
* endpoint. This is equivalent to the receipt of a consume event in the USB-SS use
* case and we can discard the active data buffer on the LVDS side.
*
* \param pAppCtxt
* application layer context pointer.
*
* \return
* None
*
 *******************************************************************************/
void
Cy_UVC_AppHandleSendCompletion (
        cy_stc_usb_app_ctxt_t *pUsbApp)
{
    cy_stc_hbdma_buff_status_t buffStat;
    cy_en_hbdma_mgr_status_t   dmaStat;

    /* At least one buffer must be pending. */
    if (pUsbApp->uvcPendingBufCnt == 0)
    {
        DBG_APP_ERR("PendingBufCnt=0 on SendComplete\r\n");
        return;
    }

    /* The buffer which has been sent to the USB host can be discarded. */
    dmaStat = Cy_HBDma_Channel_DiscardBuffer(pUsbApp->hbBulkInChannel, &buffStat);
    if (dmaStat != CY_HBDMA_MGR_SUCCESS)
    {
        DBG_APP_ERR("DiscardBuffer failed with status=%x\r\n", dmaStat);
        return;
    }

#if LVDS_LB_EN
    /* If colorbar data pattern was blocked, enable it to fill one more data buffer. */
    if (pUsbApp->uvcFlowCtrlFlag)
    {
        pUsbApp->uvcFlowCtrlFlag = false;
        Cy_UVC_AppCommitColorbarData(pUsbApp, &lvdsLbPgmChannel);
    }
#endif /* LVDS_LB_EN */

    /* If another DMA buffer has already been filled by the producer, go
     * on and send it to the host controller.
     */
    pUsbApp->uvcPendingBufCnt--;
    if (pUsbApp->uvcPendingBufCnt > 0)
    {
        Cy_UVC_AppHandleProduceEvent(pUsbApp, pUsbApp->hbBulkInChannel);
    }
}

/*****************************************************************************
* Function Name: Cy_UVC_HbDmaCb
******************************************************************************
* Summary:
* HBDMA callback function to add the UVC header to the frame/buffer coming
* from LVDS and commits to USB.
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
void Cy_UVC_HbDmaCb(
        cy_stc_hbdma_channel_t *handle,
        cy_en_hbdma_cb_type_t type,
        cy_stc_hbdma_buff_status_t *pbufStat,
        void *userCtx)
{
    cy_stc_usb_app_ctxt_t *pAppCtxt = (cy_stc_usb_app_ctxt_t *)userCtx;

    if (type == CY_HBDMA_CB_PROD_EVENT)
    {
        /* Video streamer application enable */
        if ((cy_uvc_IsApplnActive == true) && (cy_uvc_devconfigured == true))
        {
            if (pAppCtxt->devSpeed >= CY_USBD_USB_DEV_SS_GEN1)
            {
                Cy_UVC_AppHandleProduceEvent(pAppCtxt, handle);
            }
            else
            {
                pAppCtxt->uvcPendingBufCnt++;
                if (pAppCtxt->uvcPendingBufCnt == 1)
                {
                    Cy_UVC_AppHandleProduceEvent(pAppCtxt, handle);
                }
            }
        }
    }

#if LVDS_LB_EN
    if (type == CY_HBDMA_CB_CONS_EVENT)
    {
        /* If the loopback TX socket is in flow control state, commit two more buffers. */
        if (pAppCtxt->uvcFlowCtrlFlag)
        {
            pAppCtxt->uvcFlowCtrlFlag = false;
            Cy_UVC_AppCommitColorbarData(pAppCtxt, &lvdsLbPgmChannel);
        }
    }
#endif /* LVDS_LB_EN */

} /* end of function  */

#define I2C_TRANSFER_DIR_READ		0
#define I2C_TRANSFER_DIR_WRITE		1

#define I2C_ACK						(0xAA)
#define I2C_ACK_ERR					(0x01)
#define I2C_HEAD_LEN				(6)//1B R/W/ACK = 1B addr + 2B reg + 2B data len
struct i2c_msg
{
	uint8_t rw;
	uint8_t ack;
	uint8_t addr;
	uint8_t reg_h;
	uint8_t reg_l;
	uint8_t dlen_h;
	uint8_t dlen_l;
	uint8_t data;
};

uint8_t         *glDebugRspBuffer; 

void Cy_debug_cmd_HbDmaCb(
        cy_stc_hbdma_channel_t *handle,
        cy_en_hbdma_cb_type_t type,
        cy_stc_hbdma_buff_status_t *pbufStat,
        void *userCtx)
{
    cy_stc_usb_app_ctxt_t *pAppCtxt = (cy_stc_usb_app_ctxt_t *)userCtx;

    DBG_APP_INFO("### Debug Cmd DMA Callback Invoked type:%d\r\n", type);
    switch (type)
    {
    case CY_HBDMA_CB_XFER_CPLT:              /**< Transfer completed. */
        break;
    case CY_HBDMA_CB_PROD_EVENT:             /**< Buffer received from producer. */
        DBG_APP_INFO("### Debug Cmd DMA Produce Event\r\n");
        cy_en_hbdma_mgr_status_t hbDmaStatus;
        cy_stc_hbdma_buff_status_t bufStatus;
        hbDmaStatus = Cy_HBDma_Channel_GetBuffer(handle, &bufStatus);
        if(hbDmaStatus != CY_HBDMA_MGR_SUCCESS)
        {
            DBG_APP_ERR("Cy_debug_cmd_HbDmaCb GetBuffer Error\r\n");
        }else{
            DBG_APP_INFO("Cy_debug_cmd_HbDmaCb GetBuffer Success bufStatus.count:%d\r\n", bufStatus.count);
            hexdump("buffer", bufStatus.pBuffer, bufStatus.count);
            // TODO: lxj HOST --> FX20 ---> I2C ---> FPGA
            DBG_APP_INFO("### Waning Do noting TODO: lxj HOST --> FX20 ---> I2C ---> FPGA\r\n");
            struct i2c_msg* msg = (struct i2c_msg*)bufStatus.pBuffer;
            DBG_APP_INFO("rw:%s addr:0x%x reg:0x%x dat_len:%d\r\n", 
                (msg->rw == I2C_TRANSFER_DIR_READ) ? "R":"W", msg->addr, msg->reg_h<<8|msg->reg_l, msg->dlen_h<<8|msg->dlen_l);
            if(msg->rw == I2C_TRANSFER_DIR_READ)
            {
                // apiRetStatus = sensor_read (msg->addr,msg->reg_h,msg->reg_l,(((uint16_t)msg->dlen_h << 8) | msg->dlen_l),&msg->data);
            }
            else /* i2c write */
            {
                // apiRetStatus = sensor_write(msg->addr,msg->reg_h,msg->reg_l,(((uint16_t)msg->dlen_h << 8) | msg->dlen_l),&msg->data);
            }
            msg->ack = I2C_ACK;
        }
        
        memcpy(glDebugRspBuffer, bufStatus.pBuffer, bufStatus.count);

        hbDmaStatus = Cy_HBDma_Channel_DiscardBuffer(handle, &bufStatus); 
        if(hbDmaStatus != CY_HBDMA_MGR_SUCCESS)
        {
            DBG_APP_ERR("Cy_debug_cmd_HbDmaCb DiscardBuffer Error\r\n");
        }else{
            DBG_APP_INFO("Cy_debug_cmd_HbDmaCb DiscardBuffer Success bufStatus.count:%d\r\n", bufStatus.count);

            // response back to host
            Cy_HBDma_Channel_WaitForSendCplt(pAppCtxt->HDebugCmdInChannel, pAppCtxt->debugCmdInEpNum);

            // Cy_HBDma_Channel_GetBuffer(pAppCtxt->HDebugCmdInChannel, &bufStatus);
            bufStatus.pBuffer   = glDebugRspBuffer;
            bufStatus.count     = bufStatus.count;
            bufStatus.status    = 0;
            hbDmaStatus = Cy_HBDma_Channel_CommitBuffer(pAppCtxt->HDebugCmdInChannel, &bufStatus);
            if(hbDmaStatus != CY_HBDMA_MGR_SUCCESS)
            {
                DBG_APP_ERR("Cy_debug_cmd_HbDmaCb CommitBuffer Error\r\n");
            }else{
                DBG_APP_INFO("Cy_debug_cmd_HbDmaCb CommitBuffer Success bufStatus.count:%d\r\n", bufStatus.count);
            }


        }
        break;
    case CY_HBDMA_CB_CONS_EVENT:             /**< Buffer drained by the consumer. */
        break;
    case CY_HBDMA_CB_ERROR:                  /**< DMA transfer error raised by the adapter. */
        break;
    case CY_HBDMA_CB_SUSPENDED:               /**< DMA transfer has been suspended. */
        break;
    
    default:
        break;
    }


    if(pbufStat != NULL)
        DBG_APP_INFO("Cy_debug_cmd_HbDmaCb type=%d pbufStat->count:%d\r\n", type, pbufStat->count);
    else
        DBG_APP_INFO("Cy_debug_cmd_HbDmaCb type=%d pbufStat is NULL\r\n", type);

    if (type == CY_HBDMA_CB_PROD_EVENT)
    {
        DBG_APP_TRACE("### Debug Cmd DMA Produce Event\r\n");   // TODO: lxj

    	//CyU3PDebugPrint (4, "\n read fpga CY_U3P_DMA_CB_PROD_EVENT \r\n");
        // CyU3PEventSet (&fpgaMsgEvent, CY_FX_USB_FPGA_UPGRADE_EVENT, CYU3P_EVENT_OR);
    }

} /* end of function  */


void
Cy_fpga_upgrade_HbDmaCb (
         cy_stc_hbdma_channel_t *handle,
        cy_en_hbdma_cb_type_t type,
        cy_stc_hbdma_buff_status_t *pbufStat,
        void *userCtx)
{
    if (type == CY_HBDMA_CB_PROD_EVENT) // TODO: lxj
    {
    	//CyU3PDebugPrint (4, "\n read fpga CY_U3P_DMA_CB_PROD_EVENT \r\n");
        // CyU3PEventSet (&fpgaMsgEvent, CY_FX_USB_FPGA_UPGRADE_EVENT, CYU3P_EVENT_OR);
    }
}

#if LVDS_LB_EN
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
void Cy_HbDma_LoopbackCb (cy_stc_hbdma_channel_t *handle,
                        cy_en_hbdma_cb_type_t type,
                        cy_stc_hbdma_buff_status_t *pbufStat,
                        void *userCtx)
{
    cy_stc_usb_app_ctxt_t *pAppCtxt = (cy_stc_usb_app_ctxt_t *)userCtx;

    if(type == CY_HBDMA_CB_CONS_EVENT)
    {
        lvdsConsCount++;

        /*
         * If the LVDS producer socket is active, commit the next two buffers.
         * Otherwise, set a flag indicating flow control state.
         */
        if ((lvdsConsCount & 0x01) == 0) {
            if((_FLD2VAL(LVDSSS_LVDS_ADAPTER_DMA_SCK_STATUS_STATE, \
                            (LVDSSS_LVDS->ADAPTER_DMA[0].SCK[0].SCK_STATUS))) == 0x2) {
                Cy_UVC_AppCommitColorbarData(pAppCtxt, &lvdsLbPgmChannel);
            } else {
                pAppCtxt->uvcFlowCtrlFlag = true;
            }
        }
    }
}
#endif /* LVDS_LB_EN */



#if CY_AUDIO_ENABLE
/*****************************************************************************
 * Function Name: Cy_UAC_HbDmaCb
 ******************************************************************************
 * Summary:
 *  Callback function to manage data transfers on the USB Audio Class endpoint
 *  in USB 3.x connections.
 *
 * Parameters:
 *  \param handle
 *  Pointer to the DMA channel associated with the endpoint.
 *
 *  \param type
 *  Type of callback event
 *
 *  \param pbufStat
 *  Event specific data
 *
 *  \param userCtx
 * User context data to be de-referenced to obtain the application context.
 *
 * Return:
 *  void
 *****************************************************************************/
static void Cy_UAC_HbDmaCb (cy_stc_hbdma_channel_t *handle,
                          cy_en_hbdma_cb_type_t type,
                          cy_stc_hbdma_buff_status_t *pbufStat,
                          void *userCtx)
{
    cy_stc_usb_app_ctxt_t *pAppCtxt = (cy_stc_usb_app_ctxt_t *)userCtx;

    /* As this is an IN endpoint, only consume events are expected. */
    if (type == CY_HBDMA_CB_CONS_EVENT)
    {
        /* Data has been consumed on USB side and buffer is free now. If all buffers
         * were full previously, we can queue a read operation using the newly freed
         * buffer.
         */
        if (pAppCtxt->pdmRxFreeBufCount == 0)
        {
            /* Queue read from the PDM RX FIFO into the next DMA buffer. */
            Cy_PDM_AppQueueRead(pAppCtxt, 96);
        }

        pAppCtxt->pdmRxFreeBufCount++;
    }
}
#endif /* CY_AUDIO_ENABLE */

static int stream_dma_init(cy_stc_usb_app_ctxt_t *pUsbApp, 
    uint8_t endpNumber, 
    cy_en_usb_endp_dir_t dir)
{
    cy_stc_hbdma_chn_config_t dmaConfig;
    cy_en_hbdma_mgr_status_t mgrStat;

    DBG_APP_TRACE("stream_dma_init ep 0x%x\r\n", endpNumber);
    if (pUsbApp->devSpeed <= CY_USBD_USB_DEV_HS) {
        DBG_APP_ERR("CY_USBD_USB_DEV_HS Not supported\r\n");
        return -1;
    }
    
    if(dir == CY_USB_ENDP_DIR_IN){  // HOST <--- FX20
        pUsbApp->uvcInEpNum = endpNumber;
        pUsbApp->uvcPendingBufCnt = 0;

        if ((pUsbApp->hbBulkInChannel != NULL) && (pUsbApp->hbBulkInChannel->type != CY_HBDMA_TYPE_IP_TO_IP))
        {
            DBG_APP_INFO("Destroying HS DMA channel for SS\r\n");
            Cy_HBDma_Channel_Disable(pUsbApp->hbBulkInChannel);
            Cy_HBDma_Channel_Destroy(pUsbApp->hbBulkInChannel);
            pUsbApp->hbBulkInChannel = NULL;
        }
        // LVDS --> USB
        dmaConfig.chType       = CY_HBDMA_TYPE_IP_TO_IP;
        dmaConfig.prodSckCount = 1;
        dmaConfig.prodSck[0]   = CY_HBDMA_LVDS_SOCKET_00;    
        dmaConfig.prodSck[1]   = (cy_hbdma_socket_id_t)0;                           
        dmaConfig.consSckCount = 1;
        dmaConfig.consSck[0]   = (cy_hbdma_socket_id_t)(CY_HBDMA_USBEG_SOCKET_00 + endpNumber);  
        dmaConfig.consSck[1]   = (cy_hbdma_socket_id_t)0;
        dmaConfig.size         = CY_USB_UVC_STREAM_BUF_SIZE;    
        dmaConfig.count        = CY_USB_UVC_STREAM_BUF_COUNT;   
        
        dmaConfig.bufferMode   = true;                                              /* Count transfers in number of buffers. */
        dmaConfig.eventEnable  = 0;                                                 /* Event signalling disabled. */
        dmaConfig.cb           = Cy_UVC_HbDmaCb;                                                 /* HB-DMA callback */
        dmaConfig.userCtx      = (void *)pUsbApp;                                 /* Pass the application context as user context. */
        dmaConfig.intrEnable   = LVDSSS_LVDS_ADAPTER_DMA_SCK_INTR_PRODUCE_EVENT_Msk |
                                     LVDSSS_LVDS_ADAPTER_DMA_SCK_INTR_CONSUME_EVENT_Msk | 
                                     USB32DEV_ADAPTER_DMA_SCK_INTR_MASK_TRANS_DONE_Msk;
        dmaConfig.endpAddr     = endpNumber | CY_USB_ENDP_DIR_IN;
        dmaConfig.prodHdrSize  = CY_USB_UVC_MAX_HEADER;
        dmaConfig.prodBufSize  = GET_DMA_BUFFER_SIZE_FOR_FPGA(dmaConfig.size);
    } else{
        // Not used for stream out
        DBG_APP_ERR("Stream Out Not supported endpNumber:%d dir:%d\r\n", endpNumber, dir);
        return -1;
    }

    mgrStat = Cy_HBDma_Channel_Create(pUsbApp->pUsbdCtxt->pHBDmaMgr,
            &(pUsbApp->endpInDma[endpNumber].hbDmaChannel),
            &dmaConfig);
    if (mgrStat != CY_HBDMA_MGR_SUCCESS)
    {
        DBG_APP_ERR("channel create failed 0x%x endpNumber:%d dir:%d\r\n", mgrStat, endpNumber, dir);
        return -1;
    }

#if FPGA_ENABLE
            /* Notify the FPGA regarding the configured DMA Buffer size */
    Cy_FPGAConfigDMABuffSize(GET_DMA_BUFFER_SIZE_FOR_FPGA(dmaConfig.size));
#endif /*FPGA_ENABLE*/

#if LVDS_LB_EN
            /* Use default DMA adapter settings when Link Loopback is being used. */
    Cy_HBDma_Mgr_SetUsbEgressAdapterDelay(pUsbApp->pUsbdCtxt->pHBDmaMgr, 0);
#endif /* LVDS_LB_EN */

    if(dir == CY_USB_ENDP_DIR_IN){
        pUsbApp->hbBulkInChannel = &(pUsbApp->endpInDma[endpNumber].hbDmaChannel);
    } else {
        DBG_APP_ERR("Stream Out Not supported endpNumber:%d dir:%d\r\n", endpNumber, dir);
        return -1;
    }
    DBG_APP_INFO("channel created succ for EP 0x%x dir:%d\r\n", endpNumber, dir);
    
}

static int debug_cmd_dma_init(cy_stc_usb_app_ctxt_t *pUsbApp, 
    uint8_t endpNumber, 
    cy_en_usb_endp_dir_t dir)
{
    cy_stc_hbdma_chn_config_t dmaConfig;
    cy_en_hbdma_mgr_status_t mgrStat;
    
    DBG_APP_TRACE("debug_cmd_dma_init ep 0x%x\r\n", endpNumber);
    if (pUsbApp->devSpeed <= CY_USBD_USB_DEV_HS) {
        DBG_APP_ERR("CY_USBD_USB_DEV_HS Not supported\r\n");
        return -1;
    }
    
    if(dir == CY_USB_ENDP_DIR_IN){  // HOST <--- FX20
        pUsbApp->debugCmdInEpNum = endpNumber;
        if ((pUsbApp->HDebugCmdInChannel != NULL) && (pUsbApp->HDebugCmdInChannel->type != CY_HBDMA_TYPE_MEM_TO_IP))
        {
            DBG_APP_INFO("Destroying HS DMA channel for SS\r\n");
            Cy_HBDma_Channel_Disable(pUsbApp->HDebugCmdInChannel);
            Cy_HBDma_Channel_Destroy(pUsbApp->HDebugCmdInChannel);
            pUsbApp->HDebugCmdInChannel = NULL;
        }
        // CPU --> USB
        dmaConfig.chType       = CY_HBDMA_TYPE_MEM_TO_IP;
        dmaConfig.prodSckCount = 1;
        dmaConfig.prodSck[0]   = (cy_hbdma_socket_id_t)CY_HBDMA_VIRT_SOCKET_WR ;    
        dmaConfig.prodSck[1]   = (cy_hbdma_socket_id_t)0;       
        dmaConfig.consSckCount = 1;                      
        dmaConfig.consSck[0]   = (cy_hbdma_socket_id_t)(CY_HBDMA_USBEG_SOCKET_00 + endpNumber);  
        dmaConfig.consSck[1]   = (cy_hbdma_socket_id_t)0;
        dmaConfig.size         = 1024;    
        dmaConfig.count        = 1;   
        dmaConfig.prodBufSize  = dmaConfig.size;
        dmaConfig.bufferMode   = true;                                              /* Count transfers in number of buffers. */
        dmaConfig.eventEnable  = 0;                                                 /* Event signalling disabled. */
        dmaConfig.intrEnable     =
            (USB32DEV_ADAPTER_DMA_SCK_INTR_MASK_CONSUME_EVENT_Msk |
            USB32DEV_ADAPTER_DMA_SCK_INTR_MASK_TRANS_DONE_Msk);
        dmaConfig.cb           = Cy_debug_cmd_HbDmaCb;                                                 /* HB-DMA callback */
        dmaConfig.userCtx      = (void *)pUsbApp;                                 /* Pass the application context as user context. */
        dmaConfig.prodHdrSize  = 0;
        dmaConfig.endpAddr     = endpNumber | CY_USB_ENDP_DIR_IN;
        mgrStat = Cy_HBDma_Channel_Create(pUsbApp->pUsbdCtxt->pHBDmaMgr,
            &(pUsbApp->endpInDma[endpNumber].hbDmaChannel),
            &dmaConfig);
        
        glDebugRspBuffer = (uint8_t *)Cy_HBDma_BufMgr_Alloc (&HBW_BufMgr, 1024);
        if (glDebugRspBuffer == NULL)
        {
            DBG_APP_ERR("Failed to allocate memory for debug buffer\r\n");
        }

    } else{
        pUsbApp->debugCmdOutEpNum = endpNumber;
        if ((pUsbApp->HDebugCmdOutChannel != NULL) && (pUsbApp->HDebugCmdOutChannel->type != CY_HBDMA_TYPE_IP_TO_MEM))
        {
            DBG_APP_INFO("Destroying HS DMA channel for SS\r\n");
            Cy_HBDma_Channel_Disable(pUsbApp->HDebugCmdOutChannel);
            Cy_HBDma_Channel_Destroy(pUsbApp->HDebugCmdOutChannel);
            pUsbApp->HDebugCmdOutChannel = NULL;
        }
        // USB  --> CPU
        dmaConfig.chType       = CY_HBDMA_TYPE_IP_TO_MEM;
        dmaConfig.prodSckCount = 1;
        dmaConfig.prodSck[0]   = (cy_hbdma_socket_id_t)(CY_HBDMA_USBIN_SOCKET_00 + endpNumber);    
        dmaConfig.prodSck[1]   = (cy_hbdma_socket_id_t)0;  
        dmaConfig.consSckCount = 1;                         
        dmaConfig.consSck[0]   = (cy_hbdma_socket_id_t)CY_HBDMA_VIRT_SOCKET_RD;  
        dmaConfig.consSck[1]   = (cy_hbdma_socket_id_t)0;
        dmaConfig.size         = 1024;    
        dmaConfig.count        = 4;   
        dmaConfig.prodBufSize  = dmaConfig.size;
        dmaConfig.bufferMode   = true;                                              /* Count transfers in number of buffers. */
        dmaConfig.eventEnable  = 0;                                                 /* Event signalling disabled. */
        dmaConfig.intrEnable     = USB32DEV_ADAPTER_DMA_SCK_INTR_MASK_PRODUCE_EVENT_Msk |
                                   USB32DEV_ADAPTER_DMA_SCK_INTR_MASK_TRANS_DONE_Msk;
        dmaConfig.cb           = Cy_debug_cmd_HbDmaCb;                                                 /* HB-DMA callback */
        dmaConfig.userCtx      = (void *)pUsbApp;                                 /* Pass the application context as user context. */
        dmaConfig.prodHdrSize  = 0;
        dmaConfig.endpAddr     = endpNumber;
        mgrStat = Cy_HBDma_Channel_Create(pUsbApp->pUsbdCtxt->pHBDmaMgr,
            &(pUsbApp->endpOutDma[endpNumber].hbDmaChannel),
            &dmaConfig);
    }

   
    if (mgrStat != CY_HBDMA_MGR_SUCCESS)
    {
        DBG_APP_ERR("channel create failed 0x%x endpNumber:%d dir:%d\r\n", mgrStat, endpNumber, dir);
        return -1;
    }

    if(dir == CY_USB_ENDP_DIR_IN){
        pUsbApp->HDebugCmdInChannel = &(pUsbApp->endpInDma[endpNumber].hbDmaChannel);
        Cy_HBDma_Channel_Enable(pUsbApp->HDebugCmdInChannel, 0);
    } else {
        pUsbApp->HDebugCmdOutChannel = &(pUsbApp->endpOutDma[endpNumber].hbDmaChannel);
        Cy_HBDma_Channel_Enable(pUsbApp->HDebugCmdOutChannel, 0);
    }
    DBG_APP_INFO("channel created succ for EP 0x%x dir:%d\r\n", endpNumber, dir);
    
}


static int fpga_upgrade_dma_init(cy_stc_usb_app_ctxt_t *pUsbApp, 
    uint8_t endpNumber, 
    cy_en_usb_endp_dir_t dir)
{
    cy_stc_hbdma_chn_config_t dmaConfig;
    cy_en_hbdma_mgr_status_t mgrStat;

    DBG_APP_TRACE("fpga_upgrade_dma_init ep 0x%x\r\n", endpNumber);
    if (pUsbApp->devSpeed <= CY_USBD_USB_DEV_HS) {
        DBG_APP_ERR("CY_USBD_USB_DEV_HS Not supported\r\n");
        return -1;
    }
    
    if(dir == CY_USB_ENDP_DIR_IN){  // HOST <--- FX20
        pUsbApp->fpgaUpgradeInEpNum = endpNumber;
        if ((pUsbApp->HFpgaUpgradeInChannel != NULL) && (pUsbApp->HFpgaUpgradeInChannel->type != CY_HBDMA_TYPE_MEM_TO_IP))
        {
            DBG_APP_INFO("Destroying HS DMA channel for SS\r\n");
            Cy_HBDma_Channel_Disable(pUsbApp->HFpgaUpgradeInChannel);
            Cy_HBDma_Channel_Destroy(pUsbApp->HFpgaUpgradeInChannel);
            pUsbApp->HFpgaUpgradeInChannel = NULL;
        }
        // CPU --> USB
        dmaConfig.chType       = CY_HBDMA_TYPE_MEM_TO_IP;
        dmaConfig.prodSckCount = 1;
        dmaConfig.prodSck[0]   = (cy_hbdma_socket_id_t)CY_HBDMA_VIRT_SOCKET_WR ;    
        dmaConfig.prodSck[1]   = (cy_hbdma_socket_id_t)0;       
        dmaConfig.consSckCount = 1;                    
        dmaConfig.consSck[0]   = (cy_hbdma_socket_id_t)(CY_HBDMA_USBEG_SOCKET_00 + endpNumber);  
        dmaConfig.consSck[1]   = (cy_hbdma_socket_id_t)0;
        dmaConfig.size         = 1024;    
        dmaConfig.count        = 1;   
        dmaConfig.prodBufSize  = dmaConfig.size;
        dmaConfig.bufferMode   = true;                                              /* Count transfers in number of buffers. */
        dmaConfig.eventEnable  = 0;                                                 /* Event signalling disabled. */
        dmaConfig.intrEnable     =
            (USB32DEV_ADAPTER_DMA_SCK_INTR_MASK_CONSUME_EVENT_Msk |
            USB32DEV_ADAPTER_DMA_SCK_INTR_MASK_TRANS_DONE_Msk);
        dmaConfig.cb           = Cy_fpga_upgrade_HbDmaCb;                                                 /* HB-DMA callback */
        dmaConfig.userCtx      = (void *)pUsbApp;                                 /* Pass the application context as user context. */
        dmaConfig.prodHdrSize  = 0;
        dmaConfig.endpAddr     = endpNumber | CY_USB_ENDP_DIR_IN;
        mgrStat = Cy_HBDma_Channel_Create(pUsbApp->pUsbdCtxt->pHBDmaMgr,
            &(pUsbApp->endpInDma[endpNumber].hbDmaChannel),
            &dmaConfig);
    } else{
        pUsbApp->fpgaUpgradeOutEpNum = endpNumber;
        if ((pUsbApp->HFpgaUpgradeOutChannel != NULL) && (pUsbApp->HFpgaUpgradeOutChannel->type != CY_HBDMA_TYPE_IP_TO_MEM))
        {
            DBG_APP_INFO("Destroying HS DMA channel for SS\r\n");
            Cy_HBDma_Channel_Disable(pUsbApp->HFpgaUpgradeOutChannel);
            Cy_HBDma_Channel_Destroy(pUsbApp->HFpgaUpgradeOutChannel);
            pUsbApp->HFpgaUpgradeOutChannel = NULL;
        }
        // USB  --> CPU
        dmaConfig.chType       = CY_HBDMA_TYPE_IP_TO_MEM;
        dmaConfig.prodSckCount = 1;
        dmaConfig.prodSck[0]   = (cy_hbdma_socket_id_t)(CY_HBDMA_USBIN_SOCKET_00 + endpNumber);    
        dmaConfig.prodSck[1]   = (cy_hbdma_socket_id_t)0;   
        dmaConfig.consSckCount = 1;                         
        dmaConfig.consSck[0]   = (cy_hbdma_socket_id_t)CY_HBDMA_VIRT_SOCKET_RD;  
        dmaConfig.consSck[1]   = (cy_hbdma_socket_id_t)0;
        dmaConfig.size         = 1024;    
        dmaConfig.count        = 4;   
        dmaConfig.prodBufSize  = dmaConfig.size;
        dmaConfig.bufferMode   = true;                                              /* Count transfers in number of buffers. */
        dmaConfig.eventEnable  = 0;                                                 /* Event signalling disabled. */
        dmaConfig.intrEnable     = USB32DEV_ADAPTER_DMA_SCK_INTR_MASK_PRODUCE_EVENT_Msk |
                                   USB32DEV_ADAPTER_DMA_SCK_INTR_MASK_TRANS_DONE_Msk;
        dmaConfig.endpAddr     = endpNumber;
        dmaConfig.cb           = Cy_fpga_upgrade_HbDmaCb;                                                 /* HB-DMA callback */
        dmaConfig.userCtx      = (void *)pUsbApp;                                 /* Pass the application context as user context. */
        dmaConfig.prodHdrSize  = 0;
        mgrStat = Cy_HBDma_Channel_Create(pUsbApp->pUsbdCtxt->pHBDmaMgr,
            &(pUsbApp->endpOutDma[endpNumber].hbDmaChannel),
            &dmaConfig);
    }

    if (mgrStat != CY_HBDMA_MGR_SUCCESS)
    {
        DBG_APP_ERR("channel create failed 0x%x endpNumber:%d dir:%d\r\n", mgrStat, endpNumber, dir);
        return -1;
    }

    if(dir == CY_USB_ENDP_DIR_IN){
        pUsbApp->HFpgaUpgradeInChannel = &(pUsbApp->endpInDma[endpNumber].hbDmaChannel);
        Cy_HBDma_Channel_Enable(pUsbApp->HFpgaUpgradeInChannel, 0);
    } else {
        pUsbApp->HFpgaUpgradeOutChannel = &(pUsbApp->endpOutDma[endpNumber].hbDmaChannel);
        Cy_HBDma_Channel_Enable(pUsbApp->HFpgaUpgradeOutChannel, 0);
    }
    DBG_APP_INFO("channel created succ for EP 0x%x dir:%d\r\n", endpNumber, dir);
    
}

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
static void
Cy_USB_AppSetupEndpDmaParamsSs (cy_stc_usb_app_ctxt_t *pUsbApp,
                                uint8_t *pEndpDscr)
{
    cy_stc_hbdma_chn_config_t dmaConfig = {0};
    cy_en_hbdma_mgr_status_t mgrStat;
    uint32_t endpNumber, dir;
    uint16_t maxPktSize;
    uint8_t *pCompDscr;
    uint8_t burstSize;

    Cy_USBD_GetEndpNumMaxPktDir(pEndpDscr, &endpNumber, &maxPktSize, &dir);
    pCompDscr = Cy_USBD_GetSsEndpCompDscr(pUsbApp->pUsbdCtxt, pEndpDscr);
    Cy_USBD_GetEndpCompnMaxburst(pCompDscr, &burstSize);

    DBG_APP_TRACE("AppSetupEndpDmaParamsSs: endpNum:0x%x maxPktSize:0x%x "
                 "dir:0x%x burstSize:0x%x\r\n",
                 endpNumber, maxPktSize,
                 dir, burstSize);

    if(dir != 0)
        dir = CY_USB_ENDP_DIR_IN;
    else 
        dir = CY_USB_ENDP_DIR_OUT;

    switch (endpNumber)
    {
    case CY_U3P_USB_EP_STREAM:
        stream_dma_init(pUsbApp, endpNumber, dir);
        break;
    case CY_U3P_USB_EP_DEBUG_CMD:
        debug_cmd_dma_init(pUsbApp, endpNumber, dir);
        break;
    
    #if defined(CY_FX_EP_FPGA_UPGRADE_ENABLED)
    case CY_U3P_USB_EP_FPGA_UPGRADE:
        fpga_upgrade_dma_init(pUsbApp, endpNumber, dir);
        break;
    #endif
    
    default:
        break;
    }

    /* Handling UVC streaming endpoint. */
    if ((endpNumber == UVC_STREAM_ENDPOINT) && (dir != 0)) {
        pUsbApp->uvcInEpNum       = (uint8_t)endpNumber;
        pUsbApp->uvcPendingBufCnt = 0;

        if (pUsbApp->devSpeed <= CY_USBD_USB_DEV_HS)
        {
            /* If we are in HS connection and channel was created for SS, destroy the channel and create afresh. */
            if ((pUsbApp->hbBulkInChannel != NULL) && (pUsbApp->hbBulkInChannel->type != CY_HBDMA_TYPE_IP_TO_MEM))
            {
                Cy_HBDma_Channel_Disable(pUsbApp->hbBulkInChannel);
                Cy_HBDma_Channel_Destroy(pUsbApp->hbBulkInChannel);
                pUsbApp->hbBulkInChannel = NULL;
            }

            dmaConfig.chType       = CY_HBDMA_TYPE_IP_TO_MEM;   /* Use channel only to receive data from FPGA. */
            dmaConfig.consSckCount = 0;                         /* No consumer sockets required. */
            dmaConfig.consSck[0]   = (cy_hbdma_socket_id_t)0;
            dmaConfig.consSck[1]   = (cy_hbdma_socket_id_t)0;
        }
        else
        {
            /* If we are in SS connection and channel was created for HS, destroy the channel and create afresh. */
            if ((pUsbApp->hbBulkInChannel != NULL) && (pUsbApp->hbBulkInChannel->type != CY_HBDMA_TYPE_IP_TO_IP))
            {
                Cy_HBDma_Channel_Disable(pUsbApp->hbBulkInChannel);
                Cy_HBDma_Channel_Destroy(pUsbApp->hbBulkInChannel);
                pUsbApp->hbBulkInChannel = NULL;
            }

            dmaConfig.chType       = CY_HBDMA_TYPE_IP_TO_IP;    /* DMA Channel type: from LVDS to USB EG IP. */
            dmaConfig.consSckCount = 1;                         /* Only one consumer socket per channel. */
            dmaConfig.consSck[0]   = (cy_hbdma_socket_id_t)(CY_HBDMA_USBEG_SOCKET_00 + endpNumber);
            dmaConfig.consSck[1]   = (cy_hbdma_socket_id_t)0;
        }

        if (pUsbApp->hbBulkInChannel != NULL)
        {
            DBG_APP_ERR("Streaming DMA channel already created\r\n");
            Cy_HBDma_Channel_Reset(pUsbApp->hbBulkInChannel);
            return;
        }
        else
        {
            /* Use manual channel setup by default. */
            dmaConfig.size         = CY_USB_UVC_STREAM_BUF_SIZE;    /* Actual DMA buffer size in bytes */
            dmaConfig.count        = CY_USB_UVC_STREAM_BUF_COUNT;   /* DMA buffer count */

            /* Size of data from FPGA in each buffer. */
            dmaConfig.prodBufSize  = GET_DMA_BUFFER_SIZE_FOR_FPGA(dmaConfig.size);

            dmaConfig.bufferMode   = true;                          /* Count transfers in number of buffers. */
            dmaConfig.prodSckCount = 1;                             /* Data is received through a single socket. */
            dmaConfig.prodSck[0]   = CY_HBDMA_LVDS_SOCKET_00;       /* Data received from FPGA through socket #0. */
            dmaConfig.prodSck[1]   = (cy_hbdma_socket_id_t)0;       /* Only one producer socket. */
            dmaConfig.eventEnable  = 0;                             /* Event signalling disabled. */
            dmaConfig.intrEnable   = LVDSSS_LVDS_ADAPTER_DMA_SCK_INTR_PRODUCE_EVENT_Msk |
                                     LVDSSS_LVDS_ADAPTER_DMA_SCK_INTR_CONSUME_EVENT_Msk;
            dmaConfig.cb           = Cy_UVC_HbDmaCb;                /* HB-DMA callback */
            dmaConfig.userCtx      = (void *)(pUsbApp);             /* Pass the application context as user context. */

            if (pUsbApp->devSpeed > CY_USBD_USB_DEV_HS)
            {
#if FPGA_ADDS_HEADER
                dmaConfig.prodHdrSize  = 0;                         /* No header to be added by firmware. */

                /* TODO: LAB3-2: Uncomment the below code to enable AUTO DMA channel. */
#if 1
                dmaConfig.eventEnable  = 1;                         /* Auto channel: Enable event signalling between sockets. */
                dmaConfig.intrEnable   = 0;                         /* No interrupts required in this case. */
#endif

#else
                dmaConfig.prodHdrSize  = CY_USB_UVC_MAX_HEADER;     /* 32 byte header added by firmware. */
#endif /* FPGA_ADDS_HEADER */
            }
            else
            {
                dmaConfig.size         = CY_USB_UVC_STREAM_BUF_SIZE_HS;
                /* Size of data received from producer (FPGA) in each buffer. */
                dmaConfig.prodBufSize  = GET_DMA_BUFFER_SIZE_FOR_FPGA(dmaConfig.size);
                dmaConfig.prodHdrSize  = CY_USB_UVC_MAX_HEADER;     /* 32 byte header added by firmware. */
            }

            LOG_COLOR("DMA Channel Config - DMA buffer Size: %d, Producer buffer size: %d \n\r",
                    dmaConfig.size,dmaConfig.prodBufSize);

            mgrStat = Cy_HBDma_Channel_Create(pUsbApp->pUsbdCtxt->pHBDmaMgr,
                    &(pUsbApp->endpInDma[endpNumber].hbDmaChannel),
                    &dmaConfig);
            if (mgrStat != CY_HBDMA_MGR_SUCCESS)
            {
                DBG_APP_ERR("BulkIn channel create failed 0x%x\r\n", mgrStat);
                return;
            }

#if FPGA_ENABLE
            /* Notify the FPGA regarding the configured DMA Buffer size */
            Cy_FPGAConfigDMABuffSize(GET_DMA_BUFFER_SIZE_FOR_FPGA(dmaConfig.size));
#endif /*FPGA_ENABLE*/

#if LVDS_LB_EN
            /* Use default DMA adapter settings when Link Loopback is being used. */
            Cy_HBDma_Mgr_SetUsbEgressAdapterDelay(pUsbApp->pUsbdCtxt->pHBDmaMgr, 0);
#endif /* LVDS_LB_EN */

            /* Store the DMA channel pointer. */
            pUsbApp->hbBulkInChannel = &(pUsbApp->endpInDma[endpNumber].hbDmaChannel);
            DBG_APP_INFO("channel created succ for EP 0x%x dir:%d\r\n", endpNumber, dir);
        }
    }

#if CY_AUDIO_ENABLE
    /* Handle UAC streaming endpoint. */
    if ((endpNumber == UAC_IN_ENDPOINT) && (dir != 0)) {
        if (pUsbApp->pPDMToUsbChn != NULL) {
            DBG_APP_ERR("ISOC-IN channel already created\r\n");
            return;
        }

        dmaConfig.size         = UAC_XFER_BUF_SIZE;                       /* DMA Buffer size in bytes */
        dmaConfig.count        = PDM_APP_BUFFER_CNT;        /* DMA Buffer Count */
        dmaConfig.prodHdrSize  = 0;                         /* No header being added. */
        dmaConfig.prodBufSize  = UAC_XFER_BUF_SIZE;
        dmaConfig.eventEnable  = 0;
        dmaConfig.intrEnable   = 0x3;
        dmaConfig.bufferMode   = false;                     /* DMA buffer mode disabled */
        dmaConfig.chType       = CY_HBDMA_TYPE_MEM_TO_IP;   /* DMA Channel type: from MEM to USB EG IP. */
        dmaConfig.prodSckCount = 1;                         /* No. of producer sockets */
        dmaConfig.prodSck[0]   = CY_HBDMA_VIRT_SOCKET_WR;
        dmaConfig.prodSck[1]   = (cy_hbdma_socket_id_t)0;   /* Producer Socket ID: None */
        dmaConfig.consSckCount = 1;                         /* No. of consumer Sockets */
        dmaConfig.consSck[0]   = (cy_hbdma_socket_id_t)(CY_HBDMA_USBEG_SOCKET_00 + endpNumber);
        dmaConfig.consSck[1]   = (cy_hbdma_socket_id_t)0;   /* Consumer Socket ID: None */
        dmaConfig.cb           = Cy_UAC_HbDmaCb;              /* HB-DMA callback */
        dmaConfig.userCtx      = (void *)(pUsbApp);         /* Pass the application context as user context. */

        mgrStat = Cy_HBDma_Channel_Create(pUsbApp->pUsbdCtxt->pHBDmaMgr,
                &(pUsbApp->endpInDma[endpNumber].hbDmaChannel),
                &dmaConfig);
        if (mgrStat != CY_HBDMA_MGR_SUCCESS) {
            DBG_APP_ERR("ISOCIN channel create failed 0x%x\r\n", mgrStat);
            return;
        }

        /* Store the pointer to the DMA channel. */
        pUsbApp->pPDMToUsbChn = &(pUsbApp->endpInDma[endpNumber].hbDmaChannel);

        /* Get the list of DMA buffers to be used for PDM to USB transfers. */
        mgrStat = Cy_HBDma_Channel_GetBufferInfo(pUsbApp->pPDMToUsbChn, pUsbApp->pPDMRxBuffer, PDM_APP_BUFFER_CNT);
        if (mgrStat != CY_HBDMA_MGR_SUCCESS)
        {
            DBG_APP_ERR("Get Buffer INFO failed 0x%x\r\n", mgrStat);
            return;
        }

        pUsbApp->pdmRxBufIndex      = 0;
        pUsbApp->pdmRxFreeBufCount  = PDM_APP_BUFFER_CNT;
        pUsbApp->nxtAudioTxBufIndex = 0;
        pUsbApp->pdmInXferPending   = false;

        DBG_APP_INFO("HBDMA ISOCIN endpNum:%x ChnCreate status: %x\r\n", endpNumber, mgrStat);

        if (pUsbApp->devSpeed > CY_USBD_USB_DEV_HS) {
            /* Enable the channel for data transfer. */
            mgrStat = Cy_HBDma_Channel_Enable(pUsbApp->pPDMToUsbChn, 0);
            DBG_APP_INFO("HBDMA PDM to USB channel enable status: %x\r\n", mgrStat);
        }
    }
#endif /* CY_AUDIO_ENABLE */

} /* end of function  */

/****************************************************************************
* Function Name: Cy_USB_AppSetupEndpDmaParamsHs
******************************************************************************
* Summary:
*  Configure and enable HBW DMA channels.
*
* \param pUsbApp
* application layer context pointer.
*
* \param pEndpDscr
* Endpoint descriptor pointer
*
* \return
* None
*
 *******************************************************************************/
static void
Cy_USB_AppSetupEndpDmaParamsHs(cy_stc_usb_app_ctxt_t *pUsbApp,
                               uint8_t *pEndpDscr)
{
    cy_stc_app_endp_dma_set_t *pEndpDmaSet;
    DW_Type *pDW;
    bool stat;
    uint32_t endpNumber;
    uint16_t maxPktSize = 0x00;
    cy_en_usb_endp_dir_t endpDirection;

    endpNumber = ((*(pEndpDscr + CY_USB_ENDP_DSCR_OFFSET_ADDRESS)) & 0x7F);
    Cy_USBD_GetEndpMaxPktSize(pEndpDscr, &maxPktSize);

    if (*(pEndpDscr + CY_USB_ENDP_DSCR_OFFSET_ADDRESS) & 0x80)
    {
        endpDirection = CY_USB_ENDP_DIR_IN;
        pEndpDmaSet = &(pUsbApp->endpInDma[endpNumber]);
        pDW = pUsbApp->pCpuDw1Base;
    }
    else
    {
        endpDirection = CY_USB_ENDP_DIR_OUT;
        pEndpDmaSet = &(pUsbApp->endpOutDma[endpNumber]);
        pDW = pUsbApp->pCpuDw0Base;
    }

    stat = Cy_USBHS_App_EnableEpDmaSet(pEndpDmaSet, pDW, endpNumber, endpNumber, endpDirection, maxPktSize);
    DBG_APP_TRACE("Enable EPDmaSet: endp=%x dir=%x stat=%x\r\n", endpNumber, endpDirection, stat);
} /* end of function  */

/****************************************************************************
* Function Name: Cy_USB_AppSetupEndpDmaParams
******************************************************************************
* Summary:
*  Configure and enable DMA channels.
*
* \param pUsbApp
* application layer context pointer.
*
* \param pEndpDscr
* Endpoint descriptor pointer
*
* \return
* None
*
 *******************************************************************************/
void Cy_USB_AppSetupEndpDmaParams (cy_stc_usb_app_ctxt_t *pUsbApp,
                                   uint8_t *pEndpDscr)
{
    DBG_APP_TRACE("Cy_USB_AppSetupEndpDmaParams Start\r\n");

    /* We always need to do SS setup so that we can get data from the LVDS interface. */
    Cy_USB_AppSetupEndpDmaParamsSs(pUsbApp, pEndpDscr);

    if (pUsbApp->devSpeed <= CY_USBD_USB_DEV_HS)
    {
        Cy_USB_AppSetupEndpDmaParamsHs(pUsbApp, pEndpDscr);
    }
}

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
void Cy_USB_AppConfigureEndp (cy_stc_usb_usbd_ctxt_t *pUsbdCtxt, uint8_t *pEndpDscr)
{
    cy_stc_usb_endp_config_t endpConfig;
    cy_en_usb_endp_dir_t endpDirection;
    bool valid;
    uint32_t endpType;
    uint32_t endpNumber, dir;
    uint16_t maxPktSize;
    uint32_t isoPkts = 0x00;
    uint8_t burstSize = 0x00;
    uint8_t maxStream = 0x00;
    uint8_t *pCompDscr = NULL;
    uint8_t interval = 0x00;
    cy_en_usbd_ret_code_t usbdRetCode;

    DBG_APP_TRACE("Cy_USB_AppConfigureEndp Start\r\n");
    /* If it is not endpoint descriptor then return */
    if (!Cy_USBD_EndpDscrValid(pEndpDscr))
    {
        DBG_APP_TRACE("Invalid EndpDscr\r\n");
        return;
    }
    Cy_USBD_GetEndpNumMaxPktDir(pEndpDscr, &endpNumber, &maxPktSize, &dir);
    DBG_APP_TRACE("Cy_USBD_GetEndpNumMaxPktDir: endpNum:0x%x maxPktSize:0x%x dir:0x%x\r\n",
                 endpNumber, maxPktSize, dir);

    if (dir)
    {
        endpDirection = CY_USB_ENDP_DIR_IN;
    }
    else
    {
        endpDirection = CY_USB_ENDP_DIR_OUT;
    }
    Cy_USBD_GetEndpType(pEndpDscr, &endpType);

    DBG_APP_TRACE("Cy_USBD_GetEndpType: endpType:0x%x\r\n", endpType);

    if ((CY_USB_ENDP_TYPE_ISO == endpType) || (CY_USB_ENDP_TYPE_INTR == endpType))
    {
        /* The ISOINPKS setting in the USBHS register is the actual packets per microframe value. */
        isoPkts = ((*((uint8_t *)(pEndpDscr + CY_USB_ENDP_DSCR_OFFSET_MAX_PKT + 1)) & CY_USB_ENDP_ADDL_XN_MASK) >> CY_USB_ENDP_ADDL_XN_POS) + 1;
    }

    valid = 0x01;
    if (pUsbdCtxt->devSpeed > CY_USBD_USB_DEV_HS)
    {
        /* Get companion descriptor and from there get burstSize. */
        pCompDscr = Cy_USBD_GetSsEndpCompDscr(pUsbdCtxt, pEndpDscr);
        Cy_USBD_GetEndpCompnMaxburst(pCompDscr, &burstSize);
        Cy_USBD_GetEndpCompnMaxStream(pCompDscr, &maxStream);
        Cy_USBD_GetEndpInterval(pEndpDscr, &interval);
    }

    /* Prepare endpointConfig parameter. */
    endpConfig.endpType = (cy_en_usb_endp_type_t)endpType;
    endpConfig.endpDirection = endpDirection;
    endpConfig.valid = valid;
    endpConfig.endpNumber = endpNumber;
    endpConfig.maxPktSize = (uint32_t)maxPktSize;
    endpConfig.isoPkts = isoPkts;
    endpConfig.burstSize = burstSize;
    endpConfig.streamID = maxStream;
    endpConfig.allowNakTillDmaRdy = false;
    endpConfig.interval = interval;
    usbdRetCode = Cy_USB_USBD_EndpConfig(pUsbdCtxt, endpConfig);
    DBG_APP_TRACE("Cy_USB_USBD_EndpConfig: endpType:0x%x endpDirection:0x%x endpNumber:0x%x maxPktSize:0x%x isoPkts:0x%x burstSize:0x%x maxStream:0x%x interval:0x%x\r\n",
                 endpType, endpDirection, endpNumber, maxPktSize, isoPkts, burstSize, maxStream, interval);

    /* Print status of the endpoint configuration to help debug. */
    DBG_APP_TRACE("#ENDPCFG: %d, %d\r\n", endpNumber, usbdRetCode);
    return;
} /* end of function */

/****************************************************************************
* Function Name: Cy_USB_AppSetCfgCallback
******************************************************************************
* Summary:
* Callback function will be invoked by USBD when set configuration is received
*
* \param pAppCtxt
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
void Cy_USB_AppSetCfgCallback(void *pAppCtxt, cy_stc_usb_usbd_ctxt_t *pUsbdCtxt,
                              cy_stc_usb_cal_msg_t *pMsg)
{

    cy_uvc_devconfigured = true;
    cy_stc_usb_app_ctxt_t *pUsbApp;
    uint8_t *pActiveCfg, *pIntfDscr, *pEndpDscr;
    uint8_t index, numOfIntf, numOfEndp;
    cy_en_usb_speed_t devSpeed;

    DBG_APP_INFO("AppSetCfgCbStart\r\n");

    pUsbApp = (cy_stc_usb_app_ctxt_t *)pAppCtxt;
    pUsbApp->devSpeed = Cy_USBD_GetDeviceSpeed(pUsbdCtxt);
    devSpeed = pUsbApp->devSpeed;

    /* Disable optional Low Power Mode transitions. */
    Cy_USBD_LpmDisable(pUsbdCtxt);

    /*
     * Based on type of application as well as how data flows,
     * data wire can be used so initialize datawire.
     */
    Cy_DMA_Enable(pUsbApp->pCpuDw0Base);
    Cy_DMA_Enable(pUsbApp->pCpuDw1Base);

    pActiveCfg = Cy_USB_USBD_GetActiveCfgDscr(pUsbdCtxt);
    if (!pActiveCfg)
    {
        /* Set config should be called when active config value > 0x00. */
        return;
    }
    numOfIntf = Cy_USBD_FindNumOfIntf(pActiveCfg);
    DBG_APP_TRACE("NumOfIntf: %d\r\n", numOfIntf);

    if (numOfIntf == 0x00)
    {
        return;
    }

    for (index = 0x00; index < numOfIntf; index++)
    {
        /* During Set Config command always altSetting 0 will be active. */
        pIntfDscr = Cy_USBD_GetIntfDscr(pUsbdCtxt, index, 0x00);
        if (pIntfDscr == NULL)
        {
            DBG_APP_INFO("pIntfDscrNull\r\n");
            return;
        }

        numOfEndp = Cy_USBD_FindNumOfEndp(pIntfDscr);
        if (numOfEndp == 0x00)
        {
            DBG_APP_INFO("numOfEndp 0\r\n");
            continue;
        }
        DBG_APP_TRACE("NumOfEndp: %d\r\n", numOfEndp);

        pEndpDscr = Cy_USBD_GetEndpDscr(pUsbdCtxt, pIntfDscr);
        while (numOfEndp != 0x00)
        {
            Cy_USB_AppConfigureEndp(pUsbdCtxt, pEndpDscr);
            Cy_USB_AppSetupEndpDmaParams(pAppCtxt, pEndpDscr);
            numOfEndp--;

            if (devSpeed > CY_USBD_USB_DEV_HS)
            {
                pEndpDscr = (pEndpDscr + (*(pEndpDscr + CY_USB_DSCR_OFFSET_LEN)) + 6);
            }
            else
            {
                pEndpDscr = (pEndpDscr + (*(pEndpDscr + CY_USB_DSCR_OFFSET_LEN)));
            }
        }
    }

    if (devSpeed <= CY_USBD_USB_DEV_HS)
    {
        /* Enable the interrupt for the DataWire channel used for video streaming to USBHS BULK-IN endpoint. */
        Cy_USB_AppInitDmaIntr(pUsbApp->uvcInEpNum, CY_USB_ENDP_DIR_IN, Cy_UVC_DataWire_ISR);
    }

    pUsbApp->prevDevState = CY_USB_DEVICE_STATE_CONFIGURED;
    pUsbApp->devState = CY_USB_DEVICE_STATE_CONFIGURED;

#if USB3_LPM_ENABLE
    /* Schedule LPM enable after 1 second. */
    DBG_APP_INFO("Schedule LPM enable\r\n");
    pUsbApp->isLpmEnabled = false;
    pUsbApp->lpmEnableTime = Cy_USBD_GetTimerTick() + 1000;
#endif /* USB3_LPM_ENABLE */

    DBG_APP_INFO("AppSetCfgCbEnd Done\r\n");
    return;
} /* end of function */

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
void Cy_USB_AppBusResetCallback(void *pAppCtxt, cy_stc_usb_usbd_ctxt_t *pUsbdCtxt,
                                cy_stc_usb_cal_msg_t *pMsg)
{
    cy_stc_usb_app_ctxt_t *pUsbApp;

    pUsbApp = (cy_stc_usb_app_ctxt_t *)pAppCtxt;

    DBG_APP_INFO("AppBusResetCallback\r\n");

    /* Stop and destroy the high bandwidth DMA channel if present. To be done before AppInit is called. */
    if (pUsbApp->hbBulkInChannel != NULL)
    {
        DBG_APP_TRACE("HBDMA destroy\r\n");
        Cy_HBDma_Channel_Disable(pUsbApp->hbBulkInChannel);
        Cy_HBDma_Channel_Destroy(pUsbApp->hbBulkInChannel);
        pUsbApp->hbBulkInChannel = NULL;
    }

    /*
     * USBD layer takes care of reseting its own data structure as well as
     * takes care of calling CAL reset APIs. Application needs to take care
     * of reseting its own data structure as well as "device function".
     */
    Cy_USB_AppInit(pUsbApp, pUsbdCtxt, pUsbApp->pCpuDmacBase,
                   pUsbApp->pCpuDw0Base, pUsbApp->pCpuDw1Base,
                   pUsbApp->pHbDmaMgrCtxt);
    pUsbApp->devState = CY_USB_DEVICE_STATE_RESET;
    pUsbApp->prevDevState = CY_USB_DEVICE_STATE_RESET;

    if (pUsbdCtxt->devSpeed >= CY_USBD_USB_DEV_SS_GEN1)
    {
#if USB3_LPM_ENABLE
        DBG_APP_INFO("Disabling LPM\r\n");
        Cy_USBSS_Cal_LPMDisable(pUsbdCtxt->pSsCalCtxt);
#endif /* USB3_LPM_ENABLE */

        /*
         * Toggle the REG_VBUS and PCLK_EN bits in the PHY.TOP_CTRL_0 register
         * when there is a Warm Reset.
         */
        if ((USB32DEV->USB32DEV_LNK.LNK_LTSSM_STATE & USB32DEV_LNK_LTSSM_STATE_LTSSM_STATE_Msk) ==
            CY_USBSS_LNK_STATE_RXDETECT_RES)
        {
            DBG_APP_TRACE("Skip reset PHY on WarmReset\r\n");
        }
    }
    cy_uvc_devconfigured = false;
    cy_uvc_IsApplnActive = false;
    return;
} /* end of function. */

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
void Cy_USB_AppBusResetDoneCallback(void *pAppCtxt,
                                    cy_stc_usb_usbd_ctxt_t *pUsbdCtxt,
                                    cy_stc_usb_cal_msg_t *pMsg)
{
    cy_stc_usb_app_ctxt_t *pUsbApp;

    DBG_APP_INFO("ppBusResetDoneCallback\r\n");

    pUsbApp = (cy_stc_usb_app_ctxt_t *)pAppCtxt;
    pUsbApp->devState = CY_USB_DEVICE_STATE_DEFAULT;
    pUsbApp->prevDevState = pUsbApp->devState;
    return;
} /* end of function. */

extern uint8_t CyFxUSB20DeviceDscr[];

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
void Cy_USB_AppBusSpeedCallback(void *pAppCtxt, cy_stc_usb_usbd_ctxt_t *pUsbdCtxt,
                                cy_stc_usb_cal_msg_t *pMsg)
{
    cy_stc_usb_app_ctxt_t *pUsbApp;

    DBG_APP_TRACE("###BusSpeedCallback\r\n");
    pUsbApp = (cy_stc_usb_app_ctxt_t *)pAppCtxt;
    pUsbApp->devState = CY_USB_DEVICE_STATE_DEFAULT;
    pUsbApp->devSpeed = Cy_USBD_GetDeviceSpeed(pUsbdCtxt);
    Cy_USBD_SetDscr(pUsbApp->pUsbdCtxt, CY_USB_SET_HS_DEVICE_DSCR, 0, (uint8_t *)CyFxUSB20DeviceDscr);
    return;
} /* end of function. */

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
void Cy_USB_AppSetupCallback(void *pAppCtxt, cy_stc_usb_usbd_ctxt_t *pUsbdCtxt,
                             cy_stc_usb_cal_msg_t *pMsg)
{
    cy_stc_usb_app_ctxt_t *pUsbApp;
    pUsbApp = (cy_stc_usb_app_ctxt_t *)pAppCtxt;
    uint8_t bRequest, bReqType;
    uint8_t bType, bTarget, temp;
    uint16_t wValue, wIndex, wLength;
    bool isReqHandled = false;
    cy_en_usbd_ret_code_t retStatus = CY_USBD_STATUS_SUCCESS;
    cy_en_usb_endp_dir_t epDir = CY_USB_ENDP_DIR_INVALID;
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    cy_stc_usbd_app_msg_t xMsg;
    BaseType_t status = 0;

    DBG_APP_TRACE("AppSetupCallback\r\n");

    /* Fast enumeration is used. Only requests addressed to the interface, class,
     * vendor and unknown control requests are received by this function. */

    /* Decode the fields from the setup request. */
    bReqType = pUsbdCtxt->setupReq.bmRequest;
    bType = ((bReqType & CY_USB_CTRL_REQ_TYPE_MASK) >> CY_USB_CTRL_REQ_TYPE_POS);
    bTarget = (bReqType & CY_USB_CTRL_REQ_RECIPENT_OTHERS);
    bRequest = pUsbdCtxt->setupReq.bRequest;
    wValue = pUsbdCtxt->setupReq.wValue;
    wIndex = pUsbdCtxt->setupReq.wIndex;
    wLength = pUsbdCtxt->setupReq.wLength;

    DBG_APP_INFO("bType:0x%x bTarget:0x%x bRequest:0x%x wValue:0x%x wIndex:0x%x wLength:0x%x\r\n",
            bType, bTarget, bRequest, wValue, wIndex, wLength);
    if (bType == CY_USB_CTRL_REQ_STD)
    {
        DBG_APP_INFO("CY_USB_CTRL_REQ_STD\r\n");
        if (bRequest == CY_USB_SC_SET_FEATURE)
        {
            DBG_APP_INFO("CY_USB_SC_SET_FEATURE wInde:0x%x\r\n", wIndex);

            if(wIndex == CY_U3P_USB_EP_DEBUG_CMD_OUT)
            {
                DBG_APP_INFO ("CY_U3P_USB_EP_DEBUG_CMD_OUT \r\n");
                retStatus = Cy_USB_USBD_RecvEndp0Data(pUsbdCtxt, (uint8_t *)SetSelDataBuffer, wLength);
                if (retStatus != CY_USBD_STATUS_SUCCESS)
                {
                    DBG_APP_ERR("RecvEndp0Data failed 0x%x\r\n", retStatus);
                }
                /* Wait until receive DMA transfer has been completed. */
                uint16_t loopCnt = 250u;
                while ((!Cy_USBD_IsEp0ReceiveDone(pUsbdCtxt)) && (loopCnt--)) {
                    Cy_SysLib_DelayUs(10);
                }

                if (!Cy_USBD_IsEp0ReceiveDone(pUsbdCtxt)) {
                    DBG_APP_ERR("SET_CUR data timed out\r\n");
                    Cy_USB_USBD_RetireRecvEndp0Data(pUsbdCtxt);
                    Cy_USB_USBD_EndpSetClearStall(pUsbdCtxt, 0x00, CY_USB_ENDP_DIR_IN, true);
                    return;
                }

                hexdump("SetSelDataBuffer Data:", SetSelDataBuffer, wLength);
                // TODO: lxj process SetSelDataBuffer data


                Cy_USBD_SendAckSetupDataStatusStage(pUsbdCtxt);
                isReqHandled = true;
            }

            /* Function Suspend: ACK the request if the device is in configured state in an USB 3.x connection. */
            if ((bTarget == CY_USB_CTRL_REQ_RECIPENT_INTF) && (wValue == 0))
            {
                DBG_APP_INFO("CY_USB_CTRL_REQ_RECIPENT_INTF\r\n");
                if ((pUsbApp->devSpeed >= CY_USBD_USB_DEV_SS_GEN1) && (cy_uvc_devconfigured))
                    Cy_USBD_SendAckSetupDataStatusStage(pUsbdCtxt);
                else
                    Cy_USB_USBD_EndpSetClearStall(pUsbdCtxt, 0x00, CY_USB_ENDP_DIR_IN, TRUE);

                isReqHandled = true;
            }

            /* SET-FEATURE(EP-HALT) is only supported to facilitate Chapter 9 compliance tests. */
            if ((bTarget == CY_USB_CTRL_REQ_RECIPENT_ENDP) && (wValue == CY_USB_FEATURE_ENDP_HALT))
            {
                DBG_APP_INFO("CY_USB_CTRL_REQ_RECIPENT_ENDP\r\n");
                epDir = ((wIndex & 0x80UL) ? (CY_USB_ENDP_DIR_IN) : (CY_USB_ENDP_DIR_OUT));
                Cy_USB_USBD_EndpSetClearStall(pUsbdCtxt, ((uint32_t)wIndex & 0x7FUL),
                        epDir, true);

                Cy_USBD_SendAckSetupDataStatusStage(pUsbdCtxt);
                isReqHandled = true;
            }

            if ((bTarget == CY_USB_CTRL_REQ_RECIPENT_DEVICE) &&
                    ((wValue == CY_USB_FEATURE_U1_ENABLE) || (wValue == CY_USB_FEATURE_U2_ENABLE))) {
                /* Set U1/U2 enable */
#if USB3_LPM_ENABLE
                if (pUsbApp->isLpmEnabled == false) {
                DBG_APP_INFO("Enabling LPM\r\n");
                pUsbApp->isLpmEnabled = true;
                Cy_USBD_LpmEnable(pUsbdCtxt);
            }
#endif /* USB3_LPM_ENABLE */
                Cy_USBD_SendAckSetupDataStatusStage(pUsbdCtxt);
                isReqHandled = true;
            }
        }

        if (bRequest == CY_USB_SC_CLEAR_FEATURE)
        {
            DBG_APP_INFO("CY_USB_SC_CLEAR_FEATURE\r\n");
            /* Function Suspend: ACK the request if the device is in configured state in an USB 3.x connection. */
            if ((bTarget == CY_USB_CTRL_REQ_RECIPENT_INTF) && (wValue == 0))
            {
                DBG_APP_TRACE("CY_USB_CTRL_REQ_RECIPENT_INTF\r\n");
                if ((pUsbApp->devSpeed >= CY_USBD_USB_DEV_SS_GEN1) && (cy_uvc_devconfigured))
                    Cy_USBD_SendAckSetupDataStatusStage(pUsbdCtxt);
                else
                    Cy_USB_USBD_EndpSetClearStall(pUsbdCtxt, 0x00, CY_USB_ENDP_DIR_IN, TRUE);

                isReqHandled = true;
            }

            if ((bTarget == CY_USB_CTRL_REQ_RECIPENT_ENDP) && (wValue == CY_USB_FEATURE_ENDP_HALT))
            {
                DBG_APP_TRACE("CY_USB_CTRL_REQ_RECIPENT_ENDP && CY_USB_FEATURE_ENDP_HALT\r\n");
                epDir = ((wIndex & 0x80UL) ? (CY_USB_ENDP_DIR_IN) : (CY_USB_ENDP_DIR_OUT));
                if ((epDir == CY_USB_ENDP_DIR_OUT) || ((wIndex & 0x7F) != pUsbApp->uvcInEpNum))
                {
                    if(wIndex == CY_U3P_USB_EP_DEBUG_CMD)
                    {
                        DBG_APP_TRACE ("Clear cmd feature request detected...\r\n");
                        Cy_HBDma_Channel_Reset(pUsbApp->HDebugCmdOutChannel);
                        Cy_USBD_FlushEndp(pUsbdCtxt, wIndex, CY_USB_ENDP_DIR_OUT);
                        Cy_USBD_ResetEndp(pUsbdCtxt, wIndex, CY_USB_ENDP_DIR_OUT, false);
                        Cy_USB_USBD_EndpSetClearStall(pUsbdCtxt, wIndex, CY_USB_ENDP_DIR_OUT, false);

                        Cy_USBD_SendAckSetupDataStatusStage(pUsbdCtxt);
                    } else 
                    {
                       DBG_APP_TRACE("Not UVC Streaming EP\r\n");
                        /* For any EP other than the UVC streaming endpoint, just clear the STALL bit. */
                        Cy_USB_USBD_EndpSetClearStall(pUsbdCtxt, ((uint32_t)wIndex & 0x7FUL),
                                epDir, false);
                        Cy_USBD_SendAckSetupDataStatusStage(pUsbdCtxt); 
                    }

                    
                }
                else
                {
                    DBG_APP_TRACE("UVC Streaming EP - Stop streaming\r\n");
#if LVDS_LB_EN
                    /*
                     * We need to stop the loopback source channel first so that data does not accumulate on the
                     * ingress thread interface after the streaming channel is reset. We want to ensure that the
                     * loopback source is stopped cleanly at the end of a buffer. Since the transfer of each
                     * loopback DMA buffer takes the order of 68 us, we set a flag indicating that no more data
                     * should be committed and then wait for 150 us (more than 2 * 68 us). By this time, it
                     * is guaranteed that the socket will reach an idle state.
                     */
                    pUsbApp->uvcFlowCtrlFlag = false;

                    lvdsLpbkBlocked = true;
                    Cy_SysLib_DelayUs(150);

                    Cy_HBDma_Channel_Reset(&lvdsLbPgmChannel);
                    Cy_HBDma_Channel_Enable(&lvdsLbPgmChannel, 0);
                    lvdsConsCount = 0;
#endif /* LVDS_LB_EN */

                    xMsg.type = CY_USB_UVC_VIDEO_STREAM_STOP_EVENT;
                    xMsg.data[0] = wIndex;
                    status = xQueueSendFromISR(pUsbApp->uvcMsgQueue, &(xMsg), &(xHigherPriorityTaskWoken));
                    ASSERT_NON_BLOCK(pdTRUE == status,status);
                    Cy_USBD_SendACkSetupDataStatusStage(pUsbdCtxt);
                }

                isReqHandled = true;
            }

            if ((bTarget == CY_USB_CTRL_REQ_RECIPENT_DEVICE) &&
                    ((wValue == CY_USB_FEATURE_U1_ENABLE) || (wValue == CY_USB_FEATURE_U2_ENABLE))) {
                /* Set U1/U2 disable. */
#if USB3_LPM_ENABLE
                DBG_APP_INFO("Disabling LPM\r\n");
                pUsbApp->isLpmEnabled  = false;
                pUsbApp->lpmEnableTime = 0;
                Cy_USBD_LpmDisable(pUsbdCtxt);
#endif /* USB3_LPM_ENABLE */
                Cy_USBD_SendAckSetupDataStatusStage(pUsbdCtxt);
                isReqHandled = true;
            }
        }
    }

    if (bType == CY_USB_CTRL_REQ_VENDOR)
    {
        /* Add vendor command handling (if any) */
    }

    /* Check for UVC Class Requests */
    if (bType == CY_USB_CTRL_REQ_CLASS)
    {

        /* In USBSS connection, disable LPM entry for the next 100 ms. */
        if (pUsbApp->devSpeed >= CY_USBD_USB_DEV_SS_GEN1) {
            Cy_USB_App_KeepLinkActive(pUsbApp);
        }

        DBG_APP_TRACE("UVC Class Requests\r\n");
        DBG_APP_TRACE("bType:0x%x bTarget:0x%x bRequest:0x%x wValue:0x%x wIndex:0x%x wLength:0x%x\r\n",
            bType, bTarget, bRequest, wValue, wIndex, wLength);
        /* Handle requests addressed to the Video Control interface. */
        if ((bTarget == CY_USB_CTRL_REQ_RECIPENT_INTF) && (CY_GET_LSB(wIndex) == CY_USB_UVC_INTERFACE_VC))
        {
            DBG_APP_TRACE("CY_USB_CTRL_REQ_RECIPENT_INTF && CY_USB_UVC_INTERFACE_VC\r\n");
            /* Respond to VC_REQUEST_ERROR_CODE_CONTROL and stall every other request as this example does not support
               any of the Video Control features */
            if ((CY_GET_MSB(wIndex) == 0x00) && (wValue == CY_USB_UVC_VC_RQT_ERROR_CODE_CONTROL))
            {
                temp = CY_USB_UVC_RQT_STAT_INVALID_CTRL;
                isReqHandled = true;
                DBG_APP_INFO("UVC_RQT_STAT_INVALID_CTRL\r\n");
                Cy_USB_USBD_SendEndp0Data(pUsbdCtxt, &temp, 0x01);
            }
        }

        /* Handle requests addressed to the Video Streaming interface. */
        if ((bTarget == CY_USB_CTRL_REQ_RECIPENT_INTF) && (CY_GET_LSB(wIndex) == CY_USB_UVC_INTERFACE_VS))
        {
            isReqHandled = true;
            DBG_APP_TRACE("CY_USB_CTRL_REQ_RECIPENT_INTF && CY_USB_UVC_INTERFACE_VS\r\n");
            switch (wValue)
            {

            case CY_USB_UVC_VS_PROBE_CONTROL:
            case CY_USB_UVC_VS_COMMIT_CONTROL:
            {
                switch (bRequest)
                {
                case CY_USB_UVC_GET_INFO_REQ:
                    DBG_APP_TRACE("UVC_GET_INFO_REQ\r\n");
                    Ep0TestBuffer[0] = 3; /* GET/SET requests are supported. */
                    Cy_USB_USBD_SendEndp0Data(pUsbdCtxt, (uint8_t *)Ep0TestBuffer, 0x01);
                    break;

                case CY_USB_UVC_GET_LEN_REQ:
                    DBG_APP_TRACE("UVC_GET_LEN_REQ\r\n");
                    Ep0TestBuffer[0] = CY_USB_UVC_MAX_PROBE_SETTING;
                    Cy_USB_USBD_SendEndp0Data(pUsbdCtxt, (uint8_t *)Ep0TestBuffer, 0x01);
                    break;

                /* We only have one functional setting. Keep returning the same as current, default
                 * minimum and maximum. */
                case CY_USB_UVC_GET_CUR_REQ:
                case CY_USB_UVC_GET_DEF_REQ:
                case CY_USB_UVC_GET_MIN_REQ:
                case CY_USB_UVC_GET_MAX_REQ:
                    DBG_APP_TRACE("UVC_GET_CUR_DEF_MIN_MAX_REQ:%x \r\n", bRequest);

                    /* Handle GET request from task. */
                    xMsg.type    = CY_USB_UVC_DEVICE_GET_CUR_RQT;
                    xMsg.data[0] = wLength;
                    xMsg.data[1] = wValue;
                    xQueueSendFromISR(pUsbApp->uvcMsgQueue, &(xMsg), &(xHigherPriorityTaskWoken));
                    isReqHandled = true;
                    break;

                case CY_USB_UVC_SET_CUR_REQ:
                    /* Since this request has OUT data, it should be handled in task context. */
                    xMsg.type    = CY_USB_UVC_DEVICE_SET_CUR_RQT;
                    xMsg.data[0] = wLength;
                    xMsg.data[1] = wValue;
                    xQueueSendFromISR(pUsbApp->uvcMsgQueue, &(xMsg), &(xHigherPriorityTaskWoken));
                    isReqHandled = true;
                    break;

                default:
                    isReqHandled = false;
                    break;
                }
            }
            break;

            default:
                isReqHandled = false;
                break;
            }
        }

        /* Don't try to stall the endpoint if we have already attempted data transfer. */

        // add by lxj
        if ((bTarget == CY_USB_CTRL_REQ_RECIPENT_INTF) && (CY_GET_LSB(wIndex) == CY_U3P_USB_EP_DEBUG_CMD))
        {
			cy_en_hbdma_mgr_status_t dmaStatus;
            if ((CY_GET_MSB(wIndex) == 0x00) && (wValue == CY_USB_UVC_VC_RQT_ERROR_CODE_CONTROL))
            {
                DBG_APP_INFO("Debug CMD OUT Request\r\n");
                
                // connect to UVC processing task
                xMsg.type    = CY_USB_UVC_DEVICE_SET_CUR_RQT;
                xMsg.data[0] = wLength;
                xMsg.data[1] = wValue;
                xQueueSendFromISR(pUsbApp->uvcMsgQueue, &(xMsg), &(xHigherPriorityTaskWoken));

                isReqHandled = true;
            }
        }
        
    }

    DBG_APP_TRACE("bRequest:%d wLength=%d\r\n", bRequest, wLength);
    /* SET_SEL request is supposed to have an OUT data phase of 6 bytes. */
    if ((bRequest == CY_USB_SC_SET_SEL) && (wLength == 6))
    {
        /* SET_SEL request is only received in USBSS case and the Cy_USB_USBD_RecvEndp0Data is blocking. */
        retStatus = Cy_USB_USBD_RecvEndp0Data(pUsbdCtxt, (uint8_t *)SetSelDataBuffer, wLength);
        DBG_APP_INFO("SET_SEL: EP0 recv stat = %d, Data=%x:%x\r\n",
                retStatus, SetSelDataBuffer[0], SetSelDataBuffer[1]);
        isReqHandled = true;
    }

    // add by lxj fix uvc get descriptor stall
    if(bRequest == CY_USB_SC_GET_DESCRIPTOR)
    {
        DBG_APP_INFO("GET_DESCRIPTOR Request\r\n");
        isReqHandled = true;
    }

    /*
     * If Request is not handled by the callback, Stall the command.
     */
    if (!isReqHandled)
    {
        DBG_APP_TRACE("### AppSetupCallback: Stalling EP0 for bReq=%x\r\n", bRequest);
        Cy_USB_USBD_EndpSetClearStall(pUsbdCtxt, 0x00,
                                      CY_USB_ENDP_DIR_IN, TRUE);
    }
} /* end of function. */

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
void Cy_USB_AppSuspendCallback(void *pAppCtxt, cy_stc_usb_usbd_ctxt_t *pUsbdCtxt,
                               cy_stc_usb_cal_msg_t *pMsg)
{
    cy_stc_usb_app_ctxt_t *pUsbApp;

    pUsbApp = (cy_stc_usb_app_ctxt_t *)pAppCtxt;
    pUsbApp->prevDevState = pUsbApp->devState;
    pUsbApp->devState = CY_USB_DEVICE_STATE_SUSPEND;
} /* end of function. */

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
void Cy_USB_AppResumeCallback(void *pAppCtxt, cy_stc_usb_usbd_ctxt_t *pUsbdCtxt,
                              cy_stc_usb_cal_msg_t *pMsg)
{
    cy_stc_usb_app_ctxt_t *pUsbApp;
    cy_en_usb_device_state_t tempState;

    pUsbApp = (cy_stc_usb_app_ctxt_t *)pAppCtxt;

    tempState = pUsbApp->devState;
    pUsbApp->devState = pUsbApp->prevDevState;
    pUsbApp->prevDevState = tempState;
    return;
} /* end of function. */

/*******************************************************************************
* Function name: Cy_USB_AppSetIntfCallback
****************************************************************************//**
*
* Callback function will be invoked by USBD when SET_INTERFACE is  received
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
void Cy_USB_AppSetIntfCallback(void *pAppCtxt, cy_stc_usb_usbd_ctxt_t *pUsbdCtxt,
                               cy_stc_usb_cal_msg_t *pMsg)
{
    cy_stc_usb_setup_req_t *pSetupReq;
    uint8_t intfNum, altSetting;

    DBG_APP_TRACE("AppSetIntfCallback Start\r\n");
    pSetupReq  = &(pUsbdCtxt->setupReq);
    intfNum    = pSetupReq->wIndex;
    altSetting = pSetupReq->wValue;
#if CY_AUDIO_ENABLE
    if (intfNum == UAC_STREAM_INTF_NUM) {
        Cy_UAC_AppSetIntfHandler((cy_stc_usb_app_ctxt_t *)pAppCtxt, altSetting);
        return;
    }
#endif /* CY_AUDIO_ENABLE */
    /* Interface does not support multiple alternate settings: Stall the SET_INTERFACE request. */
    DBG_APP_INFO("SetIntf(%d) on interface %d: Stalled\r\n", altSetting, intfNum);
    Cy_USB_USBD_EndpSetClearStall(pUsbdCtxt, 0x00, CY_USB_ENDP_DIR_IN, true);
    DBG_APP_INFO("AppSetIntfCallback done\r\n");
} /* end of function. */

/*******************************************************************************
* Function name: Cy_USB_AppZlpCallback
****************************************************************************//**
*
* This Function will be called by USBD layer when ZLP message comes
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
void Cy_USB_AppZlpCallback(void *pUsbApp, cy_stc_usb_usbd_ctxt_t *pUsbdCtxt,
                           cy_stc_usb_cal_msg_t *pMsg)
{
    DBG_APP_INFO("AppZlpCb\r\n");

    return;
} /* end of function. */

/*******************************************************************************
* Function name: Cy_USB_AppL1SleepCallback
****************************************************************************//**
*
* This Function will be called by USBD layer when L1 Sleep message comes.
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
void Cy_USB_AppL1SleepCallback(void *pUsbApp, cy_stc_usb_usbd_ctxt_t *pUsbdCtxt,
                               cy_stc_usb_cal_msg_t *pMsg)
{
    DBG_APP_INFO("AppL1SleepCb\r\n");
    return;
} /* end of function. */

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
void Cy_USB_AppL1ResumeCallback(void *pUsbApp, cy_stc_usb_usbd_ctxt_t *pUsbdCtxt,
                                cy_stc_usb_cal_msg_t *pMsg)
{
    DBG_APP_INFO("AppL1ResumeCb\r\n");
    return;
} /* end of function. */

/*******************************************************************************
* Function name: Cy_USB_AppSlpCallback
****************************************************************************//**
*
* This Function will be called by USBD layer when SLP message comes.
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
void Cy_USB_AppSlpCallback(void *pUsbApp, cy_stc_usb_usbd_ctxt_t *pUsbdCtxt,
                           cy_stc_usb_cal_msg_t *pMsg)
{
    DBG_APP_INFO("AppSlpCb\r\n");
    return;
} /* end of function. */

/*******************************************************************************
* Function name: Cy_USB_AppSetFeatureCallback
****************************************************************************//**
*
* This Function will be called by USBD layer when set feature message comes.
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
void Cy_USB_AppSetFeatureCallback(void *pUsbApp, cy_stc_usb_usbd_ctxt_t *pUsbdCtxt,
                                  cy_stc_usb_cal_msg_t *pMsg)
{
    DBG_APP_INFO("AppSetFeatureCb\r\n");
    return;
} /* end of function. */

/*******************************************************************************
* Function name: Cy_USB_AppClearFeatureCallback
****************************************************************************//**
*
* This Function will be called by USBD layer when clear feature message comes.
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
void Cy_USB_AppClearFeatureCallback(void *pUsbApp,
                                    cy_stc_usb_usbd_ctxt_t *pUsbdCtxt,
                                    cy_stc_usb_cal_msg_t *pMsg)
{
    DBG_APP_INFO("AppClearFeatureCb\r\n");
    return;
} /* end of function. */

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
void Cy_USB_AppQueueWrite(cy_stc_usb_app_ctxt_t *pAppCtxt, uint8_t endpNumber,
                          uint8_t *pBuffer, uint16_t dataSize)
{
    cy_stc_app_endp_dma_set_t *dmaset_p;

    /* Null pointer checks. */
    if ((pAppCtxt == NULL) || (pAppCtxt->pUsbdCtxt == NULL) ||
            (pAppCtxt->pCpuDw1Base == NULL) || (pBuffer == NULL)) {
        DBG_APP_ERR("QueueWrite Err0\r\n");
        return;
    }

    /*
     * Verify that the selected endpoint is valid and the dataSize
     * is non-zero.
     */
    dmaset_p = &(pAppCtxt->endpInDma[endpNumber]);
    if ((dmaset_p->valid == 0) || (dataSize == 0)) {
        DBG_APP_ERR("QueueWrite Err1\r\n");
        return;
    }

    Cy_USBHS_App_QueueWrite(dmaset_p, pBuffer, dataSize);
} /* end of function */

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
void Cy_USB_AppInitDmaIntr(uint32_t endpNumber, cy_en_usb_endp_dir_t endpDirection,
                           cy_israddress userIsr)
{
    cy_stc_sysint_t intrCfg;
    if ((endpNumber > 0) && (endpNumber < CY_USB_MAX_ENDP_NUMBER))
    {
#if (!CY_CPU_CORTEX_M4)
        intrCfg.intrPriority = 3;
        intrCfg.intrSrc = NvicMux7_IRQn;
        if (endpDirection == CY_USB_ENDP_DIR_IN)
        {
            /* DW1 channels 0 onwards are used for IN endpoints. */
            intrCfg.cm0pSrc = (cy_en_intr_t)(cpuss_interrupts_dw1_0_IRQn + endpNumber);
        }
        else
        {
            /* DW0 channels 0 onwards are used for OUT endpoints. */
            intrCfg.cm0pSrc = (cy_en_intr_t)(cpuss_interrupts_dw0_0_IRQn + endpNumber);
        }
#else
        intrCfg.intrPriority = 5;
        if (endpDirection == CY_USB_ENDP_DIR_IN)
        {
            /* DW1 channels 0 onwards are used for IN endpoints. */
            intrCfg.intrSrc =
                (IRQn_Type)(cpuss_interrupts_dw1_0_IRQn + endpNumber);
        }
        else
        {
            /* DW0 channels 0 onwards are used for OUT endpoints. */
            intrCfg.intrSrc =
                (IRQn_Type)(cpuss_interrupts_dw0_0_IRQn + endpNumber);
        }
#endif /* (!CY_CPU_CORTEX_M4) */

        if (userIsr != NULL)
        {
            /* If an ISR is provided, register it and enable the interrupt. */
            Cy_SysInt_Init(&intrCfg, userIsr);
            NVIC_EnableIRQ(intrCfg.intrSrc);
        }
        else
        {
            /* ISR is NULL. Disable the interrupt. */
            NVIC_DisableIRQ(intrCfg.intrSrc);
        }
    }
} /* end of function. */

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
void Cy_USB_AppClearDmaInterrupt(cy_stc_usb_app_ctxt_t *pAppCtxt,
                                 uint32_t endpNumber, cy_en_usb_endp_dir_t endpDirection)
{
    if ((pAppCtxt != NULL) && (endpNumber > 0) &&
            (endpNumber < CY_USB_MAX_ENDP_NUMBER)) {
        if (endpDirection == CY_USB_ENDP_DIR_IN) {
            Cy_USBHS_App_ClearDmaInterrupt(&(pAppCtxt->endpInDma[endpNumber]));
        } else  {
            Cy_USBHS_App_ClearDmaInterrupt(&(pAppCtxt->endpOutDma[endpNumber]));
        }
    }
} /* end of function. */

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
void Cy_CheckStatus(const char *function, uint32_t line, uint8_t condition, uint32_t value, uint8_t isBlocking)
{
    if (!condition)
    {
        /* Application failed with the error code status */
        Cy_Debug_AddToLog(1, RED);
        Cy_Debug_AddToLog(1, "Function %s failed at line %d with status = 0x%x\r\n", function, line, value);
        Cy_Debug_AddToLog(1, COLOR_RESET);
        if (isBlocking)
        {
            /* Loop indefinitely */
            for (;;)
            {
            }
        }
    }
}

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
void Cy_CheckStatusAndHandleFailure(const char *function, uint32_t line, uint8_t condition, uint32_t value, uint8_t isBlocking, void (*failureHandler)(void))
{
    if (!condition)
    {
        /* Application failed with the error code status */
        Cy_Debug_AddToLog(1, RED);
        Cy_Debug_AddToLog(1, "Function %s failed at line %d with status = 0x%x\r\n", function, line, value);
        Cy_Debug_AddToLog(1, COLOR_RESET);

        if(failureHandler != NULL)
        {
            (*failureHandler)();
        }
        if (isBlocking)
        {
            /* Loop indefinitely */
            for (;;)
            {
            }
        }
    }
}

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
void Cy_FailHandler(void)
{
    DBG_APP_ERR("Reset Done\r\n");
}

/*[]*/

