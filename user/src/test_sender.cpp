#include "../include/vhidclient.h"

#include <windows.h>

#include <cwchar>
#include <iomanip>
#include <iostream>
#include <string>

static std::wstring
format_error_message(
    DWORD error
    )
{
    wchar_t* buffer = nullptr;
    DWORD length;
    std::wstring message;

    length = FormatMessageW(
        FORMAT_MESSAGE_ALLOCATE_BUFFER |
            FORMAT_MESSAGE_FROM_SYSTEM |
            FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr,
        error,
        0,
        reinterpret_cast<LPWSTR>(&buffer),
        0,
        nullptr);

    if (length == 0 || buffer == nullptr) {
        return L"unknown error";
    }

    message.assign(buffer, length);
    LocalFree(buffer);

    while (!message.empty() &&
           (message.back() == L'\r' || message.back() == L'\n')) {
        message.pop_back();
    }

    return message;
}

static void
print_error(
    const wchar_t* operation,
    DWORD error
    )
{
    std::wcerr
        << operation
        << L" failed: "
        << error
        << L" ("
        << format_error_message(error)
        << L")"
        << std::endl;
}

static bool
parse_u16(
    const wchar_t* text,
    uint16_t* out_value
    )
{
    wchar_t* end = nullptr;
    unsigned long value;

    if (text == nullptr || out_value == nullptr) {
        return false;
    }

    value = wcstoul(text, &end, 0);
    if (end == text || *end != L'\0' || value > 0xFFFFul) {
        return false;
    }

    *out_value = static_cast<uint16_t>(value);
    return true;
}

static bool
parse_u8(
    const wchar_t* text,
    uint8_t* out_value
    )
{
    uint16_t value;

    if (!parse_u16(text, &value) || value > 0xFFu) {
        return false;
    }

    *out_value = static_cast<uint8_t>(value);
    return true;
}

static void
print_usage()
{
    std::wcout
        << L"usage:" << std::endl
        << L"  test_sender.exe" << std::endl
        << L"  test_sender.exe --tap <hid-usage>" << std::endl
        << L"  test_sender.exe --down <hid-usage>" << std::endl
        << L"  test_sender.exe --up <hid-usage>" << std::endl
        << L"  test_sender.exe --modifiers <mask>" << std::endl
        << L"  test_sender.exe --release-all" << std::endl;
}

int
wmain(
    int argc,
    wchar_t** argv
    )
{
    vhid_handle handle = nullptr;
    vhid_version version = {};
    DWORD error;
    uint16_t usage;
    uint8_t modifiers;
    bool ok;

    if (!vhid_open(&handle)) {
        print_error(L"vhid_open", vhid_get_last_error());
        return 1;
    }

    if (!vhid_get_version(handle, &version)) {
        print_error(L"vhid_get_version", vhid_get_last_error());
        vhid_close(handle);
        return 1;
    }

    ok = true;

    if (argc == 1) {
        std::wcout
            << L"virtual-hid-driver-win11 protocol=0x"
            << std::hex
            << std::setw(8)
            << std::setfill(L'0')
            << version.protocol_version
            << L" capabilities=0x"
            << std::setw(8)
            << version.capabilities
            << std::endl;

        vhid_close(handle);
        return 0;
    } else if (argc == 3 && wcscmp(argv[1], L"--tap") == 0) {
        if (!parse_u16(argv[2], &usage)) {
            print_usage();
            vhid_close(handle);
            return 2;
        }

        ok = vhid_keyboard_key_down(handle, usage);
        if (ok) {
            Sleep(50);
            ok = vhid_keyboard_key_up(handle, usage);
        }
    } else if (argc == 3 && wcscmp(argv[1], L"--down") == 0) {
        if (!parse_u16(argv[2], &usage)) {
            print_usage();
            vhid_close(handle);
            return 2;
        }

        ok = vhid_keyboard_key_down(handle, usage);
    } else if (argc == 3 && wcscmp(argv[1], L"--up") == 0) {
        if (!parse_u16(argv[2], &usage)) {
            print_usage();
            vhid_close(handle);
            return 2;
        }

        ok = vhid_keyboard_key_up(handle, usage);
    } else if (argc == 3 && wcscmp(argv[1], L"--modifiers") == 0) {
        if (!parse_u8(argv[2], &modifiers)) {
            print_usage();
            vhid_close(handle);
            return 2;
        }

        ok = vhid_keyboard_set_modifiers(handle, modifiers);
    } else if (argc == 2 && wcscmp(argv[1], L"--release-all") == 0) {
        ok = vhid_keyboard_release_all(handle);
    } else {
        print_usage();
        vhid_close(handle);
        return 2;
    }

    if (!ok) {
        error = vhid_get_last_error();
        print_error(L"keyboard command", error);
        vhid_close(handle);
        return 1;
    }

    std::wcout
        << L"ok"
        << std::endl;

    vhid_close(handle);
    return 0;
}
