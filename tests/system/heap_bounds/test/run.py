# SPDX-License-Identifier: CC0-1.0
#
# SPDX-FileContributor: Antonio Niño Díaz, 2026

import blocksds_testing as bt

from itertools import repeat
from libretro import JoypadState, UnformattedLogDriver

def generate_input():
    yield from repeat(0, 30)
    yield from repeat(JoypadState(a=True), 5)
    yield from repeat(0, 25)

user_options = { "melonds_console_mode": "dsi" }

log_driver = UnformattedLogDriver()
with bt.session_start(bt.find_rom(), generate_input, log_driver, user_options) as session:
    test_ok = False

    for _ in range(60):
        bt.session_run_frames(session, 1)

        if bt.string_is_in_logs(log_driver, "[TEST] Success"):
            test_ok = True
            break

    assert test_ok

user_options = { "melonds_console_mode": "ds" }

log_driver = UnformattedLogDriver()
with bt.session_start(bt.find_rom(), generate_input, log_driver, user_options) as session:
    test_ok = False

    for _ in range(60):
        bt.session_run_frames(session, 1)

        if bt.string_is_in_logs(log_driver, "[TEST] Success"):
            test_ok = True
            break

    assert test_ok
