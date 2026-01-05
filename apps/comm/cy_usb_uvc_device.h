/***************************************************************************//**
* \file cy_usb_uvc_device.h
* \version 1.0
*
* Defines the constants and messages used in the FX20 USB Video Class
* implementation.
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

#ifndef _CY_USB_UVC_DEVICE_H_
#define _CY_USB_UVC_DEVICE_H_

#include "cy_hbdma.h"
#include "cy_hbdma_mgr.h"

#if defined(__cplusplus)
extern "C" {
#endif

/* Enable LVDS link loopback feature so that colorbar pattern is generated within FX20 device. */
/* TODO: LAB2-1: Change LINK_LOOPBACK_EN to 0 to disable link loopback and use FPGA as LVDS transmitter. */
#define LINK_LOOPBACK_EN                (0)

#if LINK_LOOPBACK_EN
  #define LVDS_LB_EN              (1)           /* Enable link loopback configuration. */
  #define FPGA_ENABLE             (0)           /* Disable FPGA initialization and configuration. */
  #define FPGA_ADDS_HEADER        (0)           /* Since FPGA is disabled, disable pre-added header as well. */
#else
  #define LVDS_LB_EN              (0)           /* Disable link loopback configuration. */
  #define FPGA_ENABLE             (1)           /* Enable FPGA initialization and configuration. */

  /* TODO: LAB3-1: Set FPGA_ADDS_HEADER to 1 to enable pre-addition of UVC header by FPGA. */
  #define FPGA_ADDS_HEADER        (0)           /* Header is added by firmware. */

  #if FPGA_ADDS_HEADER
    /* TODO: LAB5-1: Set INMD_EN to 1 to enable INMD feature to add UVC header. */
    #define INMD_EN               (0)
  #endif /* FPGA_ADDS_HEADER */
#endif /* LINK_LOOPBACK_EN */

/* This header file comprises of the UVC application constants and
 * the video frame configurations */

#define CY_USB_UVC_DEVICE_MSG_ZLP_IN               (0x06)
#define CY_USB_UVC_DEVICE_MSG_SLP_IN               (0x07)
#define CY_USB_UVC_DEVICE_MSG_ZLP_OUT              (0x08)
#define CY_USB_UVC_DEVICE_MSG_SLP_OUT              (0x09)

#define CY_USB_UVC_DEVICE_MSG_L1_SLEEP             (0x0A)
#define CY_USB_UVC_DEVICE_MSG_L1_RESUME            (0x0B)

#define CY_USB_UVC_DEVICE_SET_FEATURE              (0x0C)
#define CY_USB_UVC_DEVICE_CLEAR_FEATURE            (0x0D)

#define CY_USB_UVC_VBUS_CHANGE_INTR                (0x0E)
#define CY_USB_UVC_VBUS_CHANGE_DEBOUNCED           (0x0F)
#define CY_USB_UVC_VIDEO_STREAMING_START           (0x10)
#define CY_USB_UVC_DEVICE_SET_CUR_RQT              (0x11)
#define CY_USB_UVC_DEVICE_GET_CUR_RQT              (0x12)
#define CY_USB_UVC_VIDEO_STREAM_STOP_EVENT         (0x16)
#define CY_USB_PRINT_FPS                           (0x17)

#define CY_USB_UVC_DEVICE_MSG_QUEUE_SIZE           (16)
#define CY_USB_UVC_DEVICE_MSG_SIZE                 (sizeof (cy_stc_usbd_app_msg_t))
/* UVC descriptor types */
#define CY_USB_INTF_ASSN_DSCR_TYPE                 (11)        /* Interface association descriptor type. */
#define CY_USB_EP_BULK_VIDEO_PKT_SIZE              (0x400)     /* UVC video streaming endpoint packet Size */
#define CY_USB_EP_BULK_VIDEO_PKTS_COUNT            (0x01)      /* UVC video streaming endpoint packet Count */

#define CY_USB_UVC_STREAM_BUF_SIZE_HS              (4096)

#if LVDS_LB_EN
#define CY_USB_UVC_STREAM_BUF_SIZE                 (61472)     /* UVC Buffer size  */
#else
#define CY_USB_UVC_STREAM_BUF_SIZE                 (64512)     /* UVC Buffer size  */
#endif

#define CY_USB_UVC_STREAM_BUF_COUNT                (3)         /* UVC Buffer count */
#define CY_USB_UVC_MAX_HEADER                      (0)        /* Maximum number of header bytes in UVC */
#define CY_USB_UVC_HEADER_DEFAULT_BFH              (0x8C)      /* Default BFH(Bit Field Header) for the UVC Header */

#define CY_USB_UVC_MAX_PROBE_SETTING               (34)        /* Maximum number of bytes in Probe Control */
#define CY_USB_UVC_MAX_PROBE_SETTING_ALIGNED       (64)        /* Maximum number of bytes in Probe Control aligned to 4 byte */

#define CY_USB_UVC_HEADER_FRAME                    (0)                     /* Normal frame indication */
#define CY_USB_UVC_HEADER_EOF                      (uint8_t)(1 << 1)       /* End of frame indication */
#define CY_USB_UVC_HEADER_FRAME_ID                 (uint8_t)(1 << 0)       /* Frame ID toggle bit */

#define CY_USB_UVC_INTERFACE_VC                    (0)                     /* Video Control interface id. */
#define CY_USB_UVC_INTERFACE_VS                    (1)                     /* Video Streaming interface id. */

#define CY_U3P_USB_CONFIG_DESCR            (0x02)
#define CY_U3P_USB_INTRFC_DESCR            (0x04)
#define CY_U3P_USB_ENDPNT_DESCR            (0x05)
#define CY_U3P_SS_EP_COMPN_DESCR           (0x30)

#define CY_U3P_USB_EP_ISO                  (0x01)  /* Isochronous endpoint */
#define CY_U3P_USB_EP_BULK                 (0x02)  /* Bulk endpoint */
#define CY_U3P_USB_EP_CMD                  (0x04)  /* Command endpoint */

#define CY_FX_EP_IN_TYPE                   (0x80)  /* IN endpoint */

// Stream -- EP3
#define CY_U3P_USB_EP_STREAM               (0x03)
#define CY_U3P_USB_EP_STREAM_OUT           (CY_U3P_USB_EP_STREAM)
#define CY_U3P_USB_EP_STREAM_IN            (CY_FX_EP_IN_TYPE | CY_U3P_USB_EP_STREAM_OUT)

// CMD -- EP4
#define CY_U3P_USB_EP_DEBUG_CMD                  (0x04)
#define CY_U3P_USB_EP_DEBUG_CMD_OUT              (CY_U3P_USB_EP_DEBUG_CMD)
#define CY_U3P_USB_EP_DEBUG_CMD_IN               (CY_FX_EP_IN_TYPE | CY_U3P_USB_EP_DEBUG_CMD_OUT)

// FPGA_UPGRADE -- EP5
#define CY_FX_EP_FPGA_UPGRADE_ENABLED

#if defined(CY_FX_EP_FPGA_UPGRADE_ENABLED)
#define CY_U3P_USB_EP_FPGA_UPGRADE         (0x05)
#define CY_U3P_USB_EP_FPGA_UPGRADE_OUT     (CY_U3P_USB_EP_FPGA_UPGRADE)
#define CY_U3P_USB_EP_FPGA_UPGRADE_IN      (CY_FX_EP_IN_TYPE | CY_U3P_USB_EP_FPGA_UPGRADE_OUT)
#endif

#define CY_USB_UVC_SET_REQ_TYPE                    (uint8_t)(0x21)         /* UVC interface SET request type */
#define CY_USB_UVC_GET_REQ_TYPE                    (uint8_t)(0xA1)         /* UVC Interface GET request type */
#define CY_USB_UVC_GET_CUR_REQ                     (uint8_t)(0x81)         /* UVC GET_CUR request */
#define CY_USB_UVC_SET_CUR_REQ                     (uint8_t)(0x01)         /* UVC SET_CUR request */
#define CY_USB_UVC_GET_MIN_REQ                     (uint8_t)(0x82)         /* UVC GET_MIN request */
#define CY_USB_UVC_GET_MAX_REQ                     (uint8_t)(0x83)         /* UVC GET_MAX request */
#define CY_USB_UVC_GET_RES_REQ                     (uint8_t)(0x84)         /* UVC GET_RES Request */
#define CY_USB_UVC_GET_LEN_REQ                     (uint8_t)(0x85)         /* UVC GET_LEN Request */
#define CY_USB_UVC_GET_INFO_REQ                    (uint8_t)(0x86)         /* UVC GET_INFO Request */
#define CY_USB_UVC_GET_DEF_REQ                     (uint8_t)(0x87)         /* UVC GET_DEF request */

#define CY_USB_UVC_VS_PROBE_CONTROL                (0x0100)                /* Control selector for VS_PROBE_CONTROL. */
#define CY_USB_UVC_VS_COMMIT_CONTROL               (0x0200)                /* Control selector for VS_COMMIT_CONTROL. */

#define CY_USB_UVC_VC_RQT_ERROR_CODE_CONTROL       (0x0200)
#define CY_USB_UVC_RQT_STAT_INVALID_CTRL           (0x06)

#define CY_GET_LSB(w)                              ((uint8_t)((w) & UINT8_MAX))
#define CY_GET_MSB(w)                              ((uint8_t)((w) >> 8))

#define CY_PIXEL_SIZE_BITS                         (16)

#define CY_PIXEL_SIZE_BYTES                        (CY_PIXEL_SIZE_BITS/8)
#define CY_USB_UVC_SS_4K_FRAME_INDEX               (2)
#define CY_USB_UVC_SS_1080P_FRAME_INDEX            (1)
#define CY_USB_UVC_SS_480P_FRAME_INDEX             (3)

#define FPS_65                                     (65)
#define FPS_65_NS                                  (153846)

#define FPS_15                                     (15)
#define FPS_15_NS                                  (666666)

// #define FPS_120                                    (120)
// #define FPS_120_NS                                 (83333)

// 实测36左右
// #define FPS_120                                    (35)
// #define FPS_120_NS                                 (285714)  // 35FPS 测试使用 

// 实测126左右
// #define FPS_120                                    (120)
// #define FPS_120_NS                                 (83333)  // 800FPS 测试使用

// 240实测 63
#define FPS_120                                    (240)
#define FPS_120_NS                                 (41667)  // 240FPS 测试使用

// // 400实测
// #define FPS_120                                    (400)
// #define FPS_120_NS                                 (25000)  // 400FPS 测试使用



#define CY_UVC_4K_WIDTH                            (3840)
#define CY_UVC_4K_HEIGHT                           (2160)
#define CY_UVC_4K_FRAME_SIZE                       (CY_UVC_4K_WIDTH * CY_UVC_4K_HEIGHT * CY_PIXEL_SIZE_BYTES)
#define CY_UVC_4K_BIT_RATE                         ((uint16_t)(CY_UVC_4K_WIDTH) * (uint32_t)(CY_UVC_4K_HEIGHT) * (uint8_t)(8) * (uint16_t)(FPS_65))

#define CY_UVC_1080P_WIDTH                         (1920)
#define CY_UVC_1080P_HEIGHT                        (1080)
#define CY_UVC_1080P_FRAME_SIZE                    (CY_UVC_1080P_WIDTH * CY_UVC_1080P_HEIGHT * CY_PIXEL_SIZE_BYTES)
#define CY_UVC_1080P_BIT_RATE                      ((uint16_t)(CY_UVC_1080P_FRAME_SIZE) * (uint8_t)(8) * (uint16_t)(FPS_65))

#define CY_UVC_480P_WIDTH                         (640)
#define CY_UVC_480P_HEIGHT                        (480)
#define CY_UVC_480P_FRAME_SIZE                    (CY_UVC_480P_WIDTH * CY_UVC_480P_HEIGHT * CY_PIXEL_SIZE_BYTES)
#define CY_UVC_480P_BIT_RATE                      ((uint16_t)(CY_UVC_480P_FRAME_SIZE) * (uint8_t)(8) * (uint16_t)(FPS_120))

#define CY_USB_UVC_SS_VGA_FRAME_INDEX              (3)
#define CY_UVC_VGA_WIDTH                           (640)
#define CY_UVC_VGA_HEIGHT                          (480)
#define CY_UVC_VGA_FRAME_SIZE                      (CY_UVC_VGA_WIDTH * CY_UVC_VGA_HEIGHT * CY_PIXEL_SIZE_BYTES)
#define CY_UVC_VGA_BIT_RATE                        ((uint16_t)(CY_UVC_VGA_FRAME_SIZE) * (uint8_t)(8) * (uint16_t)(FPS_15))

#if LVDS_LB_EN
#define CY_USB_FULL_BUFFER_NO_640_480              (9)     /* (640*480*2 )/((61472)-32) = 10 -1 (last buffer) = 9 */
#define CY_USB_NO_BYTE_LAST_BUFFER_640_480         (61440)

#define CY_USB_FULL_BUFFER_NO_1920_1080            (67)     /*(1920*1080*2 )/((61472)-32) = 68 -1 (last buffer) = 67 */
#define CY_USB_NO_BYTE_LAST_BUFFER_1920_1080       (30720)

#define CY_USB_FULL_BUFFER_NO_3840_2160            (269)    /* (3840*2160*2) / ( 61472 -32 ) = 270 -1 = 269 */
#define CY_USB_NO_BYTE_LAST_BUFFER_3840_2160       (61440)  /* Last full buffer with EOP */

#else
#define CY_USB_FULL_BUFFER_NO_640_480              (((CY_UVC_VGA_FRAME_SIZE)/(CY_USB_UVC_STREAM_BUF_SIZE_HS-CY_USB_UVC_MAX_HEADER)))
#define CY_USB_NO_BYTE_LAST_BUFFER_640_480         (uint16_t)((CY_UVC_VGA_WIDTH * CY_UVC_VGA_HEIGHT * CY_PIXEL_SIZE_BYTES) - ((CY_USB_UVC_STREAM_BUF_SIZE_HS-CY_USB_UVC_MAX_HEADER)*CY_USB_FULL_BUFFER_NO_640_480))


#define CY_USB_FULL_BUFFER_NO_1920_1080             (((CY_UVC_1080P_FRAME_SIZE)/(CY_USB_UVC_STREAM_BUF_SIZE-CY_USB_UVC_MAX_HEADER)))
#define CY_USB_NO_BYTE_LAST_BUFFER_1920_1080        (uint16_t)((CY_UVC_1080P_WIDTH*CY_UVC_1080P_HEIGHT*CY_PIXEL_SIZE_BYTES) - ((CY_USB_UVC_STREAM_BUF_SIZE-CY_USB_UVC_MAX_HEADER)*CY_USB_FULL_BUFFER_NO_1920_1080))

#define CY_USB_FULL_BUFFER_NO_3840_2160            (((CY_UVC_4K_FRAME_SIZE)/(CY_USB_UVC_STREAM_BUF_SIZE-CY_USB_UVC_MAX_HEADER)))
#define CY_USB_NO_BYTE_LAST_BUFFER_3840_2160       (uint16_t)((CY_UVC_4K_WIDTH*CY_UVC_4K_HEIGHT*CY_PIXEL_SIZE_BYTES) - ((CY_USB_UVC_STREAM_BUF_SIZE-CY_USB_UVC_MAX_HEADER)*CY_USB_FULL_BUFFER_NO_3840_2160))  /* Last full buffer with EOP */
#endif /*LVDS_LB_EN*/

#define CY_USB_FULL_BUFFER_NO_SS_640_480            (((CY_UVC_480P_FRAME_SIZE)/(CY_USB_UVC_STREAM_BUF_SIZE-CY_USB_UVC_MAX_HEADER)))
#define CY_USB_NO_BYTE_LAST_BUFFER_SS_640_480       (uint16_t)((CY_UVC_480P_WIDTH*CY_UVC_480P_HEIGHT*CY_PIXEL_SIZE_BYTES) - ((CY_USB_UVC_STREAM_BUF_SIZE-CY_USB_UVC_MAX_HEADER)*CY_USB_FULL_BUFFER_NO_SS_640_480))


#define USB3_DESC_ATTRIBUTES __attribute__ ((section(".descSection"), used)) __attribute__ ((aligned (32)))
#define HBDMA_BUF_ATTRIBUTES __attribute__ ((section(".hbBufSection"), used)) __attribute__ ((aligned (32)))

#define UVC_STREAM_ENDPOINT                        (0x03)          /* IN endpoint used for UVC video stream. */
#define UVC_CONTROL_ENDPOINT                       (0x02)          /* IN endpoint used for UVC control interface. */

#define UVC_CONTROL_INTF_NUM                       (0x00)          /* Index of UVC control interface. */
#define UVC_STREAM_INTF_NUM                        (0x01)          /* Index of UVC streaming interface. */

#define CY_USB_UVC_HS_VGA_FRAME_INDEX              (1)

#define CY_USB_UVC_PROBE_CONTROL_UPDATE_SIZE       (6) /* Format Index, Frame Index and Frame interval */

#define CY_USB_FULL_FRAME_SIZE_4K                   ((CY_UVC_4K_FRAME_SIZE) + CY_USB_UVC_MAX_HEADER)
#define CY_USB_FULL_FRAME_SIZE_1080P                ((CY_UVC_1080P_FRAME_SIZE) + CY_USB_UVC_MAX_HEADER)
#define CY_USB_FULL_FRAME_SIZE_VGA                  ((CY_UVC_VGA_FRAME_SIZE) + CY_USB_UVC_MAX_HEADER)
#define CY_USB_FULL_FRAME_SIZE_480P                 ((CY_UVC_480P_FRAME_SIZE) + CY_USB_UVC_MAX_HEADER)


#if defined(__cplusplus)
}
#endif

#endif /* _CY_USB_UVC_DEVICE_H_ */

/* End of File */

