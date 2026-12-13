# SPDX-License-Identifier: GPL-3.0-only
# the Boost tracks: engine speed, torque and both temperatures
from draw import BLUE, LIGHT, RED, WHITE, track


def rpm():
    return track([WHITE]*22 + [LIGHT]*8 + [RED]*10, 683, 34, 8, 3, 30)


def torque():
    return track([BLUE]*15 + ["#2f8ae0"]*15, 681, 22, 6, 3)


def temperatures():
    for color in (BLUE, LIGHT, RED):
        yield from track([color]*32, 257, 14, 0, 2)
