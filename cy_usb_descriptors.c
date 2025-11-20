/***************************************************************************//**
* \file cy_usb_descriptors.c
* \version 1.0
*
* Defines the USB descriptors used in the FX10/FX20 USB Device Class implementation.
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

#include "cy_pdl.h"
#include "cy_usb_uvc_device.h"
#include "cy_usb_common.h"
#include "cy_usbhs_cal_drv.h"
#include "cy_usb_usbd.h"
#include "cy_usb_app.h"

/* TODO: LAB1-1: Change frame count to 2 to add 4K video resolution. */
#define CY_UVC_FRAME_COUNT                    (3)

#define CY_USB_UVC_STREAM_DSCR_LEN            (0xE + 0x1B + (0x1E * CY_UVC_FRAME_COUNT))
#define CY_USB_SS_CONFIG_DSCR_LEN               \
    (0x9 + 0x8 + 0x9 + 0xD + 0x12 + 0xD + 0x1C + 0x09 + 0x07 + 0x06 + 0x05 + 0x09 + CY_USB_UVC_STREAM_DSCR_LEN + \
     0x07 + 0x06 + CY_AUDIO_INTERFACE_LENGTH_SS)
#define CY_USB_HS_CONFIG_DSCR_LEN               \
    (0x9 + 0x8 + 0x9 + 0xD + 0x12 + 0xD + 0x1C + 0x09 + 0x07 + 0x05 + 0x09 + 0xE + 0x1B + (0x1E * 1) + 0x07+ CY_AUDIO_INTERFACE_LENGTH_HS)

#define CY_NUM_INTERFACES_UVC				  (2)
#define CY_NUM_INTERFACES					  (CY_NUM_INTERFACES_UVC + CY_NUM_INTERFACES_UAC)

/* Standard device descriptor for USB 3.2 */
USB3_DESC_ATTRIBUTES uint8_t CyFxUSB30DeviceDscr[18];

#define CY_U3P_USB_DEVICE_DESCR           (0x01)
const uint8_t Usb3DeviceDscr[] = {
    0x12,                           /* Descriptor Size */
    CY_U3P_USB_DEVICE_DESCR,        /* Device Descriptor Type */
    0x10,0x03,                      /* USB 3.10 */
    0xEF,                           /* Device Class */
    0x02,                           /* Device Sub-class */
    0x01,                           /* Device protocol */
    0x09,                           /* Maxpacket size for EP0 : 2^9 Bytes */
    0xB4,0x04,                      /* Vendor ID */
    0xF1,0x00,                      /* Product ID */
    //0xAB,0xAB,                      /* Vendor ID */
    //0x01,0x00,                      /* Product ID */
    0x00,0x00,                      /* Device release number */
    0x01,                           /* Manufacture string index */
    0x02,                           /* Product string index */
    0x03,                           /* Serial number string index */
    0x01                            /* Number of configurations */
};

/* Standard device descriptor */
USB3_DESC_ATTRIBUTES uint8_t CyFxUSB20DeviceDscr[18];

const uint8_t Usb2DeviceDscr[] = {
    0x12,                           /* Descriptor size */
    0x01,                           /* Device descriptor type */
    0x10,0x02,                      /* USB 2.1 (LPM-L1 Supported) */
    0xEF,                           /* Device class: Miscellaneous. */
    0x02,                           /* Device Sub-class: Interface Association Descriptor. */
    0x01,                           /* Device protocol: Interface Association Descriptor. */
    0x40,                           /* Maxpacket size for EP0 : 64 bytes */
    0xB4,0x04,                      /* Vendor ID */
#if STEREO_ENABLE
    0x22,0x44,                      /* Product ID */
#else
	0x22,0x42,                      /* Product ID */
#endif
    0x00,0x00,                      /* Device release number */
    0x01,                           /* Manufacture string index */
    0x02,                           /* Product string index */
    0x00,                           /* Serial number string index */
    0x01                            /* Number of configurations */
};

/* Binary device object store descriptor */
USB3_DESC_ATTRIBUTES uint8_t CyFxUSBBOSDscr[64];

#define CY_U3P_BOS_DESCR                 (0x0F)
#define CY_U3P_DEVICE_CAPB_DESCR         (0x10)
#define CY_U3P_USB2_EXTN_CAPB_TYPE       (0x02)
#define CY_U3P_SS_USB_CAPB_TYPE          (0x03)

const uint8_t BosDescriptor[] = {
    0x05,                           /* Descriptor size */
    CY_U3P_BOS_DESCR,               /* Device descriptor type */
    0x16,0x00,                      /* Length of this descriptor and all sub descriptors */
    0x02,                           /* Number of device capability descriptors */

    /* USB 2.0 extension */
    0x07,                           /* Descriptor size */
    CY_U3P_DEVICE_CAPB_DESCR,       /* Device capability type descriptor */
    CY_U3P_USB2_EXTN_CAPB_TYPE,     /* USB 2.0 extension capability type */
    0x02,0x00,0x00,0x00,            /* Supported device level features: LPM support  */

    /* SuperSpeed device capability */
    0x0A,                           /* Descriptor size */
    CY_U3P_DEVICE_CAPB_DESCR,       /* Device capability type descriptor */
    CY_U3P_SS_USB_CAPB_TYPE,        /* SuperSpeed device capability type */
    0x00,                           /* Supported device level features  */
    0x0E,0x00,                      /* Speeds supported by the device : SS, HS and FS */
    0x03,                           /* Functionality support */
    0x00,                           /* U1 Device Exit latency */
    0x00,0x00                       /* U2 Device Exit latency */
};

/* Standard device qualifier descriptor */
USB3_DESC_ATTRIBUTES uint8_t CyFxUSBDeviceQualDscr[16];

const uint8_t DeviceQualDescriptor[] = {
    0x0A,                           /* descriptor size */
    0x06,                           /* Device qualifier descriptor type */
    0x00,0x02,                      /* USB 2.0 */
    0xEF,                           /* Device class: Miscellaneous. */
    0x02,                           /* Device Sub-class: Interface Association Descriptor. */
    0x01,                           /* Device protocol: Interface Association Descriptor. */
    0x40,                           /* Maxpacket size for EP0 : 64 bytes */
    0x01,                           /* Number of configurations */
    0x00                            /* Reserved */
};

/* Standard super speed configuration descriptor */
USB3_DESC_ATTRIBUTES uint8_t CyFxUSBSSConfigDscr[512];

#define CY_U3P_USB_CONFIG_DESCR            (0x02)
#define CY_U3P_USB_INTRFC_DESCR            (0x04)
#define CY_U3P_USB_ENDPNT_DESCR            (0x05)
#define CY_U3P_SS_EP_COMPN_DESCR           (0x30)

#define CY_U3P_USB_EP_BULK                 (0x02)
#define CY_FX_EP_IN_TYPE                   (0x80)  /* IN endpoint */
#define CY_FX_EP_DEBUG_CMD_SOCKET       0x04    /* USB Producer socket 4 is used as the debug command pipe. */
#define CY_FX_EP_DEBUG_RSP_SOCKET       0x04    /* USB Consumer socket 4 is used as the debug response pipe. */
#define CY_FX_EP_DEBUG_CMD              (CY_FX_EP_DEBUG_CMD_SOCKET)                             /* EP 4 OUT */
#define CY_FX_EP_DEBUG_RSP              (CY_FX_EP_DEBUG_RSP_SOCKET | CY_FX_EP_IN_TYPE)          /* EP 4 IN */

#define CY_FX_EP_FPGA    /* 升级fpga端点 */
#define CY_FX_EP_FPGA_UPGRADE           (0x05)                             						/* EP 5 OUT */
#define CY_FX_EP_FPGA_UPGRADE_RSP       (0x05 | CY_FX_EP_IN_TYPE)          						/* EP 5 IN */

const uint8_t SuperSpeedConfigDescr[] = {
    /* Configuration descriptor */
    0x09,                           /* Descriptor size */
    CY_U3P_USB_CONFIG_DESCR,        /* Configuration descriptor type */
#ifdef CY_FX_EP_FPGA
    0x53,0x00,                      /* Length of this descriptor and all sub descriptors */
#else
    0x39, 0x00,
#endif
    0x01,                           /* Number of interfaces */
    0x01,                           /* Configuration number */
    0x00,                           /* COnfiguration string index */
    0x80,                           /* Config characteristics - Bus powered */
    0x32,                           /* Max power consumption of device (in 8mA unit) : 400mA */

    /* Interface Association Descriptor */
//    0x08,                           /* Descriptor Size */
//    CY_FX_INTF_ASSN_DSCR_TYPE,      /* Interface Association Descr Type: 11 */
//    0x00,                           /* I/f number of first VideoControl i/f */
//    0x01,                           /* Number of Video i/f */
//    0xEF,                           /* CC_VIDEO : Video i/f class code */
//    0x05,                           /* SC_VIDEO_INTERFACE_COLLECTION : Subclass code */
//    0x00,                           /* Protocol : Not used */
//    0x00,                           /* String desc index for interface */

    /* Interface descriptor */
    0x09,                           /* Descriptor size */
    CY_U3P_USB_INTRFC_DESCR,        /* Interface Descriptor type */
    0x00,                           /* Interface number */
    0x00,                           /* Alternate setting number */
#ifdef CY_FX_EP_FPGA
    0x05,                           /* Number of end points */
#else
    0x03,
#endif
    0xEF,                           /* Interface class */
    0x05,                           /* Interface sub class */
    0x00,                           /* Interface protocol code */
    0x00,                           /* Interface descriptor string index */

    /* Endpoint descriptor for consumer EP */
   0x07,                           /* Descriptor size */
   CY_U3P_USB_ENDPNT_DESCR,        /* Endpoint descriptor type */
   0x83,              				/* Endpoint address and description */
   CY_U3P_USB_EP_BULK,             /* Bulk endpoint type */
   0x00,0x04,                      /* Max packet size = 1024 bytes */
   0x00,                           /* Servicing interval for data transfers : 0 for Bulk */

   /* Super speed endpoint companion descriptor for consumer EP */
   0x06,                           /* Descriptor size */
   CY_U3P_SS_EP_COMPN_DESCR,       /* SS endpoint companion descriptor type */
   15,								/* Max no. of packets in a burst : 0: burst 1 packet at a time */
   0x00,                           /* Max streams for bulk EP = 0 (No streams) */
   0x00,0x00,                      /* Service interval for the EP : 0 for bulk */

   /* Endpoint descriptor for producer EP */
   	0x07,                           /* Descriptor size */
   	CY_U3P_USB_ENDPNT_DESCR,        /* Endpoint descriptor type */
   	CY_FX_EP_DEBUG_CMD,             /* Endpoint address and description */
   	CY_U3P_USB_EP_BULK,             /* Bulk endpoint type */
   	0x00,0x04,                      /* Max packet size = 1024 bytes */
   	0x00,                           /* Servicing interval for data transfers : 0 for bulk */

   	/* Super speed endpoint companion descriptor for producer EP */
   	0x06,                           /* Descriptor size */
   	CY_U3P_SS_EP_COMPN_DESCR,       /* SS endpoint companion descriptor type */
   	0,                              /* No burst support. */
   	0x00,                           /* Max streams for bulk EP = 0 (No streams) */
   	0x00,0x00,                      /* Service interval for the EP : 0 for bulk */

   	/* Endpoint descriptor for consumer EP */
   	0x07,                           /* Descriptor size */
   	CY_U3P_USB_ENDPNT_DESCR,        /* Endpoint descriptor type */
   	CY_FX_EP_DEBUG_RSP,             /* Endpoint address and description */
   	CY_U3P_USB_EP_BULK,             /* Bulk endpoint type */
   	0x00,0x04,                      /* Max packet size = 1024 bytes */
   	0x00,                           /* Servicing interval for data transfers : 0 for Bulk */

   	/* Super speed endpoint companion descriptor for consumer EP */
   	0x06,                           /* Descriptor size */
   	CY_U3P_SS_EP_COMPN_DESCR,       /* SS endpoint companion descriptor type */
   	0,                              /* No burst support. */
   	0x00,                           /* Max streams for bulk EP = 0 (No streams) */
   	0x00,0x00                   /* Service interval for the EP : 0 for bulk */

#ifdef CY_FX_EP_FPGA
// 20240911 add
	/* Endpoint descriptor for producer EP */
	,0x07,                           /* Descriptor size */
	CY_U3P_USB_ENDPNT_DESCR,        /* Endpoint descriptor type */
	CY_FX_EP_FPGA_UPGRADE,             /* Endpoint address and description */
	CY_U3P_USB_EP_BULK,             /* Bulk endpoint type */
	0x00,0x04,                      /* Max packet size = 1024 bytes */
	0x00,                           /* Servicing interval for data transfers : 0 for bulk */

	/* Super speed endpoint companion descriptor for producer EP */
	0x06,                           /* Descriptor size */
	CY_U3P_SS_EP_COMPN_DESCR,       /* SS endpoint companion descriptor type */
	0,                              /* No burst support. */
	0x00,                           /* Max streams for bulk EP = 0 (No streams) */
	0x00,0x00,                      /* Service interval for the EP : 0 for bulk */

	/* Endpoint descriptor for consumer EP */
	0x07,                           /* Descriptor size */
	CY_U3P_USB_ENDPNT_DESCR,        /* Endpoint descriptor type */
	CY_FX_EP_FPGA_UPGRADE_RSP,             /* Endpoint address and description */
	CY_U3P_USB_EP_BULK,             /* Bulk endpoint type */
	0x00,0x04,                      /* Max packet size = 1024 bytes */
	0x00,                           /* Servicing interval for data transfers : 0 for Bulk */

	/* Super speed endpoint companion descriptor for consumer EP */
	0x06,                           /* Descriptor size */
	CY_U3P_SS_EP_COMPN_DESCR,       /* SS endpoint companion descriptor type */
	0,                              /* No burst support. */
	0x00,                           /* Max streams for bulk EP = 0 (No streams) */
	0x00,0x00                   /* Service interval for the EP : 0 for bulk */
#endif

};

/* Standard High Speed Configuration Descriptor */
USB3_DESC_ATTRIBUTES uint8_t CyFxUSBHSConfigDscr[512];

const uint8_t HighSpeedConfigDescr[] = {
    /* Configuration descriptor */
    0x09,                           /* Descriptor size */
    0x02,                           /* Configuration descriptor type */
    CY_GET_LSB(CY_USB_HS_CONFIG_DSCR_LEN),
    CY_GET_MSB(CY_USB_HS_CONFIG_DSCR_LEN), /* Length of this descriptor and all sub descriptors: 206 bytes. */
    CY_NUM_INTERFACES,              /* Number of interfaces: 4 */
    0x01,                           /* Configuration number */
    0x00,                           /* Configuration string index */
    0x80,                           /* Config characteristics - bus powered */
    0xC8,                           /* Max power consumption of device (in 2mA unit) : 400mA */

    /* Interface association descriptor */
    0x08,                           /* Descriptor size */
    0x0B,                           /* Interface association descr type */
    UVC_CONTROL_INTF_NUM,           /* I/f number of first video control i/f */
    0x02,                           /* Number of video streaming i/f */
    0x0E,                           /* CC_VIDEO : Video i/f class code */
    0x03,                           /* SC_VIDEO_INTERFACE_COLLECTION : subclass code */
    0x00,                           /* Protocol : not used */
    0x00,                           /* String desc index for interface */

    /* Standard video control interface descriptor */
    0x09,                           /* Descriptor size */
    0x04,                           /* Interface descriptor type */
    UVC_CONTROL_INTF_NUM,           /* Interface number */
    0x00,                           /* Alternate setting number */
    0x01,                           /* Number of end points */
    0x0E,                           /* CC_VIDEO : Interface class */
    0x01,                           /* CC_VIDEOCONTROL : Interface sub class */
    0x00,                           /* Interface protocol code */
    0x00,                           /* Interface descriptor string index */

    /* Class specific VC interface header descriptor */
    0x0D,                           /* Descriptor size */
    0x24,                           /* Class Specific I/f header descriptor type */
    0x01,                           /* Descriptor sub type : VC_HEADER */
    0x10,0x01,                      /* Revision of class spec : 1.1 */
    0x51,0x00,                      /* Total size of class specific descriptors (till output terminal) */
    0x00,0x6C,0xDC,0x02,            /* Clock frequency : 48MHz */
    0x01,                           /* Number of streaming interfaces */
    0x01,                           /* Video streaming I/f 1 belongs to VC i/f */

    /* Input (camera) terminal descriptor */
    0x12,                           /* Descriptor size */
    0x24,                           /* Class specific interface desc type */
    0x02,                           /* Input Terminal Descriptor type */
    0x01,                           /* ID of this terminal */
    0x01,0x02,                      /* Camera terminal type */
    0x00,                           /* No association terminal */
    0x00,                           /* String desc index : not used */
    0x00,0x00,                      /* No optical zoom supported */
    0x00,0x00,                      /* No optical zoom supported */
    0x00,0x00,                      /* No optical zoom supported */
    0x03,                           /* Size of controls field for this terminal : 3 bytes */
    0x00,0x00,0x00,                 /* No controls supported */

    /* Processing unit descriptor */
    0x0D,                           /* Descriptor size */
    0x24,                           /* Class specific interface desc type */
    0x05,                           /* Processing unit descriptor type */
    0x02,                           /* ID of this terminal */
    0x01,                           /* Source ID : 1 : connected to input terminal */
    0x00,0x40,                      /* Digital multiplier */
    0x03,                           /* Size of controls field for this terminal : 3 bytes */
    0x00,0x00,0x00,                 /* No controls supported */
    0x00,                           /* String desc index : not used */
    0x00,                           /* No analog mode support. */

    /* Extension unit descriptor */
    0x1C,                           /* Descriptor size */
    0x24,                           /* Class specific interface desc type */
    0x06,                           /* Extension unit descriptor type */
    0x03,                           /* ID of this terminal */
    0xFF,0xFF,0xFF,0xFF,            /* 16 byte GUID */
    0xFF,0xFF,0xFF,0xFF,
    0xFF,0xFF,0xFF,0xFF,
    0xFF,0xFF,0xFF,0xFF,
    0x00,                           /* Number of controls in this terminal */
    0x01,                           /* Number of input pins in this terminal */
    0x02,                           /* Source ID : 2 : connected to proc unit */
    0x03,                           /* Size of controls field for this terminal : 3 bytes */
    0x00,0x00,0x00,                 /* No controls supported */
    0x00,                           /* String desc index : not used */

    /* Output terminal descriptor */
    0x09,                           /* Descriptor size */
    0x24,                           /* Class specific interface desc type */
    0x03,                           /* Output terminal descriptor type */
    0x04,                           /* ID of this terminal */
    0x01,0x01,                      /* USB Streaming terminal type */
    0x00,                           /* No association terminal */
    0x03,                           /* Source ID : 3 : connected to extn unit */
    0x00,                           /* String desc index : not used */

    /* Video control status interrupt endpoint descriptor */
    0x07,                           /* Descriptor size */
    0x05,                           /* Endpoint descriptor type */
    0x80 | UVC_CONTROL_ENDPOINT,    /* Endpoint address and description */
    0x03,                           /* Interrupt end point type */
    0x40,0x00,                      /* Max packet size = 64 bytes */
    0x08,                           /* Servicing interval : 8ms */

    /* Class specific interrupt endpoint descriptor */
    0x05,                           /* Descriptor size */
    0x25,                           /* Class specific endpoint descriptor type */
    0x03,                           /* End point sub type */
    0x40,0x00,                      /* Max packet size = 64 bytes */

    /* Standard video streaming interface descriptor (alternate setting 0) */
    0x09,                           /* Descriptor size */
    0x04,                           /* Interface descriptor type */
    UVC_STREAM_INTF_NUM,            /* Interface number */
    0x00,                           /* Alternate setting number */
    0x01,                           /* Number of end points : zero bandwidth */
    0x0E,                           /* Interface class : CC_VIDEO */
    0x02,                           /* Interface sub class : CC_VIDEOSTREAMING */
    0x00,                           /* Interface protocol code : undefined */
    0x00,                           /* Interface descriptor string index */

    /* Class-specific video streaming input header descriptor */
    0x0E,                           /* Descriptor size */
    0x24,                           /* Class-specific VS i/f type */
    0x01,                           /* Descriptor subtype : input header */
    0x01,                           /* 1 format descriptor follows */
    0x47,0x00,                      /* Total size of class specific VS descr = 55 bytes */
    0x80 | UVC_STREAM_ENDPOINT,     /* EP address for BULK video data */
    0x00,                           /* No dynamic format change supported */
    0x04,                           /* Output terminal ID : 4 */
    0x00,                           /* No still image capture support. */
    0x00,                           /* No hardware trigger support. */
    0x00,                           /* Hardware to initiate still image capture */
    0x01,                           /* Size of controls field : 1 byte */
    0x00,                           /* D2 : Compression quality supported */

    /* Class specific uncompressed VS format descriptor */
    0x1B,                           /* Descriptor size */
    0x24,                           /* Class-specific VS I/f Type */
    0x04,                           /* Subtype : uncompressed format I/F */
    0x01,                           /* Format desciptor index */
    0x01,                           /* Number of frame descriptors followed */
    0x59,0x55,0x59,0x32,            /* GUID used to identify streaming-encoding format: YUY2  */
    0x00,0x00,0x10,0x00,
    0x80,0x00,0x00,0xAA,
    0x00,0x38,0x9B,0x71,
    0x10,                           /* Number of bits per pixel */
    0x01,                           /* Optimum Frame Index for this stream: 1 (640*480) */
    0x00,                           /* X dimension of the picture aspect ratio: No interlace */
    0x00,                           /* Y dimension of the pictuer aspect ratio: No interlace */
    0x00,                           /* Interlace Flags: Progressive scanning, No interlace */
    0x00,                           /* duplication of the video stream restriction: 0 - no restriction */

    /* Class specific uncompressed VS frame descriptor - 1 (640*480 VGA) @15 fps */
    0x1E,                           /* Descriptor size */
    0x24,                           /* Descriptor type*/
    0x05,                           /* Subtype: uncompressed frame I/F */
    CY_USB_UVC_HS_VGA_FRAME_INDEX,  /* Frame Descriptor Index */
    0x00,                           /* Still image capture method not supported */
    0x80,0x02,                      /* Width in pixel:  640 */
    0xE0,0x01,                      /* Height in pixel: 480 */
    0x00,0x00,0x65,0x04,            /* Min bit rate bits/s: 640*480*2*8*15 = 0x04650000 */
    0x00,0x00,0x65,0x04,            /* Max bit rate bits/s: 640*480*2*8*15 = 0x04650000 */
    0x00,0x58,0x02,0x00,            /* Maximum video or still frame size in bytes (Deprecated)*/
    0x2A,0x2C,0x0A,0x00,            /* Default Frame Interval - 15 fps */
    0x01,                           /* Frame interval(Frame Rate) types: Only one frame interval supported */
    0x2A,0x2C,0x0A,0x00,            /* Shortest Frame Interval - 15 fps*/

    /* Endpoint descriptor for streaming video data */
    0x07,                           /* Descriptor size */
    0x05,                           /* Endpoint descriptor type */
    0x80 | UVC_STREAM_ENDPOINT,     /* Endpoint address and description */
    0x02,                           /* Bulk Endpoint */
    0x00,0x02,                      /* 512 Bytes Maximum Packet Size. */
    0x00,                           /* Servicing interval for data transfers */
#if CY_AUDIO_ENABLE
    /* Interface association descriptor */
    0x08,                           /* Descriptor size */
    0x0B,                           /* Interface association descr type */
    UAC_CONTROL_INTF_NUM,           /* I/f number of first video control i/f */
    0x02,                           /* Number of interfaces. */
    0x01,                           /* Function class: Audio */
    0x00,                           /* Subclass: Undefined. */
    0x00,                           /* Protocol : not used */
    0x00,                           /* String desc index for interface */

    /* Standard Audio Control Interface Descriptor */
    0x09,                           /* Descriptor Size */
    0x04,                           /* Interface Descriptor Type */
    UAC_CONTROL_INTF_NUM,           /* Interface number */
    0x00,                           /* Alternate setting */
    0x00,                           /* Number of endpoints - 0 endpoints */
    0x01,                           /* Interface Class - Audio */
    0x01,                           /* Interface SubClass - Audio Control */
    0x00,                           /* Interface Protocol - Unused */
    0x00,                           /* Interface string index */

    /* Class Specific Audio Control Interface Descriptor */
    0x09,                           /* Descriptor Size */
    0x24,                           /* Descriptor Type - CS_INTERFACE */
    0x01,                           /* Descriptor SubType - Header */
    0x00, 0x01,                     /* Revision of class specification - 1.0 */
    0x1E, 0x00,                     /* Total size of class specific descriptors */
    0x01,                           /* Number of streaming Interfaces - 1 */
    UAC_STREAM_INTF_NUM,            /* Audio Streaming interface belongs to this AudioControl Interface */

    /* Input terminal descriptor */
    0x0C,                           /* Descriptor size in bytes */
    0x24,                           /* CS Interface Descriptor */
    0x02,                           /* Input Terminal Descriptor subtype */
    0x01,                           /* ID Of the input terminal */
    0x01, 0x02,                     /* Microphone - terminal type */
    0x00,                           /* Association terminal - None */
#if STEREO_ENABLE
    0x02,                           /* Number of channels = 2 */
    0x03, 0x00,                     /* Spatial location of the logical channels - Left Front and Right Front */
#else
    0x01,                           /* Number of channels = 1 */
    0x01, 0x00,                     /* Spatial location of the logical channel - Left Front. */
#endif /* STEREO_ENABLE */
    0x00,                           /* Channel names - Unused */
    0x00,                           /* String index for this descriptor - None */

    /* Output terminal descriptor */
    0x09,                           /* Descriptor size */
    0x24,                           /* Class specific interface desc type */
    0x03,                           /* Output terminal descriptor type */
    0x02,                           /* ID of this terminal */
    0x01, 0x01,                     /* Output terminal type: USB Streaming */
    0x00,                           /* Association terminal - Unused */
    0x01,                           /* Id of the terminal/unit to which this is connected - Input terminal id */
    0x00,                           /* String desc index : Not used */

    /* Standard Audio Streaming Interface Descriptor (Alternate setting 0) */
    0x09,                           /* Descriptor size */
    0x04,                           /* Interface descriptor type */
    UAC_STREAM_INTF_NUM,            /* Interface number */
    0x00,                           /* Alternate setting number */
    0x00,                           /* Number of end points : zero bandwidth */
    0x01,                           /* Interface class : Audio */
    0x02,                           /* Interface sub class : Audio Streaming */
    0x00,                           /* Interface protocol code : Unused */
    0x00,                           /* Interface descriptor string index */

    /* Standard Audio Streaming Interface descriptor (Alternate setting 1) */
    0x09,                           /* Descriptor size */
    0x04,                           /* Interface descriptor type */
    UAC_STREAM_INTF_NUM,            /* Interface number */
    0x01,                           /* Alternate setting number */
    0x01,                           /* Number of end points : 1 ISO EP */
    0x01,                           /* Interface Audio class */
    0x02,                           /* Interface Audio sub class - Audio Streaming */
    0x00,                           /* Interface protocol code : Unused */
    0x00,                           /* Interface descriptor string index */

    /* Class-specific Audio Streaming General Interface descriptor */
    0x07,                           /* Descriptor size */
    0x24,                           /* Class-specific AS i/f Type */
    0x01,                           /* Descriptor subtype : AS General */
    0x02,                           /* Terminal Link - Output terminal id */
    0x01,                           /* Interface delay */
    0x01, 0x00,                     /* Audio data format - PCM */

    /* Class specific AS Format descriptor - Type I Format Descriptor */
    0x0B,                           /* Descriptor size */
    0x24,                           /* Class-specific Interface Descriptor Type */
    0x02,                           /* Format Type Descriptor subtype */
    0x01,                           /* PCM FORMAT_TYPE_I */
#if STEREO_ENABLE
    0x02,                           /* Number of channels = 2 */
#else
    0x01,                           /* Number of channels = 1 */
#endif /* STEREO_ENABLE */
    0x02,                           /* Subframe size - 2 bytes per audio subframe */
    0x10,                           /* Bit resolution - 16 bits */
    0x01,                           /* Number of samping frequencies - 1 */
    0x80, 0xBB, 0x00,               /* Sampling frequency - 48000 Hz */

    /* Endpoint descriptor for ISO streaming Audio data */
    0x09,                           /* Descriptor size */
    0x05,                           /* Endpoint descriptor type */
    0x80 | UAC_IN_ENDPOINT,         /* Endpoint address and description */
    0x05,                           /* ISO End point : Async */
	CY_GET_LSB(UAC_XFER_BUF_SIZE),  /* LSB of UAC transfer buffer size. */
	CY_GET_MSB(UAC_XFER_BUF_SIZE),  /* MSB of UAC transfer buffer size. */
    0x04,                           /* Servicing interval for data transfers: Once in 8 microframes */
    0x00,                           /* bRefresh */
    0x00,                           /* bSynchAddress */

    /* Class Specific AS Isochronous Audio Data Endpoint Descriptor */
    0x07,                           /* Descriptor size in bytes */
    0x25,                           /* CS_ENDPOINT descriptor type */
    0x01,                           /* EP_GENERAL sub-descriptor type */
    0x00,                           /* bmAttributes - None  */
    0x00,                           /* bLockDelayUnits - Unused */
    0x00, 0x00,                     /* wLockDelay - unused */
#endif /* CY_AUDIO_ENABLE */
};

/* Standard device descriptor for full speed (FS) */
USB3_DESC_ATTRIBUTES uint8_t CyFxUSBFSDeviceDscr[32];

const uint8_t FullSpeedDeviceDescr[] = {
    0x12,                           /* Descriptor size */
    0x01,                           /* Device descriptor type */
    0x10,0x02,                      /* USB 2.1 */
    0x00,                           /* Device class: Defined in interface */
    0x00,                           /* Device Sub-class:  Defined in interface */
    0x00,                           /* Device protocol: Defined in interface */
    0x40,                           /* Maxpacket size for EP0 */
    0xB4,0x04,                      /* Vendor ID */
    0x22,0x48,                      /* Product ID */
    0x00,0x00,                      /* Device release number */
    0x01,                           /* Manufacture string index */
    0x02,                           /* Product string index */
    0x00,                           /* Serial number string index */
    0x01                            /* Number of configurations */
};

/* Standard full speed configuration descriptor : full speed */
USB3_DESC_ATTRIBUTES uint8_t CyFxUSBFSConfigDscr[64];

const uint8_t FullSpeedConfigDescr[] = {
    /* Configuration descriptor */
    0x09,                           /* Descriptor size */
    0x02,                           /* Configuration descriptor type */
    0x12,0x00,                      /* Length of this descriptor and all sub descriptors */
    0x01,                           /* Number of interfaces */
    0x01,                           /* Configuration number */
    0x03,                           /* Configuration string index: CyFxUSBFSDscr */
    0x80,                           /* Config characteristics - bus powered */
    0x32,                           /* Max power consumption of device (in 2mA unit) : 100mA */

    /* interface descriptor */
    0x09,                           /* Descriptor size */
    0x04,                           /* Interface descriptor type */
    0x00,                           /* Interface number */
    0x00,                           /* Alternate setting number */
    0x00,                           /* Number of end points */
    0xFF,                           /* Interface class: Vendor defined */
    0x00,                           /* Interface sub class: Vendor defined */
    0x00,                           /* Interface protocol: Vendor defined */
    0x00                            /* Interface descriptor string index */
};

/* Standard language ID string descriptor */
USB3_DESC_ATTRIBUTES uint8_t CyFxUSBStringLangIDDscr[16];

const uint8_t LangStringDescr[] = {
    0x04,                           /* Descriptor size */
    0x03,                           /* Device descriptor type */
    0x09,0x04                       /* Language ID supported */
};

/* Standard manufacturer string descriptor */
USB3_DESC_ATTRIBUTES uint8_t CyFxUSBManufactureDscr[32];

const uint8_t MfgStringDescr[] = {
    0x0A,        /* Descriptor size */
    0x03,        /* Device descriptor type */
    'U',0x00,
    'P',0x00,
    '3',0x00,
    'D',0x00
};

/* Standard product string descriptor */
USB3_DESC_ATTRIBUTES uint8_t CyFxUSBProductDscr[32];

const uint8_t ProdStringDescr[] = {
    0x0C,        /* Descriptor Size */
    0x03,        /* Device descriptor type */
    'U',0x00,
    'P',0x00,
    '8',0x00,
    '0',0x00,
    '0',0x00,
};

/* Standard product string descriptor */
USB3_DESC_ATTRIBUTES uint8_t CyFxUSBSerialDscr[32];

const uint8_t SerialDscr[] = {
    0x16,        /* Descriptor Size */
    0x03,        /* Device descriptor type */
    '0',0x00,
    '1',0x00,
    '2',0x00,
    '3',0x00,
    '4',0x00,
    '5',0x00,
    '6',0x00,
    '7',0x00,
    '8',0x00,
    '9',0x00
};



/* FS Not Supported string descriptor */
USB3_DESC_ATTRIBUTES uint8_t CyFxUSBFSDscr[64];

const uint8_t FullSpeedStringDescr[] = {
    0x22,        /* Descriptor Size */
    0x03,        /* Device descriptor type */
    'F',0x00,
    'S',0x00,
    ' ',0x00,
    'N',0x00,
    'O',0x00,
    'T',0x00,
    ' ',0x00,
    'S',0x00,
    'U',0x00,
    'P',0x00,
    'P',0x00,
    'O',0x00,
    'R',0x00,
    'T',0x00,
    'E',0x00,
    'D',0x00
};

/* Binary Object Store (BOS) Descriptor to be used in SuperSpeedPlus connection. */
USB3_DESC_ATTRIBUTES uint8_t CyFxBOSDscr_Gen2[] =
{
    0x05,                           /* Descriptor size */
    0x0F,                           /* BOS descriptor. */
    0x2D,0x00,                      /* Length of this descriptor and all sub-descriptors */
    0x04,                           /* Number of device capability descriptors */

    /* USB 2.0 extension */
    0x07,                           /* Descriptor size */
    0x10,                           /* Device capability type descriptor */
    0x02,                           /* USB 2.0 extension capability type */
    0x1E,0x64,0x00,0x00,            /* Supported device level features: LPM support, BESL supported,
                                       Baseline BESL=400 us, Deep BESL=1000 us. */

    /* SuperSpeed device capability */
    0x0A,                           /* Descriptor size */
    0x10,                           /* Device capability type descriptor */
    0x03,                           /* SuperSpeed device capability type */
    0x00,                           /* Supported device level features: Not LTM capable.  */
    0x0E,0x00,                      /* Speeds supported by the device : SS Gen1, HS and FS */
    0x03,                           /* Functionality support */
    0x0A,                           /* U1 Device Exit latency */
    0xFF,0x07,                      /* U2 Device Exit latency */

    /* SuperSpeedPlus USB device capability */
    0x14,                           /* Descriptor size */
    0x10,                           /* Device capability type descriptor */
    0x0A,                           /* SuperSpeedPlus Device capability */
    0x00,                           /* Reserved */
    0x01,0x00,0x00,0x00,            /* SSAC=1, SSIC=0 */
    0x00,0x11,                      /* SSID=0, Min. RX Lane = 1, Min. Tx Lane = 1 */
    0x00,0x00,                      /* Reserved */
    0x30,0x40,0x0A,0x00,            /* SSID=0, LSE=3(Gb/s), ST=0(Symmetric Rx), LP=1(SSPlus), LSM=10 */
    0xB0,0x40,0x0A,0x00,             /* SSID=0, LSE=3(Gb/s), ST=0(Symmetric Tx), LP=1(SSPlus), LSM=10 */

    /* PTM device capability*/
    0x03,                           /* Descriptor size */
    0x10,                           /* Device capability type descriptor */
    0x0B                            /* Precision Time Measurement (PTM) Capability Descriptor */
};

/* Place this buffer as the last buffer so that no other variable / code shares
 * the same cache line. Do not add any other variables / arrays in this file.
 * This will lead to variables sharing the same cache line. */
USB3_DESC_ATTRIBUTES uint8_t CyFxUsbDscrAlignBuffer[32];

void CopyDescriptorsToHBRam (void)
{
    memcpy (CyFxUSB30DeviceDscr, Usb3DeviceDscr, sizeof(Usb3DeviceDscr));
    memcpy (CyFxUSB20DeviceDscr, Usb2DeviceDscr, sizeof(Usb2DeviceDscr));
    memcpy (CyFxUSBBOSDscr, BosDescriptor, sizeof(BosDescriptor));
    memcpy (CyFxUSBDeviceQualDscr, DeviceQualDescriptor, sizeof(DeviceQualDescriptor));
    memcpy (CyFxUSBSSConfigDscr, SuperSpeedConfigDescr, sizeof(SuperSpeedConfigDescr));
    memcpy (CyFxUSBHSConfigDscr, HighSpeedConfigDescr, sizeof(HighSpeedConfigDescr));
    memcpy (CyFxUSBFSDeviceDscr, FullSpeedDeviceDescr, sizeof(FullSpeedDeviceDescr));
    memcpy (CyFxUSBFSConfigDscr, FullSpeedConfigDescr, sizeof(FullSpeedConfigDescr));
    memcpy (CyFxUSBStringLangIDDscr, LangStringDescr, sizeof(LangStringDescr));
    memcpy (CyFxUSBManufactureDscr, MfgStringDescr, sizeof(MfgStringDescr));
    memcpy (CyFxUSBProductDscr, ProdStringDescr, sizeof(ProdStringDescr));
    memcpy (CyFxUSBSerialDscr, SerialDscr, sizeof(SerialDscr));
    memcpy (CyFxUSBFSDscr, FullSpeedStringDescr, sizeof(FullSpeedStringDescr));
}

void CyApp_RegisterUsbDescriptors(cy_stc_usb_app_ctxt_t *pAppCtxt, cy_en_usb_speed_t usbSpeed)
{
    /* Can be moved so that copy is only done once. */
    CopyDescriptorsToHBRam();

    if ((pAppCtxt != NULL) && (pAppCtxt->pUsbdCtxt != NULL))  {

        /* Register USB descriptors with the stack for USB >=HS */
        if ((usbSpeed >= CY_USBD_USB_DEV_HS) )
        {
            DBG_APP_INFO("Register HS/SS Descriptor usbSpeed:%d\r\n", usbSpeed);
            if (pAppCtxt->devState >= CY_USB_DEVICE_STATE_ADDRESS)
                Cy_USBD_SetDscr(pAppCtxt->pUsbdCtxt, CY_USB_SET_HS_DEVICE_DSCR, 0, (uint8_t *)CyFxUSB20DeviceDscr);
            else
                Cy_USBD_SetDscr(pAppCtxt->pUsbdCtxt, CY_USB_SET_HS_DEVICE_DSCR, 0, (uint8_t *)CyFxUSBFSDeviceDscr);

            Cy_USBD_SetDscr(pAppCtxt->pUsbdCtxt, CY_USB_SET_SS_DEVICE_DSCR, 0, (uint8_t *)CyFxUSB30DeviceDscr);
            Cy_USBD_SetDscr(pAppCtxt->pUsbdCtxt, CY_USB_SET_HS_CONFIG_DSCR, 0, (uint8_t *)CyFxUSBHSConfigDscr);
            Cy_USBD_SetDscr(pAppCtxt->pUsbdCtxt, CY_USB_SET_SS_CONFIG_DSCR, 0, (uint8_t *)CyFxUSBSSConfigDscr);
            Cy_USBD_SetDscr(pAppCtxt->pUsbdCtxt, CY_USB_SET_FS_CONFIG_DSCR, 0, (uint8_t *)CyFxUSBFSConfigDscr);
            Cy_USBD_SetDscr(pAppCtxt->pUsbdCtxt, CY_USB_SET_STRING_DSCR, 0, (uint8_t *)CyFxUSBStringLangIDDscr);
            Cy_USBD_SetDscr(pAppCtxt->pUsbdCtxt, CY_USB_SET_STRING_DSCR, 1, (uint8_t *)CyFxUSBManufactureDscr);
            Cy_USBD_SetDscr(pAppCtxt->pUsbdCtxt, CY_USB_SET_STRING_DSCR, 2, (uint8_t *)CyFxUSBProductDscr);
            Cy_USBD_SetDscr(pAppCtxt->pUsbdCtxt, CY_USB_SET_STRING_DSCR, 3, (uint8_t *)CyFxUSBSerialDscr);
            Cy_USBD_SetDscr(pAppCtxt->pUsbdCtxt, CY_USB_SET_DEVICE_QUAL_DSCR, 0, (uint8_t *)CyFxUSBDeviceQualDscr);
            if (usbSpeed >= CY_USBD_USB_DEV_SS_GEN2) {
                Cy_USBD_SetDscr(pAppCtxt->pUsbdCtxt, CY_USB_SET_SS_BOS_DSCR, 0, (uint8_t *)CyFxBOSDscr_Gen2);
            } else {
                Cy_USBD_SetDscr(pAppCtxt->pUsbdCtxt, CY_USB_SET_SS_BOS_DSCR, 0, (uint8_t *)CyFxUSBBOSDscr);
            }
            Cy_USBD_SetDscr(pAppCtxt->pUsbdCtxt, CY_USB_SET_HS_BOS_DSCR, 0, (uint8_t *)CyFxUSBBOSDscr);
        }
        else {
            /* FOR USB FS */
            DBG_APP_INFO("Register FS Descriptor\r\n");
            Cy_USBD_SetDscr(pAppCtxt->pUsbdCtxt, CY_USB_SET_HS_DEVICE_DSCR, 0, (uint8_t *)CyFxUSBFSDeviceDscr);
            Cy_USBD_SetDscr(pAppCtxt->pUsbdCtxt, CY_USB_SET_FS_CONFIG_DSCR, 0, (uint8_t *)CyFxUSBFSConfigDscr);
            Cy_USBD_SetDscr(pAppCtxt->pUsbdCtxt, CY_USB_SET_STRING_DSCR, 0, (uint8_t *)CyFxUSBStringLangIDDscr);
            Cy_USBD_SetDscr(pAppCtxt->pUsbdCtxt, CY_USB_SET_STRING_DSCR, 1, (uint8_t *)CyFxUSBManufactureDscr);
            Cy_USBD_SetDscr(pAppCtxt->pUsbdCtxt, CY_USB_SET_STRING_DSCR, 2, (uint8_t *)CyFxUSBProductDscr);
            Cy_USBD_SetDscr(pAppCtxt->pUsbdCtxt, CY_USB_SET_STRING_DSCR, 3, (uint8_t *)CyFxUSBFSDscr);
            Cy_USBD_SetDscr(pAppCtxt->pUsbdCtxt, CY_USB_SET_HS_BOS_DSCR, 0, (uint8_t *)CyFxUSBBOSDscr);
        }
    }
}

/*[]*/

