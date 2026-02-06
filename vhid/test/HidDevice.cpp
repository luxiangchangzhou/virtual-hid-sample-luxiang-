#include <windows.h>
#include <stdio.h>
#include <cfgmgr32.h>
#include "common.h"
#include "initguid.h"
#include "HidDevice.h"

//
// Define an Interface Guid for vhid device class.
// This GUID is used to register (IoRegisterDeviceInterface)
// an instance of an interface so that user application
// can control the vhid device.
//

DEFINE_GUID(GUID_DEVINTERFACE_VHID,
            0x8888F630, 0x72B2, 0x11d2, 0xB8, 0x52, 0x00, 0xC0, 0x4F, 0xAD, 0x51, 0x71);
//{8888F630-72B2-11d2-B852-00C04FAD5171}


HANDLE g_hFile = NULL;

BOOLEAN
FindMatchingDevice(
    _Out_ HANDLE* Handle
) {
    CONFIGRET cr = CR_SUCCESS;
    PWSTR deviceInterfaceList = NULL;
    ULONG deviceInterfaceListLength = 0;
    PWSTR currentInterface;
    BOOLEAN bRet = FALSE;
    HANDLE devHandle = INVALID_HANDLE_VALUE;
    GUID DevInterface = GUID_DEVINTERFACE_VHID;

    if (NULL == Handle) {
        printf("Error: Invalid device handle parameter\n");
        return FALSE;
    }

    *Handle = INVALID_HANDLE_VALUE;

    cr = CM_Get_Device_Interface_List_Size(
             &deviceInterfaceListLength,
             &DevInterface,
             NULL,
             CM_GET_DEVICE_INTERFACE_LIST_PRESENT);
    if (cr != CR_SUCCESS) {
        printf("Error 0x%x retrieving device interface list size.\n", cr);
        goto clean0;
    }

    if (deviceInterfaceListLength <= 1) {
        bRet = FALSE;
        printf("Error: No active device interfaces found.\n"
               " Is the sample driver loaded?");
        goto clean0;
    }

    deviceInterfaceList = (PWSTR)malloc(deviceInterfaceListLength * sizeof(WCHAR));
    if (deviceInterfaceList == NULL) {
        printf("Error allocating memory for device interface list.\n");
        goto clean0;
    }
    ZeroMemory(deviceInterfaceList, deviceInterfaceListLength * sizeof(WCHAR));

    cr = CM_Get_Device_Interface_List(
             &DevInterface,
             NULL,
             deviceInterfaceList,
             deviceInterfaceListLength,
             CM_GET_DEVICE_INTERFACE_LIST_PRESENT);
    if (cr != CR_SUCCESS) {
        printf("Error 0x%x retrieving device interface list.\n", cr);
        goto clean0;
    }

    //
    // Enumerate devices of this interface class
    //
    printf("\n....looking for our HID device\n");

    for (currentInterface = deviceInterfaceList;
            *currentInterface;
            currentInterface += wcslen(currentInterface) + 1) {

        printf("Trying %S\n", currentInterface);
        devHandle = CreateFile(currentInterface,
                               GENERIC_READ | GENERIC_WRITE,
                               FILE_SHARE_READ | FILE_SHARE_WRITE,
                               NULL, // no SECURITY_ATTRIBUTES structure
                               OPEN_EXISTING, // No special create flags
                               0, // No special attributes
                               NULL); // No template file

        if (INVALID_HANDLE_VALUE == devHandle) {
            printf("Warning: CreateFile failed: %d\n", GetLastError());
            continue;
        }

        bRet = TRUE;
        *Handle = devHandle;
    }

clean0:
    if (deviceInterfaceList != NULL) {
        free(deviceInterfaceList);
    }
    if (CR_SUCCESS != cr) {
        bRet = FALSE;
    }
    return bRet;
}


BOOL OpenHidInjectorDevice() {
    BOOL success = FindMatchingDevice(&g_hFile);
    if (!success) {
        g_hFile = NULL;
    }
    return success;
}

void CloseHidInjectorDevice() {
    if (g_hFile != NULL) {
        CloseHandle(g_hFile);
        g_hFile = NULL;
    }
}
