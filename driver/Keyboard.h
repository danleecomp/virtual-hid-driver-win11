#pragma once

#include "Device.h"

#define VHID_KEYBOARD_REPORT_SIZE 8

NTSTATUS
VhidKeyboardInitializeVhf(
    _In_ WDFDEVICE Device
    );

VOID
VhidKeyboardCleanupVhf(
    _In_ WDFDEVICE Device
    );

VOID
VhidKeyboardResetState(
    _Inout_ PVHID_DEVICE_CONTEXT DeviceContext
    );

NTSTATUS
VhidKeyboardHandleEvent(
    _Inout_ PVHID_DEVICE_CONTEXT DeviceContext,
    _In_ const VHID_WIN11_KEYBOARD_EVENT* Event
    );

NTSTATUS
VhidKeyboardReleaseAll(
    _Inout_ PVHID_DEVICE_CONTEXT DeviceContext
    );
