#include "Keyboard.h"

#include "Reports.h"

#ifdef ALLOC_PRAGMA
#pragma alloc_text(PAGE, VhidKeyboardInitializeVhf)
#pragma alloc_text(PAGE, VhidKeyboardCleanupVhf)
#endif

static BOOLEAN
VhidKeyboardIsModifierUsage(
    _In_ USHORT Usage
    )
{
    return (BOOLEAN)(
        Usage >= VHID_WIN11_KEYBOARD_USAGE_LEFT_CONTROL &&
        Usage <= VHID_WIN11_KEYBOARD_USAGE_RIGHT_GUI);
}

static BOOLEAN
VhidKeyboardIsNormalKeyUsage(
    _In_ USHORT Usage
    )
{
    return (BOOLEAN)(
        Usage >= VHID_WIN11_KEYBOARD_USAGE_MIN_KEY &&
        Usage <= VHID_WIN11_KEYBOARD_USAGE_MAX_KEY);
}

static UCHAR
VhidKeyboardModifierMask(
    _In_ USHORT Usage
    )
{
    return (UCHAR)(1u << (Usage - VHID_WIN11_KEYBOARD_USAGE_LEFT_CONTROL));
}

static NTSTATUS
VhidKeyboardSubmitReport(
    _In_ PVHID_DEVICE_CONTEXT DeviceContext
    )
{
    UCHAR report[VHID_KEYBOARD_REPORT_SIZE];
    HID_XFER_PACKET transferPacket;

    if (DeviceContext->VhfHandle == NULL) {
        return STATUS_DEVICE_NOT_READY;
    }

    RtlZeroMemory(report, sizeof(report));
    report[0] = DeviceContext->KeyboardModifiers;
    RtlCopyMemory(&report[2], DeviceContext->KeyboardKeys, sizeof(DeviceContext->KeyboardKeys));

    RtlZeroMemory(&transferPacket, sizeof(transferPacket));
    transferPacket.reportBuffer = report;
    transferPacket.reportBufferLen = (ULONG)sizeof(report);
    transferPacket.reportId = 0;

    return VhfReadReportSubmit(DeviceContext->VhfHandle, &transferPacket);
}

static NTSTATUS
VhidKeyboardKeyDown(
    _Inout_ PVHID_DEVICE_CONTEXT DeviceContext,
    _In_ USHORT Usage
    )
{
    ULONG index;

    if (VhidKeyboardIsModifierUsage(Usage)) {
        DeviceContext->KeyboardModifiers |= VhidKeyboardModifierMask(Usage);
        return STATUS_SUCCESS;
    }

    if (!VhidKeyboardIsNormalKeyUsage(Usage)) {
        return STATUS_INVALID_PARAMETER;
    }

    for (index = 0; index < VHID_WIN11_KEYBOARD_MAX_KEYS; index++) {
        if (DeviceContext->KeyboardKeys[index] == (UCHAR)Usage) {
            return STATUS_SUCCESS;
        }
    }

    for (index = 0; index < VHID_WIN11_KEYBOARD_MAX_KEYS; index++) {
        if (DeviceContext->KeyboardKeys[index] == VHID_WIN11_KEYBOARD_USAGE_NONE) {
            DeviceContext->KeyboardKeys[index] = (UCHAR)Usage;
            return STATUS_SUCCESS;
        }
    }

    return STATUS_BUFFER_OVERFLOW;
}

static NTSTATUS
VhidKeyboardKeyUp(
    _Inout_ PVHID_DEVICE_CONTEXT DeviceContext,
    _In_ USHORT Usage
    )
{
    ULONG index;

    if (VhidKeyboardIsModifierUsage(Usage)) {
        DeviceContext->KeyboardModifiers &= (UCHAR)~VhidKeyboardModifierMask(Usage);
        return STATUS_SUCCESS;
    }

    if (!VhidKeyboardIsNormalKeyUsage(Usage)) {
        return STATUS_INVALID_PARAMETER;
    }

    for (index = 0; index < VHID_WIN11_KEYBOARD_MAX_KEYS; index++) {
        if (DeviceContext->KeyboardKeys[index] == (UCHAR)Usage) {
            DeviceContext->KeyboardKeys[index] = VHID_WIN11_KEYBOARD_USAGE_NONE;
            return STATUS_SUCCESS;
        }
    }

    return STATUS_SUCCESS;
}

NTSTATUS
VhidKeyboardInitializeVhf(
    _In_ WDFDEVICE Device
    )
{
    VHF_CONFIG vhfConfig;
    PVHID_DEVICE_CONTEXT deviceContext;
    NTSTATUS status;

    PAGED_CODE();

    deviceContext = VhidGetDeviceContext(Device);

    VHF_CONFIG_INIT(
        &vhfConfig,
        WdfDeviceWdmGetDeviceObject(Device),
        (USHORT)sizeof(VhidKeyboardReportDescriptor),
        (PUCHAR)VhidKeyboardReportDescriptor);

    vhfConfig.VhfClientContext = deviceContext;
    vhfConfig.VendorID = 0;
    vhfConfig.ProductID = 1;
    vhfConfig.VersionNumber = 1;

    status = VhfCreate(&vhfConfig, &deviceContext->VhfHandle);
    if (!NT_SUCCESS(status)) {
        deviceContext->VhfHandle = NULL;
        return status;
    }

    status = VhfStart(deviceContext->VhfHandle);
    if (!NT_SUCCESS(status)) {
        VhfDelete(deviceContext->VhfHandle, TRUE);
        deviceContext->VhfHandle = NULL;
    }

    return status;
}

VOID
VhidKeyboardCleanupVhf(
    _In_ WDFDEVICE Device
    )
{
    PVHID_DEVICE_CONTEXT deviceContext;

    PAGED_CODE();

    deviceContext = VhidGetDeviceContext(Device);
    if (deviceContext->VhfHandle != NULL) {
        VhfDelete(deviceContext->VhfHandle, TRUE);
        deviceContext->VhfHandle = NULL;
    }
}

VOID
VhidKeyboardResetState(
    _Inout_ PVHID_DEVICE_CONTEXT DeviceContext
    )
{
    DeviceContext->KeyboardModifiers = 0;
    RtlZeroMemory(DeviceContext->KeyboardKeys, sizeof(DeviceContext->KeyboardKeys));
}

NTSTATUS
VhidKeyboardReleaseAll(
    _Inout_ PVHID_DEVICE_CONTEXT DeviceContext
    )
{
    UCHAR originalModifiers;
    UCHAR originalKeys[VHID_WIN11_KEYBOARD_MAX_KEYS];
    NTSTATUS status;

    originalModifiers = DeviceContext->KeyboardModifiers;
    RtlCopyMemory(originalKeys, DeviceContext->KeyboardKeys, sizeof(originalKeys));

    VhidKeyboardResetState(DeviceContext);
    status = VhidKeyboardSubmitReport(DeviceContext);
    if (!NT_SUCCESS(status)) {
        DeviceContext->KeyboardModifiers = originalModifiers;
        RtlCopyMemory(DeviceContext->KeyboardKeys, originalKeys, sizeof(originalKeys));
    }

    return status;
}

NTSTATUS
VhidKeyboardHandleEvent(
    _Inout_ PVHID_DEVICE_CONTEXT DeviceContext,
    _In_ const VHID_WIN11_KEYBOARD_EVENT* Event
    )
{
    UCHAR originalModifiers;
    UCHAR originalKeys[VHID_WIN11_KEYBOARD_MAX_KEYS];
    NTSTATUS status;

    if (Event->Size != (ULONG)sizeof(*Event) ||
        Event->ProtocolVersion != VHID_WIN11_PROTOCOL_VERSION ||
        Event->UsagePage != VHID_WIN11_USAGE_PAGE_KEYBOARD) {
        return STATUS_INVALID_PARAMETER;
    }

    if ((Event->Flags & ~VHID_WIN11_KEYBOARD_FLAGS_VALID_MASK) != 0) {
        return STATUS_INVALID_PARAMETER;
    }

    switch (Event->Action) {
    case VhidKeyboardActionKeyDown:
    case VhidKeyboardActionKeyUp:
        if (!VhidKeyboardIsModifierUsage(Event->Usage) &&
            !VhidKeyboardIsNormalKeyUsage(Event->Usage)) {
            return STATUS_INVALID_PARAMETER;
        }
        break;

    case VhidKeyboardActionSetState:
        if ((Event->Flags & VHID_WIN11_KEYBOARD_FLAG_MODIFIERS_VALID) == 0 ||
            Event->Usage != VHID_WIN11_KEYBOARD_USAGE_NONE) {
            return STATUS_INVALID_PARAMETER;
        }
        break;

    default:
        return STATUS_INVALID_PARAMETER;
    }

    originalModifiers = DeviceContext->KeyboardModifiers;
    RtlCopyMemory(originalKeys, DeviceContext->KeyboardKeys, sizeof(originalKeys));

    if ((Event->Flags & VHID_WIN11_KEYBOARD_FLAG_MODIFIERS_VALID) != 0) {
        DeviceContext->KeyboardModifiers = Event->Modifiers;
    }

    switch (Event->Action) {
    case VhidKeyboardActionKeyDown:
        status = VhidKeyboardKeyDown(DeviceContext, Event->Usage);
        break;

    case VhidKeyboardActionKeyUp:
        status = VhidKeyboardKeyUp(DeviceContext, Event->Usage);
        break;

    case VhidKeyboardActionSetState:
        status = STATUS_SUCCESS;
        break;

    default:
        status = STATUS_INVALID_PARAMETER;
        break;
    }

    if (!NT_SUCCESS(status)) {
        DeviceContext->KeyboardModifiers = originalModifiers;
        RtlCopyMemory(DeviceContext->KeyboardKeys, originalKeys, sizeof(originalKeys));
        return status;
    }

    status = VhidKeyboardSubmitReport(DeviceContext);
    if (!NT_SUCCESS(status)) {
        DeviceContext->KeyboardModifiers = originalModifiers;
        RtlCopyMemory(DeviceContext->KeyboardKeys, originalKeys, sizeof(originalKeys));
    }

    return status;
}
