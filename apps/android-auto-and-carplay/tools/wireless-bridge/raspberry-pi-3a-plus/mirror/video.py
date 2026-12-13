# SPDX-License-Identifier: GPL-3.0-only
# fixed 1280 by 480 H.264 handoff to the NBT video decoder
import re
from receiver import LIMIT

START = b'\x00\x00\x00\x01'


class Bits:
    def __init__(self, data):
        rbsp = data[:96].replace(b'\0\0\3', b'\0\0')
        self.bits = ''.join(f'{v:08b}' for v in rbsp)
        self.at = 0

    def get(self, n=1):
        self.at += n
        if self.at > len(self.bits):
            raise ValueError('Short parameter set')
        return int(self.bits[self.at - n:self.at], 2) if n else 0

    def ue(self):
        zeros = 0
        while not self.get():
            zeros += 1
            if zeros > 20:
                raise ValueError('Invalid exponential Golomb value')
        return (1 << zeros) - 1 + self.get(zeros)


def validate(sps):
    b = Bits(sps[1:])
    profile = b.get(8)
    b.get(8)
    if profile not in (66, 77, 100) or b.get(8) > 32 or b.ue() > 31:
        raise ValueError('Unsupported profile or level')
    if profile == 100:
        if b.ue() != 1 or b.ue() or b.ue() or b.get() or b.get():
            raise ValueError('Unsupported color format or matrices')
    b.ue()
    order = b.ue()
    if order == 0:
        b.ue()
    elif order != 2:
        raise ValueError('Unsupported picture order')
    if b.ue() > 4 or b.get() or b.ue() != 79 or b.ue() != 29 or not b.get():
        raise ValueError('Expected progressive 1280x480')
    b.get()
    if b.get() and any(b.ue() for _ in range(4)):
        raise ValueError('Unexpected crop')


class Video:
    def __init__(self):
        self.started = False
        self.params = {}

    def frame(self, data):
        units = []
        key = picture = False
        for n in re.split(b'\x00\x00\x00?\x01', data):
            if not n:
                continue
            kind = n[0] & 31
            if n[0] & 128:
                raise ValueError('Invalid NAL header')
            if kind in (7, 8):
                if len(n) > 1024:
                    raise ValueError('Oversized parameter set')
                if kind == 7:
                    validate(n)
                if self.params.get(kind) != n:
                    self.started = False
                    if kind == 7:
                        self.params.clear()
                    self.params[kind] = n
            elif kind in (1, 5, 6):
                picture |= kind != 6
                key |= kind == 5
                units.append(n)
            elif kind not in (9, 10, 11, 12):
                raise ValueError('Unsupported NAL type')
        if not picture or not (self.started or key):
            return None
        if key:
            if len(self.params) != 2:
                return None
            units[:0] = [self.params[7], self.params[8]]
        formatted = b''.join(START + n for n in units) + START + b'\x09\xf0'
        if len(formatted) > LIMIT:
            raise ValueError('Oversized access unit')
        self.started = True
        return formatted
