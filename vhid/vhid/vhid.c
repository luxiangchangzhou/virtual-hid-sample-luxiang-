/*++
Abstract:

    The driver doesn't handle any PnP and Power events because the framework provides
    default behavior for those events. This driver has enough support to
    allow an user application to open the device interface registered by the driver and
    send read, write or ioctl requests.

Environment:

    Kernel mode

--*/

#include "vhid.h"

//
// This is the default report descriptor for the virtual Hid device returned
// by the mini driver in response to IOCTL_HID_GET_REPORT_DESCRIPTOR.
//
HID_REPORT_DESCRIPTOR       G_DefaultReportDescriptor[] = {
    //consumer device
    0x05, 0x0c,                    // USAGE_PAGE (Consumer Devices)
    0x09, 0x01,                    // USAGE (Consumer Control)
    0xa1, 0x01,                    // COLLECTION (Application)
    0x85, 0x01,                    //   REPORT_ID (1)
    0x15, 0x00,                    //   LOGICAL_MINIMUM (0)
    0x26, 0xff, 0x03,              //   LOGICAL_MAXIMUM (1023)
    0x19, 0x00,                    //   USAGE_MINIMUM (Unassigned)
    0x29, 0xf5,                    //   USAGE_MAXIMUM (Slow)
    0x75, 0x10,                    //   REPORT_SIZE (16)
    0x95, 0x01,                    //   REPORT_COUNT (1)
    0x81, 0x00,                    //   INPUT (Data,Ary,Abs)
    0xc0                           // END_COLLECTION
};

//
// This is the default HID descriptor returned by the mini driver
// in response to IOCTL_HID_GET_DEVICE_DESCRIPTOR. The size
// of report descriptor is currently the size of G_DefaultReportDescriptor.
//

HID_DESCRIPTOR              G_DefaultHidDescriptor = {
    0x09,   // length of HID descriptor
    0x21,   // descriptor type == HID  0x21
    0x0100, // hid spec release
    0x00,   // country code == Not Specified
    0x01,   // number of HID class descriptors
    {
        //DescriptorList[0]
        0x22,                               //report descriptor type 0x22
        sizeof(G_DefaultReportDescriptor)   //total length of report descriptor
    }
};






#ifdef ALLOC_PRAGMA
#pragma alloc_text (INIT, DriverEntry)
#pragma alloc_text (PAGE, VHidEvtDeviceAdd)
#pragma alloc_text (PAGE, VHidEvtIoRead)
#pragma alloc_text (PAGE, VHidEvtIoWrite)
#pragma alloc_text (PAGE, VHidEvtIoDeviceControl)

#pragma alloc_text (PAGE, VHidVhfInitialize)
#pragma alloc_text (PAGE, VHidEvtDeviceSelfManagedIoInit)
#pragma alloc_text (PAGE, VHidEvtDeviceSelfManagedIoCleanup)
#endif


NTSTATUS
DriverEntry(
    IN PDRIVER_OBJECT  DriverObject,
    IN PUNICODE_STRING RegistryPath
)
/*++

Routine Description:
    DriverEntry initializes the driver and is the first routine called by the
    system after the driver is loaded. DriverEntry configures and creates a WDF driver
    object.
    .
Parameters Description:

    DriverObject - represents the instance of the function driver that is loaded
    into memory. DriverObject is allocated by the system before the
    driver is loaded, and it is released by the system after the system unloads
    the function driver from memory.

    RegistryPath - represents the driver specific path in the Registry.
    The function driver can use the path to store driver related data between
    reboots. The path does not store hardware instance specific data.

Return Value:

    STATUS_SUCCESS if successful,
    STATUS_UNSUCCESSFUL otherwise.

--*/
{
    NTSTATUS            status = STATUS_SUCCESS;
    WDF_DRIVER_CONFIG   config;

    KdPrint(("VHid Function Driver DriverEntry - Driver Framework Edition.\n"));

    //
    // Initialize driver config to control the attributes that
    // are global to the driver. Note that framework by default
    // provides a driver unload routine. If DriverEntry creates any resources
    // that require clean-up in driver unload,
    // you can manually override the default by supplying a pointer to the EvtDriverUnload
    // callback in the config structure. In general xxx_CONFIG_INIT macros are provided to
    // initialize most commonly used members.
    //

    WDF_DRIVER_CONFIG_INIT(
        &config,
        VHidEvtDeviceAdd
    );


    //
    // Create a framework driver object to represent our driver.
    //
    status = WdfDriverCreate(
                 DriverObject,
                 RegistryPath,
                 WDF_NO_OBJECT_ATTRIBUTES, // Driver Attributes
                 &config,          // Driver Config Info
                 WDF_NO_HANDLE
             );

    if (!NT_SUCCESS(status)) {
        KdPrint(("WdfDriverCreate failed with status 0x%x\n", status));
    }

    return status;
}


NTSTATUS
VHidEvtDeviceAdd(
    IN WDFDRIVER       Driver,
    IN PWDFDEVICE_INIT DeviceInit
)
/*++
Routine Description:

    VHidEvtDeviceAdd is called by the framework in response to AddDevice
    call from the PnP manager. We create and initialize a WDF device object to
    represent a new instance of VHid device.

Arguments:

    Driver - Handle to a framework driver object created in DriverEntry

    DeviceInit - Pointer to a framework-allocated WDFDEVICE_INIT structure.

Return Value:

    NTSTATUS

--*/
{
    NTSTATUS               status = STATUS_SUCCESS;
    WDF_IO_QUEUE_CONFIG    queueConfig;
    WDF_OBJECT_ATTRIBUTES  fdoAttributes;
    WDFDEVICE              hDevice;
    WDFQUEUE               queue;

    WDF_PNPPOWER_EVENT_CALLBACKS    wdfPnpPowerCallbacks;
    PHID_DEVICE_CONTEXT     deviceContext;

    UNREFERENCED_PARAMETER(Driver);

    PAGED_CODE();

    KdPrint(("VHidEvtDeviceAdd called\n"));

    //If the driver has registered an EvtDeviceSelfManagedIoInit callback function,
    //the framework calls it once for each device
    //If the driver has registered an EvtDeviceSelfManagedIoCleanup callback function,
    // the framework calls it after the specified device has been removed from the system.
    WDF_PNPPOWER_EVENT_CALLBACKS_INIT(&wdfPnpPowerCallbacks);
    wdfPnpPowerCallbacks.EvtDeviceSelfManagedIoInit = VHidEvtDeviceSelfManagedIoInit;
    wdfPnpPowerCallbacks.EvtDeviceSelfManagedIoCleanup = VHidEvtDeviceSelfManagedIoCleanup;
    WdfDeviceInitSetPnpPowerEventCallbacks(DeviceInit, &wdfPnpPowerCallbacks);

    //
    // Initialize attributes and a context area for the device object.
    //
    //
    WDF_OBJECT_ATTRIBUTES_INIT_CONTEXT_TYPE(&fdoAttributes, HID_DEVICE_CONTEXT);

    //
    // Create a framework device object.This call will in turn create
    // a WDM device object, attach to the lower stack, and set the
    // appropriate flags and attributes.
    //
    status = WdfDeviceCreate(&DeviceInit, &fdoAttributes, &hDevice);
    if (!NT_SUCCESS(status)) {
        KdPrint(("WdfDeviceCreate failed with status code 0x%x\n", status));
        return status;
    }

    //
    // Get the device context by using the accessor function specified in
    // the WDF_DECLARE_CONTEXT_TYPE_WITH_NAME macro for HID_DEVICE_CONTEXT.
    //
    deviceContext = GetHidDeviceContext(hDevice);
    deviceContext->Device = hDevice;

    //
    // Use default "HID Descriptor" (hardcoded).
    //
    deviceContext->HidDescriptor = G_DefaultHidDescriptor;
    deviceContext->ReportDescriptor = G_DefaultReportDescriptor;

    //
    // Initialize VHF.  This will talk to HIDCLASS for us.
    //
    status = VHidVhfInitialize(hDevice);
    if (!NT_SUCCESS(status)) {
        KdPrint(("Failed to init VHF\n"));
        return status;
    }

    //
    // Tell the Framework that this device will need an interface
    //
    status = WdfDeviceCreateDeviceInterface(
                 hDevice,
                 (LPGUID)&GUID_DEVINTERFACE_VHID,
                 NULL // ReferenceString
             );

    if (!NT_SUCCESS(status)) {
        KdPrint(("WdfDeviceCreateDeviceInterface failed 0x%x\n", status));
        return status;
    }

    //
    // Register I/O callbacks to tell the framework that you are interested
    // in handling IRP_MJ_READ, IRP_MJ_WRITE, and IRP_MJ_DEVICE_CONTROL requests.
    // If a specific callback function is not specified for one ofthese,
    // the request will be dispatched to the EvtIoDefault handler, if any.
    // If there is no EvtIoDefault handler, the request will be failed with
    // STATUS_INVALID_DEVICE_REQUEST.
    // WdfIoQueueDispatchParallel means that we are capable of handling
    // all the I/O requests simultaneously and we are responsible for protecting
    // data that could be accessed by these callbacks simultaneously.
    // A default queue gets all the requests that are not
    // configured for forwarding using WdfDeviceConfigureRequestDispatching.
    //
    WDF_IO_QUEUE_CONFIG_INIT_DEFAULT_QUEUE(&queueConfig, WdfIoQueueDispatchParallel);

    queueConfig.EvtIoRead = VHidEvtIoRead;
    queueConfig.EvtIoWrite = VHidEvtIoWrite;
    queueConfig.EvtIoDeviceControl = VHidEvtIoDeviceControl;

    //
    // By default, Static Driver Verifier (SDV) displays a warning if it
    // doesn't find the EvtIoStop callback on a power-managed queue.
    // The 'assume' below causes SDV to suppress this warning. If the driver
    // has not explicitly set PowerManaged to WdfFalse, the framework creates
    // power-managed queues when the device is not a filter driver.  Normally
    // the EvtIoStop is required for power-managed queues, but for this driver
    // it is not needed b/c the driver doesn't hold on to the requests or
    // forward them to other drivers. This driver completes the requests
    // directly in the queue's handlers. If the EvtIoStop callback is not
    // implemented, the framework waits for all driver-owned requests to be
    // done before moving in the Dx/sleep states or before removing the
    // device, which is the correct behavior for this type of driver.
    // If the requests were taking an indeterminate amount of time to complete,
    // or if the driver forwarded the requests to a lower driver/another stack,
    // the queue should have an EvtIoStop/EvtIoResume.
    //
    __analysis_assume(queueConfig.EvtIoStop != 0);
    status = WdfIoQueueCreate(
                 hDevice,
                 &queueConfig,
                 WDF_NO_OBJECT_ATTRIBUTES,
                 &queue
             );
    __analysis_assume(queueConfig.EvtIoStop == 0);

    if (!NT_SUCCESS(status)) {

        KdPrint(("WdfIoQueueCreate failed 0x%x\n", status));
        return status;
    }

    return status;
}

VOID
VHidEvtIoRead(
    WDFQUEUE      Queue,
    WDFREQUEST    Request,
    size_t        Length
)
/*++

Routine Description:

    Performs read from the VHid device. This event is called when the
    framework receives IRP_MJ_READ requests.

Arguments:

    Queue -  Handle to the framework queue object that is associated with the
             I/O request.
    Request - Handle to a framework request object.

    Lenght - Length of the data buffer associated with the request.
                 By default, the queue does not dispatch
                 zero length read & write requests to the driver and instead to
                 complete such requests with status success. So we will never get
                 a zero length request.

Return Value:

  None.

--*/
{
    NTSTATUS    status;
    ULONG_PTR bytesCopied = 0;
    WDFMEMORY memory;

    UNREFERENCED_PARAMETER(Queue);
    UNREFERENCED_PARAMETER(Length);

    PAGED_CODE();

    KdPrint(("VHidEvtIoRead: Request: 0x%p, Queue: 0x%p\n",
             Request, Queue));

    //
    // Get the request memory and perform read operation here
    //
    status = WdfRequestRetrieveOutputMemory(Request, &memory);
    if (NT_SUCCESS(status)) {
        //
        // Copy data into the memory buffer using WdfMemoryCopyFromBuffer
        //
    }

    WdfRequestCompleteWithInformation(Request, status, bytesCopied);
}

VOID
VHidEvtIoWrite(
    WDFQUEUE      Queue,
    WDFREQUEST    Request,
    size_t        Length
)
/*++

Routine Description:

    Performs write to the VHid device. This event is called when the
    framework receives IRP_MJ_WRITE requests.

Arguments:

    Queue -  Handle to the framework queue object that is associated with the
            I/O request.
    Request - Handle to a framework request object.

    Lenght - Length of the data buffer associated with the request.
                 The default property of the queue is to not dispatch
                 zero lenght read & write requests to the driver and
                 complete is with status success. So we will never get
                 a zero length request.

Return Value:

   None
--*/

{
    NTSTATUS    status;
    ULONG_PTR bytesWritten = 0;
    WDFMEMORY memory;
    PUCHAR buffer;
    size_t length = 0;
    HID_XFER_PACKET transferPacket;
    PHID_DEVICE_CONTEXT     deviceContext;
    WDFDEVICE              hDevice;

    UNREFERENCED_PARAMETER(Queue);
    UNREFERENCED_PARAMETER(Length);

    KdPrint(("VHidEvtIoWrite. Request: 0x%p, Queue: 0x%p\n",
             Request, Queue));

    PAGED_CODE();

    //
    // Get the request buffer and perform write operation here
    //
    status = WdfRequestRetrieveInputMemory(Request, &memory);
    if (NT_SUCCESS(status)) {
        //
        // 1) Use WdfMemoryCopyToBuffer to copy data from the request
        // to driver buffer.
        // 2) Or get the buffer pointer from the request by calling
        // WdfRequestRetrieveInputBuffer
        // 3) Or you can get the buffer pointer from the memory handle
        // by calling WdfMemoryGetBuffer.
        //

        buffer = WdfMemoryGetBuffer(memory, &length);
        if (buffer == NULL) {
            WdfRequestComplete(Request, STATUS_INVALID_BUFFER_SIZE);
            return;
        }

        transferPacket.reportId = *buffer;
        transferPacket.reportBufferLen = (ULONG)Length;
        transferPacket.reportBuffer = buffer;

        hDevice = WdfIoQueueGetDevice(Queue);
        deviceContext = GetHidDeviceContext(hDevice);

        status = VhfReadReportSubmit(deviceContext->VhfHandle, &transferPacket);
        if (!NT_SUCCESS(status)) {
            KdPrint(("VhfReadReportSubmit failed %d", status));
        }

        bytesWritten = Length;
    }

    WdfRequestCompleteWithInformation(Request, status, bytesWritten);

}


VOID
VHidEvtIoDeviceControl(
    IN WDFQUEUE     Queue,
    IN WDFREQUEST   Request,
    IN size_t       OutputBufferLength,
    IN size_t       InputBufferLength,
    IN ULONG        IoControlCode
)
/*++
Routine Description:

    This event is called when the framework receives IRP_MJ_DEVICE_CONTROL
    requests from the system.

Arguments:

    Queue - Handle to the framework queue object that is associated
            with the I/O request.
    Request - Handle to a framework request object.

    OutputBufferLength - length of the request's output buffer,
                        if an output buffer is available.
    InputBufferLength - length of the request's input buffer,
                        if an input buffer is available.

    IoControlCode - the driver-defined or system-defined I/O control code
                    (IOCTL) that is associated with the request.

Return Value:

   VOID

--*/
{
    NTSTATUS  status = STATUS_SUCCESS;

    UNREFERENCED_PARAMETER(Queue);
    UNREFERENCED_PARAMETER(OutputBufferLength);
    UNREFERENCED_PARAMETER(InputBufferLength);

    KdPrint(("VHidEvtIoDeviceControl called\n"));

    PAGED_CODE();

    //
    // Use WdfRequestRetrieveInputBuffer and WdfRequestRetrieveOutputBuffer
    // to get the request buffers.
    //

    switch (IoControlCode) {

    default:
        status = STATUS_INVALID_DEVICE_REQUEST;
    }

    //
    // Complete the Request.
    //
    WdfRequestCompleteWithInformation(Request, status, (ULONG_PTR)0);
}

NTSTATUS
VHidEvtDeviceSelfManagedIoInit(
    WDFDEVICE WdfDevice
) {
    PHID_DEVICE_CONTEXT deviceContext;
    NTSTATUS        status;

    PAGED_CODE();

    deviceContext = GetHidDeviceContext(WdfDevice);

    status = VhfStart(deviceContext->VhfHandle);

    if (!NT_SUCCESS(status)) {
        KdPrint(("VhfStart failed %d\n", status));
    }

    return status;
}

VOID
VHidEvtDeviceSelfManagedIoCleanup(
    WDFDEVICE WdfDevice
) {
    PHID_DEVICE_CONTEXT deviceContext;

    PAGED_CODE();

    deviceContext = GetHidDeviceContext(WdfDevice);

    VhfDelete(deviceContext->VhfHandle, TRUE);

    return;
}

NTSTATUS
VHidVhfInitialize(
    WDFDEVICE WdfDevice
) {
    PHID_DEVICE_CONTEXT deviceContext;
    NTSTATUS            status;
    VHF_CONFIG          vhfConfig;

    PAGED_CODE();

    deviceContext = GetHidDeviceContext(WdfDevice);

    VHF_CONFIG_INIT(&vhfConfig,
                    WdfDeviceWdmGetDeviceObject(WdfDevice),
                    deviceContext->HidDescriptor.DescriptorList[0].wReportLength,
                    deviceContext->ReportDescriptor);

    vhfConfig.VhfClientContext = deviceContext;

    status = VhfCreate(&vhfConfig, &deviceContext->VhfHandle);

    if (!NT_SUCCESS(status)) {
        KdPrint(("VhfCreate failed %d", status));
        goto _exit;
    }

_exit:
    return status;
}


