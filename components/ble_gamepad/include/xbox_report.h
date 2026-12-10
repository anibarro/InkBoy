#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Xbox Wireless Controller over BLE (models 1708, 1797 and 1914 on firmware
 * 5.15 or newer). Input report 1 is 16 bytes: four little-endian 16-bit stick
 * axes (0 = left/up), two 10-bit triggers, a hat switch (1 = up, clockwise to
 * 8, 0 = centred) and three button bytes. */
enum { XBOX_REPORT_ID = 1, XBOX_REPORT_MIN_LENGTH = 15, XBOX_VENDOR_ID = 0x045E };

/* Bits match the InkBoy controller's published wiring, so the default button
 * mapping and the Map buttons wizard work unchanged. */
enum {
    XBOX_PAD_DOWN = 0x01, XBOX_PAD_LEFT = 0x02, XBOX_PAD_UP = 0x04, XBOX_PAD_RIGHT = 0x08,
    XBOX_PAD_SELECT = 0x10, XBOX_PAD_B = 0x20, XBOX_PAD_A = 0x40, XBOX_PAD_START = 0x80,
};

/* True for a device that names itself an Xbox controller or carries
 * Microsoft's vendor id. name may be NULL. */
bool xbox_report_is_xbox(const char *name, uint16_t vendor_id);

/* Converts one input report into the 8-bit mask above: D-pad or left stick
 * for directions, A, B, View as Select and Menu as Start. Returns 0 for a
 * report that is too short. */
uint8_t xbox_report_buttons(const uint8_t *data, size_t length);
