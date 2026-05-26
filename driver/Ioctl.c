#include "Ioctl.h"

#include "Device.h"
#include "Keyboard.h"

#ifdef ALLOC_PRAGMA
#pragma alloc_text(PAGE, VhidCreateDefaultQueue)
#endif

static NTSTATUS
VhidHandleGetVersion(
    _In_ WDFQUEUE Queue,
    _In_ WDFREQUEST Request,
    _Out_ size_t* BytesReturned
    )
{
    WDFDEVICE device;
    PVHID_DEVICE_CONTEXT deviceContext;
    PVHID_WIN11_VERSION_INFO versionInfo;
    NTSTATUS status;

    *BytesReturned = 0;

    status = WdfRequestRetrieveOutputBuffer(
        Request,
        sizeof(VHID_WIN11_VERSION_INFO),
        (PVOID*)&versionInfo,
        NULL);
    if (!NT_SUCCESS(status)) {
        return status;
    }

    device = WdfIoQueueGetDevice(Queue);
    deviceContext = VhidGetDeviceContext(device);

    RtlZeroMemory(versionInfo, sizeof(*versionInfo));
    versionInfo->Size = (ULONG)sizeof(*versionInfo);
    versionInfo->ProtocolVersion = deviceContext->ProtocolVersion;
    versionInfo->Capabilities = deviceContext->Capabilities;

    *BytesReturned = sizeof(*versionInfo);
    return STATUS_SUCCESS;
}

static NTSTATUS
VhidHandleKeyboardEvent(
    _In_ WDFQUEUE Queue,
    _In_ WDFREQUEST Request
    )
{
    WDFDEVICE device;
    PVHID_DEVICE_CONTEXT deviceContext;
    PVHID_WIN11_KEYBOARD_EVENT event;
    NTSTATUS status;

    status = WdfRequestRetrieveInputBuffer(
        Request,
        sizeof(VHID_WIN11_KEYBOARD_EVENT),
        (PVOID*)&event,
        NULL);
    if (!NT_SUCCESS(status)) {
        return status;
    }

    device = WdfIoQueueGetDevice(Queue);
    deviceContext = VhidGetDeviceContext(device);

    return VhidKeyboardHandleEvent(deviceContext, event);
}

static NTSTATUS
VhidHandleKeyboardReleaseAll(
    _In_ WDFQUEUE Queue
    )
{
    WDFDEVICE device;
    PVHID_DEVICE_CONTEXT deviceContext;

    device = WdfIoQueueGetDevice(Queue);
    deviceContext = VhidGetDeviceContext(device);

    return VhidKeyboardReleaseAll(deviceContext);
}

NTSTATUS
VhidCreateDefaultQueue(
    _In_ WDFDEVICE Device
    )
{
    WDF_IO_QUEUE_CONFIG queueConfig;

    PAGED_CODE();

    WDF_IO_QUEUE_CONFIG_INIT_DEFAULT_QUEUE(
        &queueConfig,
        WdfIoQueueDispatchSequential);

    queueConfig.EvtIoDeviceControl = VhidEvtIoDeviceControl;

    return WdfIoQueueCreate(
        Device,
        &queueConfig,
        WDF_NO_OBJECT_ATTRIBUTES,
        WDF_NO_HANDLE);
}

VOID
VhidEvtIoDeviceControl(
    _In_ WDFQUEUE Queue,
    _In_ WDFREQUEST Request,
    _In_ size_t OutputBufferLength,
    _In_ size_t InputBufferLength,
    _In_ ULONG IoControlCode
    )
{
    NTSTATUS status;
    size_t bytesReturned;

    UNREFERENCED_PARAMETER(Queue);
    UNREFERENCED_PARAMETER(OutputBufferLength);
    UNREFERENCED_PARAMETER(InputBufferLength);

    bytesReturned = 0;

    switch (IoControlCode) {
    case IOCTL_VHID_WIN11_GET_VERSION:
        status = VhidHandleGetVersion(Queue, Request, &bytesReturned);
        break;

    case IOCTL_VHID_WIN11_KEYBOARD_EVENT:
        status = VhidHandleKeyboardEvent(Queue, Request);
        break;

    case IOCTL_VHID_WIN11_KEYBOARD_RELEASE_ALL:
        status = VhidHandleKeyboardReleaseAll(Queue);
        break;

    default:
        status = STATUS_INVALID_DEVICE_REQUEST;
        break;
    }

    WdfRequestCompleteWithInformation(Request, status, bytesReturned);
}
