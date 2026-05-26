#include "../include/vhidclient.h"

#include <initguid.h>

#include <setupapi.h>
#include <vector>

#include "../../include/VirtualHidDriverWin11Ioctl.h"

#pragma comment(lib, "setupapi.lib")

static thread_local DWORD g_last_error = ERROR_SUCCESS;

static void
vhid_set_last_error(
    DWORD error
    )
{
    g_last_error = error;
    SetLastError(error);
}

DWORD
vhid_get_last_error(void)
{
    return g_last_error;
}

bool
vhid_open(
    vhid_handle* out_handle
    )
{
    HDEVINFO deviceInfo;
    SP_DEVICE_INTERFACE_DATA interfaceData;
    DWORD requiredSize;
    std::vector<BYTE> detailBuffer;
    PSP_DEVICE_INTERFACE_DETAIL_DATA_W detailData;
    HANDLE deviceHandle;

    if (out_handle == nullptr) {
        vhid_set_last_error(ERROR_INVALID_PARAMETER);
        return false;
    }

    *out_handle = nullptr;

    deviceInfo = SetupDiGetClassDevsW(
        &GUID_DEVINTERFACE_VIRTUAL_HID_DRIVER_WIN11,
        nullptr,
        nullptr,
        DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
    if (deviceInfo == INVALID_HANDLE_VALUE) {
        vhid_set_last_error(GetLastError());
        return false;
    }

    interfaceData.cbSize = static_cast<DWORD>(sizeof(interfaceData));

    if (!SetupDiEnumDeviceInterfaces(
            deviceInfo,
            nullptr,
            &GUID_DEVINTERFACE_VIRTUAL_HID_DRIVER_WIN11,
            0,
            &interfaceData)) {
        vhid_set_last_error(GetLastError());
        SetupDiDestroyDeviceInfoList(deviceInfo);
        return false;
    }

    requiredSize = 0;
    SetupDiGetDeviceInterfaceDetailW(
        deviceInfo,
        &interfaceData,
        nullptr,
        0,
        &requiredSize,
        nullptr);

    if (requiredSize == 0) {
        vhid_set_last_error(GetLastError());
        SetupDiDestroyDeviceInfoList(deviceInfo);
        return false;
    }

    detailBuffer.resize(requiredSize);
    detailData = reinterpret_cast<PSP_DEVICE_INTERFACE_DETAIL_DATA_W>(detailBuffer.data());
    detailData->cbSize = static_cast<DWORD>(sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W));

    if (!SetupDiGetDeviceInterfaceDetailW(
            deviceInfo,
            &interfaceData,
            detailData,
            requiredSize,
            nullptr,
            nullptr)) {
        vhid_set_last_error(GetLastError());
        SetupDiDestroyDeviceInfoList(deviceInfo);
        return false;
    }

    deviceHandle = CreateFileW(
        detailData->DevicePath,
        GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        nullptr);

    SetupDiDestroyDeviceInfoList(deviceInfo);

    if (deviceHandle == INVALID_HANDLE_VALUE) {
        vhid_set_last_error(GetLastError());
        return false;
    }

    *out_handle = deviceHandle;
    vhid_set_last_error(ERROR_SUCCESS);
    return true;
}

void
vhid_close(
    vhid_handle handle
    )
{
    if (handle != nullptr && handle != INVALID_HANDLE_VALUE) {
        CloseHandle(static_cast<HANDLE>(handle));
    }
}

bool
vhid_get_version(
    vhid_handle handle,
    vhid_version* out_version
    )
{
    VHID_WIN11_VERSION_INFO versionInfo = {};
    DWORD bytesReturned;

    if (handle == nullptr || handle == INVALID_HANDLE_VALUE || out_version == nullptr) {
        vhid_set_last_error(ERROR_INVALID_PARAMETER);
        return false;
    }

    versionInfo.Size = static_cast<ULONG>(sizeof(versionInfo));
    bytesReturned = 0;

    if (!DeviceIoControl(
            static_cast<HANDLE>(handle),
            IOCTL_VHID_WIN11_GET_VERSION,
            nullptr,
            0,
            &versionInfo,
            static_cast<DWORD>(sizeof(versionInfo)),
            &bytesReturned,
            nullptr)) {
        vhid_set_last_error(GetLastError());
        return false;
    }

    if (bytesReturned < static_cast<DWORD>(sizeof(versionInfo)) ||
        versionInfo.Size != static_cast<ULONG>(sizeof(versionInfo)) ||
        versionInfo.ProtocolVersion == 0) {
        vhid_set_last_error(ERROR_INVALID_DATA);
        return false;
    }

    out_version->protocol_version = versionInfo.ProtocolVersion;
    out_version->capabilities = versionInfo.Capabilities;

    vhid_set_last_error(ERROR_SUCCESS);
    return true;
}

static bool
vhid_send_keyboard_event(
    vhid_handle handle,
    USHORT usage,
    UCHAR action,
    UCHAR modifiers,
    USHORT flags
    )
{
    VHID_WIN11_KEYBOARD_EVENT event = {};
    DWORD bytesReturned;

    if (handle == nullptr || handle == INVALID_HANDLE_VALUE) {
        vhid_set_last_error(ERROR_INVALID_PARAMETER);
        return false;
    }

    event.Size = static_cast<ULONG>(sizeof(event));
    event.ProtocolVersion = VHID_WIN11_PROTOCOL_VERSION;
    event.UsagePage = VHID_WIN11_USAGE_PAGE_KEYBOARD;
    event.Usage = usage;
    event.Action = action;
    event.Modifiers = modifiers;
    event.Flags = flags;

    bytesReturned = 0;

    if (!DeviceIoControl(
            static_cast<HANDLE>(handle),
            IOCTL_VHID_WIN11_KEYBOARD_EVENT,
            &event,
            static_cast<DWORD>(sizeof(event)),
            nullptr,
            0,
            &bytesReturned,
            nullptr)) {
        vhid_set_last_error(GetLastError());
        return false;
    }

    vhid_set_last_error(ERROR_SUCCESS);
    return true;
}

bool
vhid_keyboard_key_down(
    vhid_handle handle,
    uint16_t usage
    )
{
    return vhid_send_keyboard_event(
        handle,
        usage,
        VhidKeyboardActionKeyDown,
        0,
        0);
}

bool
vhid_keyboard_key_up(
    vhid_handle handle,
    uint16_t usage
    )
{
    return vhid_send_keyboard_event(
        handle,
        usage,
        VhidKeyboardActionKeyUp,
        0,
        0);
}

bool
vhid_keyboard_set_modifiers(
    vhid_handle handle,
    uint8_t modifiers
    )
{
    return vhid_send_keyboard_event(
        handle,
        VHID_WIN11_KEYBOARD_USAGE_NONE,
        VhidKeyboardActionSetState,
        modifiers,
        VHID_WIN11_KEYBOARD_FLAG_MODIFIERS_VALID);
}

bool
vhid_keyboard_release_all(
    vhid_handle handle
    )
{
    DWORD bytesReturned;

    if (handle == nullptr || handle == INVALID_HANDLE_VALUE) {
        vhid_set_last_error(ERROR_INVALID_PARAMETER);
        return false;
    }

    bytesReturned = 0;

    if (!DeviceIoControl(
            static_cast<HANDLE>(handle),
            IOCTL_VHID_WIN11_KEYBOARD_RELEASE_ALL,
            nullptr,
            0,
            nullptr,
            0,
            &bytesReturned,
            nullptr)) {
        vhid_set_last_error(GetLastError());
        return false;
    }

    vhid_set_last_error(ERROR_SUCCESS);
    return true;
}
