# SPDX-License-Identifier: CC0-1.0
#
# SPDX-FileContributor: Antonio Niño Díaz, 2026

import blocksds_testing as bt

from libretro import UnformattedLogDriver

user_options = { "melonds_console_mode": "dsi" }

log_driver = UnformattedLogDriver()
with bt.session_start(bt.find_rom(), None, log_driver, user_options) as session:
    test_ok_1 = False
    test_ok_2 = False

    # Allow the test to run for up to 60 seconds
    for _ in range(60):
        bt.session_run_frames(session, 60)

        if bt.string_is_in_logs(log_driver, "[TEST] Success: digitalfreedoms.org/en"):
            test_ok_1 = True
        if bt.string_is_in_logs(log_driver, "[TEST] Success: www.gnu.org/"):
            test_ok_2 = True

        if test_ok_1 and test_ok_2:
            break

    assert test_ok_1 and test_ok_2

user_options = { "melonds_console_mode": "ds" }

log_driver = UnformattedLogDriver()
with bt.session_start(bt.find_rom(), None, log_driver, user_options) as session:
    test_ok_1 = False
    test_ok_2 = False

    # Allow the test to run for up to 60 seconds
    for _ in range(60):
        bt.session_run_frames(session, 60)

        if bt.string_is_in_logs(log_driver, "[TEST] Success: digitalfreedoms.org/en"):
            test_ok_1 = True
        if bt.string_is_in_logs(log_driver, "[TEST] Success: www.gnu.org/"):
            test_ok_2 = True

        if test_ok_1 and test_ok_2:
            break

    assert test_ok_1 and test_ok_2
