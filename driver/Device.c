#include <initguid.h>

#include "Device.h"
#include "Ioctl.h"
#include "Keyboard.h"

#ifdef ALLOC_PRAGMA
#pragma alloc_text(PAGE, VhidEvtDeviceAdd)
#pragma alloc_text(PAGE, VhidEvtDeviceContextCleanup)
#endif

NTSTATUS
VhidEvtDeviceAdd(
    _In_ WDFDRIVER Driver,
    _Inout_ PWDFDEVICE_INIT DeviceInit
    )
{
    WDF_OBJECT_ATTRIBUTES deviceAttributes;
    WDFDEVICE device;
    PVHID_DEVICE_CONTEXT deviceContext;
    NTSTATUS status;

    PAGED_CODE();

    UNREFERENCED_PARAMETER(Driver);

    WdfDeviceInitSetIoType(DeviceInit, WdfDeviceIoBuffered);

    WDF_OBJECT_ATTRIBUTES_INIT_CONTEXT_TYPE(&deviceAttributes, VHID_DEVICE_CONTEXT);
    deviceAttributes.EvtCleanupCallback = VhidEvtDeviceContextCleanup;

    status = WdfDeviceCreate(&DeviceInit, &deviceAttributes, &device);
    if (!NT_SUCCESS(status)) {
        return status;
    }

    deviceContext = VhidGetDeviceContext(device);
    deviceContext->ProtocolVersion = VHID_WIN11_PROTOCOL_VERSION;
    deviceContext->Capabilities = VHID_WIN11_CAP_KEYBOARD;
    deviceContext->VhfHandle = NULL;
    VhidKeyboardResetState(deviceContext);

    status = WdfDeviceCreateDeviceInterface(
        device,
        &GUID_DEVINTERFACE_VIRTUAL_HID_DRIVER_WIN11,
        NULL);
    if (!NT_SUCCESS(status)) {
        return status;
    }

    status = VhidKeyboardInitializeVhf(device);
    if (!NT_SUCCESS(status)) {
        return status;
    }

    return VhidCreateDefaultQueue(device);
}

VOID
VhidEvtDeviceContextCleanup(
    _In_ WDFOBJECT DeviceObject
    )
{
    PAGED_CODE();

    VhidKeyboardCleanupVhf((WDFDEVICE)DeviceObject);
}
