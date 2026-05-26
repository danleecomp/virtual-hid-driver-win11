#pragma once

#include "VirtualHidDriverWin11.h"

typedef struct _VHID_DEVICE_CONTEXT {
    VHFHANDLE VhfHandle;
    ULONG ProtocolVersion;
    ULONG Capabilities;
    UCHAR KeyboardModifiers;
    UCHAR KeyboardKeys[VHID_WIN11_KEYBOARD_MAX_KEYS];
} VHID_DEVICE_CONTEXT, *PVHID_DEVICE_CONTEXT;

WDF_DECLARE_CONTEXT_TYPE_WITH_NAME(VHID_DEVICE_CONTEXT, VhidGetDeviceContext)

EVT_WDF_DRIVER_DEVICE_ADD VhidEvtDeviceAdd;
EVT_WDF_OBJECT_CONTEXT_CLEANUP VhidEvtDeviceContextCleanup;
