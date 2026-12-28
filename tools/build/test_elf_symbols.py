# SPDX-License-Identifier: GPL-3.0-only
# verify the symbol fallback for QNX libraries with stripped section tables
import struct
import unittest

from elf_symbols import dynamic_symbols


def stripped_elf(count=3, sections=True):
    data = bytearray(512)
    data[:7] = b"\x7fELF\x01\x01\x01"
    struct.pack_into("<HH", data, 16, 3, 3)
    struct.pack_into("<II", data, 28, 52, 116 if sections else 0)
    struct.pack_into("<4H", data, 42, 32, 2, 40, int(sections))
    struct.pack_into("<8I", data, 52, 1, 0, 0x1000, 0, len(data), len(data), 4, 4096)
    struct.pack_into("<8I", data, 84, 2, 160, 0x10A0, 0, 48, 48, 4, 4)
    for i, (tag, value) in enumerate(((4, 0x1100), (5, 0x1180), (6, 0x1120), (10, 15), (11, 16), (0, 0))):
        struct.pack_into("<II", data, 160 + i * 8, tag, value)
    struct.pack_into("<2I", data, 256, 1, count)
    struct.pack_into("<3IBBH", data, 304, 1, 0, 0, 0x12, 0, 0)
    struct.pack_into("<3IBBH", data, 320, 8, 0x1000, 0, 0x12, 0, 1)
    data[384:399] = b"\0import\0export\0"
    return data


class ElfSymbolsTest(unittest.TestCase):
    def test_stripped_library_uses_loader_tables(self):
        for sections in (True, False):
            with self.subTest(sections=sections):
                self.assertEqual(dynamic_symbols(stripped_elf(sections=sections)), ({"import"}, {"export"}))

    def test_rejects_symbol_count_outside_load_segment(self):
        with self.assertRaisesRegex(ValueError, "outside load segments"):
            dynamic_symbols(stripped_elf(count=1024))


if __name__ == "__main__":
    unittest.main()
