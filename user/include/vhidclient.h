#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void* vhid_handle;

typedef struct vhid_version {
    uint32_t protocol_version;
    uint32_t capabilities;
} vhid_version;

bool vhid_open(vhid_handle* out_handle);
void vhid_close(vhid_handle handle);
bool vhid_get_version(vhid_handle handle, vhid_version* out_version);
bool vhid_keyboard_key_down(vhid_handle handle, uint16_t usage);
bool vhid_keyboard_key_up(vhid_handle handle, uint16_t usage);
bool vhid_keyboard_set_modifiers(vhid_handle handle, uint8_t modifiers);
bool vhid_keyboard_release_all(vhid_handle handle);
DWORD vhid_get_last_error(void);

#ifdef __cplusplus
}
#endif
