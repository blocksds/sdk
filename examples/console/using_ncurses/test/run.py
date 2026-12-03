# SPDX-License-Identifier: CC0-1.0
#
# SPDX-FileContributor: Antonio Niño Díaz, 2026

import blocksds_testing as bt

from itertools import repeat
from libretro import JoypadState, Pointer, UnformattedLogDriver

bt.delete_all_screenshots()

res = []
number = 1

def do_screenshot(session):
    global number

    res.append(bt.save_screenshot(session, f'result_{number}.png'))
    number = number + 1

current_font = '1'

def generate_input():
    yield from repeat(0, 40)

    # Font selection menu

    yield from repeat(Pointer(*bt.key_to_touch(current_font), True), 5)
    yield from repeat(0, 5)

    # First example

    yield from repeat(Pointer(*bt.key_to_touch('1'), True), 5)
    yield from repeat(0, 5)

    yield from repeat(Pointer(*bt.key_to_touch('space'), True), 5)
    yield from repeat(0, 5)

    # Second example

    yield from repeat(Pointer(*bt.key_to_touch('2'), True), 5)
    yield from repeat(0, 5)

    yield from repeat(Pointer(*bt.key_to_touch('space'), True), 5)
    yield from repeat(0, 5)

    # Third example

    yield from repeat(Pointer(*bt.key_to_touch('3'), True), 5)
    yield from repeat(0, 5)

    yield from repeat(Pointer(*bt.key_to_touch('return'), True), 5)
    yield from repeat(0, 5)

    yield from repeat(Pointer(*bt.key_to_touch('q'), True), 5)
    yield from repeat(0, 5)

    # Fourth example

    yield from repeat(Pointer(*bt.key_to_touch('4'), True), 5)
    yield from repeat(0, 5)

    yield from repeat(JoypadState(select=True), 5)
    yield from repeat(0, 5)

    for i in range (10, 100):
        yield from repeat(Pointer(*bt.touch(i * 2, i), True), 1)
    yield from repeat(0, 10)

    for i in range (10, 100):
        yield from repeat(Pointer(*bt.touch(200 - i * 2, i), True), 1)
    yield from repeat(0, 10)

    for i in range (10, 100):
        yield from repeat(Pointer(*bt.touch(200 - i * 2, 160 - i), True), 1)
    yield from repeat(0, 10)

    for i in range (10, 100):
        yield from repeat(Pointer(*bt.touch(i * 2, 160 - i), True), 1)
    yield from repeat(0, 10)

    yield from repeat(JoypadState(select=True), 5)
    yield from repeat(0, 5)

    yield from repeat(Pointer(*bt.key_to_touch('q'), True), 5)
    yield from repeat(0, 5)


def run_the_test(font_size):

    global current_font
    current_font = font_size

    log_driver = UnformattedLogDriver()
    with bt.session_start(bt.find_rom(), generate_input, log_driver) as session:
        bt.session_run_frames(session, 40)

        # Font selection menu

        bt.session_run_frames(session, 10)
        do_screenshot(session)

        # First example

        bt.session_run_frames(session, 10)
        do_screenshot(session)
        bt.session_run_frames(session, 10)

        # Second example

        bt.session_run_frames(session, 10)
        do_screenshot(session)
        bt.session_run_frames(session, 10)

        # Third example

        bt.session_run_frames(session, 10)
        do_screenshot(session)
        bt.session_run_frames(session, 10)
        do_screenshot(session)
        bt.session_run_frames(session, 10)

        # Fourth example

        bt.session_run_frames(session, 10)
        do_screenshot(session)
        bt.session_run_frames(session, 10)
        do_screenshot(session)

        bt.session_run_frames(session, 100)
        do_screenshot(session)
        bt.session_run_frames(session, 100)
        do_screenshot(session)
        bt.session_run_frames(session, 100)
        do_screenshot(session)
        bt.session_run_frames(session, 100)
        do_screenshot(session)

        bt.session_run_frames(session, 10)
        do_screenshot(session)

        bt.assert_no_errors_in_logs(log_driver)

run_the_test('1')
run_the_test('2')
run_the_test('3')
run_the_test('4')
run_the_test('5')

for i in range(len(res)):
    bt.compare_image_with_reference(res[i], f'reference_{i + 1}.png')
