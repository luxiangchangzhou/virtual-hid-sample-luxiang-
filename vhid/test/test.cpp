
#include <windows.h>
#include "common.h"
#include "HidDevice.h"
#include <stdio.h>
#include <time.h>


BOOLEAN
SendTestInput(
    HANDLE File
);

//
// Implementation
//
INT __cdecl
main(
    _In_ ULONG argc,
    _In_reads_(argc) PCHAR argv[]
) {
    HANDLE file = INVALID_HANDLE_VALUE;
    BOOLEAN found = FALSE;
    BOOLEAN bSuccess = FALSE;


    UNREFERENCED_PARAMETER(argc);
    UNREFERENCED_PARAMETER(argv);

    srand((unsigned)time(NULL));

    found = OpenHidInjectorDevice();
    if (found) {
        printf("...sending control request to our device\n");
        Sleep(1000);
        bSuccess = SendTestInput(g_hFile);
        if (bSuccess == FALSE) {
            goto cleanup;
        }
        printf("done...sending control request to our device\n");

    } else {
        printf("Failure: Could not find our HID device \n");
    }

cleanup:

    if (found && bSuccess == FALSE) {
        printf("****** Failure: one or more commands to device failed *******\n");
    }

    if (file != INVALID_HANDLE_VALUE) {
        CloseHandle(file);
    }

    return (bSuccess ? 0 : 1);
}
BOOLEAN SendReport(
    HANDLE File,
    void* Data,
    DWORD  Size
) {
    DWORD BytesWritten = 0;

    BOOL ret = WriteFile(
                   File,
                   Data,
                   Size,
                   &BytesWritten,
                   NULL
               );

    return ret;
}



BOOLEAN
SendTestInput(
    HANDLE File
) {
    // Uncomment out the block to see how to inject various inputs

    //The following tests show how to inject a single touch event.
    //SendSingleTouch(g_hFile, 0, 320, 200, POINTER_FLAG_INCONTACT);
    //SendSingleTouch(g_hFile, 0, 320, 200, 0);



    //测试亮度

    for (int i = 0; i < 5; i++) {
        Sleep(1000);
        HIDINJECTOR_INPUT_REPORT consumerInput = { 0 };
        consumerInput.Report.ConsumerReport.Usage = 0xe9;//音量
        consumerInput.ReportId = BRIGHTNESS_REPOET_ID;

        BOOL ret = SendReport(File, &consumerInput, sizeof(consumerInput));
        consumerInput.Report.ConsumerReport.Usage = 0;

        ret = SendReport(File, &consumerInput, sizeof(consumerInput));
    }


    //亮度
    {

        HIDINJECTOR_INPUT_REPORT consumerInput = { 0 };
        consumerInput.Report.ConsumerReport.Usage = DISPLAY_BRIGHTNESS_INCREMENT;
        consumerInput.ReportId = BRIGHTNESS_REPOET_ID;

        BOOL ret = SendReport(File, &consumerInput, sizeof(consumerInput));
        consumerInput.Report.ConsumerReport.Usage = 0;

        ret = SendReport(File, &consumerInput, sizeof(consumerInput));


    }


    return TRUE;
}

