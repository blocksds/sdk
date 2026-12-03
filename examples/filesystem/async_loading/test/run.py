# SPDX-License-Identifier: CC0-1.0
#
# SPDX-FileContributor: Antonio Niño Díaz, 2026

import blocksds_testing as bt

from itertools import repeat
from libretro import JoypadState, UnformattedLogDriver

bt.delete_all_screenshots()

res = []
number = 1

def do_screenshot(session):
    global number

    res.append(bt.save_screenshot(session, f'result_{number}.png'))
    number = number + 1

def generate_input_L():
    yield from repeat(0, 20)

    yield from repeat(JoypadState(l=True), 20)
    yield from repeat(0, 500)

def generate_input_R():
    yield from repeat(0, 20)

    yield from repeat(JoypadState(r=True), 20)
    yield from repeat(0, 500)

# DSi mode

user_options = { "melonds_console_mode": "dsi" } # ds, dsi, auto

log_driver = UnformattedLogDriver()
with bt.session_start(bt.find_rom(), generate_input_L, log_driver, user_options) as session:
    bt.session_run_frames(session, 480)
    do_screenshot(session)
    bt.assert_no_errors_in_logs(log_driver)

log_driver = UnformattedLogDriver()
with bt.session_start(bt.find_rom(), generate_input_R, log_driver, user_options) as session:
    bt.session_run_frames(session, 480)
    do_screenshot(session)
    bt.assert_no_errors_in_logs(log_driver)

# DS mode

user_options = { "melonds_console_mode": "ds" }

log_driver = UnformattedLogDriver()
with bt.session_start(bt.find_rom(), generate_input_L, log_driver, user_options) as session:
    bt.session_run_frames(session, 480)
    do_screenshot(session)
    bt.assert_no_errors_in_logs(log_driver)

log_driver = UnformattedLogDriver()
with bt.session_start(bt.find_rom(), generate_input_R, log_driver, user_options) as session:
    bt.session_run_frames(session, 480)
    do_screenshot(session)
    bt.assert_no_errors_in_logs(log_driver)

# Done

for i in range(len(res)):
    bt.compare_image_with_reference(res[i], f'reference_{i + 1}.png')
