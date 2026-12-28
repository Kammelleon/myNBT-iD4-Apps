# SPDX-License-Identifier: GPL-3.0-only
# dynamic symbol names in Classic x86 ELF libraries
import struct

HMI_LIBS = ('libAppFramework.A.so', 'libCoreFramework.A.so')
RUNTIME_LIBS = ('libcpp-ne.so.4', 'libc.so.3')


def _segment_tables(data):
    # stripped guest libraries may only expose the loader's dynamic table
    phoff, = struct.unpack_from('<I', data, 28)
    phentsize, phnum = struct.unpack_from('<HH', data, 42)
    if not phoff or phentsize != 32 or phoff + phentsize * phnum > len(data):
        raise ValueError('invalid program headers')
    headers = [struct.unpack_from('<8I', data, phoff + i * phentsize) for i in range(phnum)]
    dynamic = [header for header in headers if header[0] == 2]
    if len(dynamic) != 1:
        raise ValueError('expected one dynamic segment')
    _, off, _, _, size, _, _, _ = dynamic[0]
    tags = {}
    if size % 8 or off + size > len(data):
        raise ValueError('invalid dynamic segment')
    for pos in range(off, off + size, 8):
        tag, value = struct.unpack_from('<2I', data, pos)
        if not tag:
            break
        tags[tag] = value
    if tags.get(11) != 16 or not {4, 5, 6, 10} <= tags.keys():
        raise ValueError('incomplete dynamic symbol metadata')

    def offset(address, length):
        for kind, file_off, vaddr, _, filesz, _, _, _ in headers:
            if kind == 1 and vaddr <= address and address + length <= vaddr + filesz:
                pos = file_off + address - vaddr
                if pos + length <= len(data):
                    return pos
        raise ValueError('dynamic table outside load segments')

    _, count = struct.unpack_from('<2I', data, offset(tags[4], 8))
    size = count * 16
    strings = offset(tags[5], tags[10])
    return offset(tags[6], size), size, data[strings:strings + tags[10]]


def _section_tables(data):
    shoff, = struct.unpack_from('<I', data, 32)
    shentsize, shnum = struct.unpack_from('<HH', data, 46)
    if not shoff and not shnum:
        return _segment_tables(data)
    if not shoff or shentsize != 40 or shoff + shnum * 40 > len(data):
        raise ValueError('invalid section headers')
    sections = [struct.unpack_from('<10I', data, shoff + i * 40) for i in range(shnum)]
    tables = [section for section in sections if section[1] == 11]
    if not tables:
        return _segment_tables(data)
    if len(tables) != 1:
        raise ValueError('expected one dynamic symbol table')
    _, _, _, _, offset, size, link, _, _, entsize = tables[0]
    if entsize != 16 or size % 16 or link >= shnum or offset + size > len(data):
        raise ValueError('invalid dynamic symbol table')
    _, kind, _, _, start, length, _, _, _, _ = sections[link]
    if kind != 3 or start + length > len(data):
        raise ValueError('invalid string table')
    return offset, size, data[start:start + length]


def dynamic_symbols(data):
    if len(data) < 52 or data[:7] != b'\x7fELF\x01\x01\x01':
        raise ValueError('expected a 32-bit little-endian ELF file')
    if struct.unpack_from('<HH', data, 16) != (3, 3):
        raise ValueError('expected an x86 shared object')
    offset, size, strings = _section_tables(data)
    imports, exports = set(), set()
    for position in range(offset, offset + size, 16):
        name, _, _, info, other, section = struct.unpack_from('<IIIBBH', data, position)
        if not name or info >> 4 not in (1, 2):
            continue
        end = strings.find(b'\0', name)
        if end < 0 or section == 0xffff:
            raise ValueError('invalid dynamic symbol entry')
        symbol = strings[name:end].decode('ascii')
        if section == 0:
            imports.add(symbol)
        elif other & 3 in (0, 3):
            exports.add(symbol)
    return imports, exports
