#!/usr/bin/env python3
"""Check the Xbox BLE report parser against hand-built input reports."""
import ctypes
import subprocess
import tempfile
from pathlib import Path

root = Path(__file__).resolve().parents[1]
component = root / 'components/ble_gamepad'
DOWN, LEFT, UP, RIGHT, SELECT, B, A, START = (1 << i for i in range(8))
# Must equal the published wiring in main/input.c, so the default mapping needs no remap.
PUBLISHED_WIRING = {'A': 0x40, 'B': 0x20, 'Select': 0x10, 'Start': 0x80, 'Right': 0x08, 'Left': 0x02, 'Up': 0x04, 'Down': 0x01}
assert PUBLISHED_WIRING == {'A': A, 'B': B, 'Select': SELECT, 'Start': START, 'Right': RIGHT, 'Left': LEFT, 'Up': UP, 'Down': DOWN}
assert 'const uint8_t published_wiring[] = {0x40,0x20,0x10,0x80,0x08,0x02,0x04,0x01};' in (root / 'main/input.c').read_text()


def report(lx=0x8000, ly=0x8000, hat=0, main=0, center=0, share=0, length=16):
    data = bytearray(16)
    data[0:2] = lx.to_bytes(2, 'little')
    data[2:4] = ly.to_bytes(2, 'little')
    data[4:8] = (0x8000).to_bytes(2, 'little') * 2
    data[12], data[13], data[14], data[15] = hat, main, center, share
    return bytes(data[:length])


with tempfile.TemporaryDirectory(prefix='xbox-report-test-') as tmp:
    library = Path(tmp) / 'xbox.so'
    subprocess.run(['cc', '-std=c11', '-Wall', '-Wextra', '-Werror', '-shared', '-fPIC', f'-I{component / "include"}',
                    str(component / 'xbox_report.c'), '-o', str(library)], check=True)
    lib = ctypes.CDLL(str(library))
    lib.xbox_report_buttons.restype = ctypes.c_uint8
    lib.xbox_report_buttons.argtypes = [ctypes.c_char_p, ctypes.c_size_t]
    lib.xbox_report_is_xbox.restype = ctypes.c_bool
    lib.xbox_report_is_xbox.argtypes = [ctypes.c_char_p, ctypes.c_uint16]

    def buttons(data):
        return lib.xbox_report_buttons(data, len(data))

    assert buttons(report()) == 0
    hats = {1: UP, 2: UP | RIGHT, 3: RIGHT, 4: RIGHT | DOWN, 5: DOWN, 6: DOWN | LEFT, 7: LEFT, 8: LEFT | UP, 9: 0, 15: 0}
    for hat, expected in hats.items():
        assert buttons(report(hat=hat)) == expected, hat
    assert buttons(report(main=0x01)) == A
    assert buttons(report(main=0x02)) == B
    assert buttons(report(main=0x08 | 0x10 | 0x40 | 0x80)) == 0  # X, Y, LB, RB are unused
    assert buttons(report(center=0x04)) == SELECT
    assert buttons(report(center=0x08)) == START
    assert buttons(report(center=0x10 | 0x20 | 0x40, share=0x01)) == 0  # Xbox, stick clicks, Share
    assert buttons(report(lx=0)) == LEFT
    assert buttons(report(lx=0xFFFF)) == RIGHT
    assert buttons(report(ly=0)) == UP
    assert buttons(report(ly=0xFFFF)) == DOWN
    assert buttons(report(lx=0x5000, ly=0xB000)) == 0  # small tilt stays inside the deadzone
    assert buttons(report(lx=0, hat=7)) == LEFT
    assert buttons(report(hat=1, main=0x03, center=0x0C)) == UP | A | B | SELECT | START
    assert buttons(report(main=0x01, length=15)) == A
    assert buttons(report(main=0x01, length=14)) == 0
    assert lib.xbox_report_buttons(None, 16) == 0

    assert lib.xbox_report_is_xbox(b'Xbox Wireless Controller', 0)
    assert lib.xbox_report_is_xbox(None, 0x045E)
    assert not lib.xbox_report_is_xbox(b'ESP32 Gamepad', 0xE502)
    assert not lib.xbox_report_is_xbox(None, 0)
print('PASS: hat, stick deadzone, face and menu buttons, short reports, Xbox detection, published wiring bits')
