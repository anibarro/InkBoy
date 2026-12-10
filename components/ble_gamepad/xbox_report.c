#include "xbox_report.h"
#include <string.h>

enum {
    STICK_LX = 0, STICK_LY = 2, HAT = 12, BUTTONS_MAIN = 13, BUTTONS_CENTER = 14,
    MAIN_A = 0x01, MAIN_B = 0x02, CENTER_VIEW = 0x04, CENTER_MENU = 0x08,
    /* About half of the stick's travel from centre, so resting drift never moves the cursor. */
    STICK_LOW = 0x4000, STICK_HIGH = 0xC000,
};

bool xbox_report_is_xbox(const char *name, uint16_t vendor_id)
{
    return vendor_id == XBOX_VENDOR_ID || (name && strncmp(name, "Xbox", 4) == 0);
}

static uint16_t axis(const uint8_t *data, size_t offset) { return (uint16_t)(data[offset] | data[offset + 1] << 8); }

uint8_t xbox_report_buttons(const uint8_t *data, size_t length)
{
    if (!data || length < XBOX_REPORT_MIN_LENGTH) return 0;
    uint8_t mask = 0, hat = data[HAT], main = data[BUTTONS_MAIN], center = data[BUTTONS_CENTER];
    if (hat == 8 || hat == 1 || hat == 2) mask |= XBOX_PAD_UP;
    if (hat >= 2 && hat <= 4) mask |= XBOX_PAD_RIGHT;
    if (hat >= 4 && hat <= 6) mask |= XBOX_PAD_DOWN;
    if (hat >= 6 && hat <= 8) mask |= XBOX_PAD_LEFT;
    uint16_t x = axis(data, STICK_LX), y = axis(data, STICK_LY);
    if (x < STICK_LOW) mask |= XBOX_PAD_LEFT;
    if (x > STICK_HIGH) mask |= XBOX_PAD_RIGHT;
    if (y < STICK_LOW) mask |= XBOX_PAD_UP;
    if (y > STICK_HIGH) mask |= XBOX_PAD_DOWN;
    if (main & MAIN_A) mask |= XBOX_PAD_A;
    if (main & MAIN_B) mask |= XBOX_PAD_B;
    if (center & CENTER_VIEW) mask |= XBOX_PAD_SELECT;
    if (center & CENTER_MENU) mask |= XBOX_PAD_START;
    return mask;
}
