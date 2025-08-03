#pragma once

#include <cstdint>

/*** Controller - Analogs ***/
#define ANALOG_CHANNELS_ACTIVE  11

/*** Layout - USB ***/
#define USB_ANALOGS_ACTIVE      11
#define USB_BUTTONS_ACTIVE      13
#define USB_ENCODER_AXES_ACTIVE 2
#define USB_GENERAL_AXES_ACTIVE 2
#define USB_RGB_ACTIVE          12

/*** Board - USB ***/
#define USB_CMD_REPORT_SIZE     64

typedef enum
{
    USB_DeviceType_USBemani,
    USB_DeviceType_KonamiCloud,
} USB_DeviceType_t;

typedef enum
{
    ReportID_Input = 0x01,
    ReportID_Output,
    ReportID_Command = 0xFF
} USB_ReportID_t;

typedef enum
{
    CommandResponseStatus_Success = 0x00,
    CommandResponseStatus_Unknown = 0x01,
    CommandResponseStatus_Failure = 0x02,
} CommandResponseStatus_t;

typedef struct __attribute__((packed))
{
    std::uint16_t encoder[USB_ENCODER_AXES_ACTIVE];
    std::int8_t axis[USB_GENERAL_AXES_ACTIVE];
    std::uint16_t buttons;
    std::uint8_t analog[USB_ANALOGS_ACTIVE];
} USB_InputReport_USBemani_t;

typedef struct __attribute__((packed))
{
    std::uint8_t id;
    std::uint8_t data[USB_CMD_REPORT_SIZE - 2];
} USB_CommandRequest_t;

typedef struct __attribute__((packed))
{
    std::uint8_t status;
    std::uint8_t data[USB_CMD_REPORT_SIZE - 2];
} USB_CommandResponse_t;