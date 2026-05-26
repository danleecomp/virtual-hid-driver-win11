#pragma once

#include "VirtualHidDriverWin11.h"

NTSTATUS
VhidCreateDefaultQueue(
    _In_ WDFDEVICE Device
    );

EVT_WDF_IO_QUEUE_IO_DEVICE_CONTROL VhidEvtIoDeviceControl;
