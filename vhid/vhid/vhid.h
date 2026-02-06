#pragma once
#include <ntddk.h>
#include <wdf.h>
#include <hidport.h>

#include <vhf.h>

#define NTSTRSAFE_LIB
#include <ntstrsafe.h>

#include <initguid.h>

typedef UCHAR HID_REPORT_DESCRIPTOR, * PHID_REPORT_DESCRIPTOR;

typedef struct _HID_DEVICE_CONTEXT {
    WDFDEVICE               Device;
    HID_DESCRIPTOR          HidDescriptor;
    PHID_REPORT_DESCRIPTOR  ReportDescriptor;
    VHFHANDLE               VhfHandle;
} HID_DEVICE_CONTEXT, * PHID_DEVICE_CONTEXT;

WDF_DECLARE_CONTEXT_TYPE_WITH_NAME(HID_DEVICE_CONTEXT, GetHidDeviceContext);

//
// Define an Interface Guid for vhid device class.
// This GUID is used to register (IoRegisterDeviceInterface)
// an instance of an interface so that user application
// can control the vhid device.
//

DEFINE_GUID(GUID_DEVINTERFACE_VHID,
            0x8888F630, 0x72B2, 0x11d2, 0xB8, 0x52, 0x00, 0xC0, 0x4F, 0xAD, 0x51, 0x71);
//{8888F630-72B2-11d2-B852-00C04FAD5171}


DRIVER_INITIALIZE DriverEntry;

EVT_WDF_DRIVER_DEVICE_ADD VHidEvtDeviceAdd;

//
// Io events callbacks.
//
EVT_WDF_IO_QUEUE_IO_READ VHidEvtIoRead;
EVT_WDF_IO_QUEUE_IO_WRITE VHidEvtIoWrite;
EVT_WDF_IO_QUEUE_IO_DEVICE_CONTROL VHidEvtIoDeviceControl;

EVT_WDF_DEVICE_SELF_MANAGED_IO_INIT VHidEvtDeviceSelfManagedIoInit;
EVT_WDF_DEVICE_SELF_MANAGED_IO_CLEANUP  VHidEvtDeviceSelfManagedIoCleanup;

NTSTATUS
VHidVhfInitialize(
    WDFDEVICE WdfDevice
);