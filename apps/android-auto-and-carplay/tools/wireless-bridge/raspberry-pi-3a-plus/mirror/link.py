# SPDX-License-Identifier: GPL-3.0-only
# authenticated records on the USB bridge
from hashlib import blake2b
from hmac import compare_digest
from secrets import token_bytes
from struct import pack


def tag(key, data):
    return blake2b(data, key=key, digest_size=32).digest()


def read(sock, size):
    result = bytearray()
    while len(result) < size:
        chunk = sock.recv(size - len(result))
        if not chunk:
            raise ConnectionError('Mirror closed')
        result.extend(chunk)
    return bytes(result)


def connect(sock, key):
    if len(key) != 16:
        raise ValueError('Pair the Raspberry Pi with Apps Manager')
    salt = token_bytes(16)
    sock.sendall(b'MIR2' + salt)
    reply = read(sock, 48)
    seed = salt + reply[:16]
    if not compare_digest(reply[16:], tag(key, b'NBT' + seed)):
        raise ConnectionError('Unexpected receiver')
    sock.sendall(tag(key, b'PI3' + seed))
    secret = tag(key, b'AU2' + seed)
    code = int.from_bytes(tag(key, b'PIN' + seed)[:4], 'big')
    return secret, str(100000 + code % 900000)


AUDIO = 1 << 31
PCM_BYTES = 960 * 4


def packet(secret, seq, data, audio=False):
    if audio and len(data) != PCM_BYTES:
        raise ValueError("Expected 20 ms of PCM")
    record = pack('>II', seq, len(data) | (AUDIO if audio else 0)) + data
    return record + tag(secret, record)
