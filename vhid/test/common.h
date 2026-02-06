#pragma once

#include <pshpack1.h>

//
// input from device to system - DO NOT modify this structure without changing the HID descriptor in the driver!
//
typedef struct _HIDINJECTOR_INPUT_REPORT {
    unsigned char ReportId;

    union {
        struct {
            USHORT Usage;
        } ConsumerReport;
    } Report;
} HIDINJECTOR_INPUT_REPORT, *PHIDINJECTOR_INPUT_REPORT;

#define BRIGHTNESS_REPOET_ID    1

//Values for consumer from the HID Spec
#define DISPLAY_BRIGHTNESS_INCREMENT   0x6f
#define DISPLAY_BRIGHTNESS_DECREMENT   0x70

#include <poppack.h>

