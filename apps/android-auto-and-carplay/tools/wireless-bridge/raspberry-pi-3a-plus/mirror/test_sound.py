# SPDX-License-Identifier: GPL-3.0-only
# Pi loopback and authenticated records, optionally checked by the NBT host reader
import hashlib
import socket
import struct
import subprocess
import sys
import unittest
from unittest.mock import Mock, patch

import link
from sound import Sound

PCM = bytes((1, 2, 3, 4)) * 960
SECRET = bytes(32)
READER = sys.argv.pop() if len(sys.argv) == 2 and not sys.argv[1].startswith('-') else None


class Tests(unittest.TestCase):
    def test_pair(self):
        peer = Mock()
        seed = bytes(32)
        peer.recv.return_value = bytes(16) + link.tag(bytes(16), b'NBT' + seed)
        with patch.object(link, 'token_bytes', bytes):
            secret, _ = link.connect(peer, bytes(16))
        self.assertEqual(peer.sendall.call_args_list[0][0][0][:4], b'MIR2')
        self.assertTrue(secret == link.tag(bytes(16), b'AU2' + seed))

    def test_records(self):
        stream = bytearray()
        for seq, payload in enumerate((b'video', PCM, b'', PCM)):
            wire = link.packet(SECRET, seq, payload, audio=seq == 1)
            field = len(payload) + (2**31 if seq == 1 else 0)
            self.assertEqual(wire[:-32], struct.pack('>II', seq, field) + payload)
            digest = hashlib.blake2b(wire[:-32], key=SECRET, digest_size=32).digest()
            self.assertTrue(wire[-32:] == digest)
            stream.extend(wire)
        with self.assertRaises(ValueError):
            link.packet(SECRET, 4, b'', audio=True)
        if READER:
            valid = link.packet(SECRET, 4, PCM, audio=True)
            for i in (0, 4, 8, -1):
                damaged = bytearray(valid)
                damaged[i] ^= 128
                subprocess.run([READER], input=stream + damaged, check=True)
            for tail in (valid[:-1], link.packet(SECRET, 3, PCM)):
                subprocess.run([READER], input=stream + tail, check=True)

    def test_loopback(self):
        sound = Sound()
        self.addCleanup(sound.close)
        self.assertIn('format=S16LE', sound.sink)
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sender:
            dest = sound.sock.getsockname()
            sender.sendto(PCM, dest)
            self.assertIsNone(sound.read(False))
            sender.sendto(PCM[:400], dest)
            self.assertIsNone(sound.read(True))
            sender.sendto(PCM[400:] + PCM, dest)
            self.assertEqual(sound.read(True), PCM)
            self.assertEqual(sound.read(True), PCM)
            self.assertIsNone(sound.read(True))

    @patch('sound.time.monotonic', side_effect=[0, 0, 0.35, 0.36, 0.37])
    def test_stalled_picture(self, clock):
        sound = Sound()
        sound.close()
        sound.sock = Mock()
        sound.sock.recv.side_effect = [PCM[:400], BlockingIOError(), *([PCM[:640]] * 18),
                                       BlockingIOError(), PCM, BlockingIOError()]
        self.assertIsNone(sound.read(True))
        self.assertIsNone(sound.read(True))
        self.assertIsNone(sound.read(True))
        self.assertEqual(sound.read(True), PCM)

    def test_backpressure(self):
        sound = Sound()
        self.addCleanup(sound.close)
        sock = Mock()
        sock.send.side_effect = [BlockingIOError(), 50, BlockingIOError()]
        self.assertFalse(sound.send(sock, SECRET, 0, PCM))
        self.assertTrue(sound.send(sock, SECRET, 0, PCM))
        self.assertFalse(sound.send(sock, SECRET, 1, PCM))
        self.assertEqual(sound.tail, link.packet(SECRET, 0, PCM, True)[50:])


if __name__ == '__main__':
    unittest.main()
