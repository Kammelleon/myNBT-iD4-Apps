# SPDX-License-Identifier: GPL-3.0-only
# bounded loopback PCM handoff from UxPlay
import socket
import time

from link import PCM_BYTES, packet


class Sound:
    def __init__(self, enabled=True):
        self.pending = bytearray()
        self.tail = b''
        self.last = 0
        self.last_read = time.monotonic()
        self.draining = False
        self.sock = None
        self.sink = '0'
        if not enabled:
            print('Mirror audio plugins unavailable', flush=True)
            return
        try:
            sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
            sock.bind(('127.0.0.1', 0))
            sock.setblocking(False)
            self.sock = sock
            self.sink = ('audioconvert dithering=none ! audio/x-raw,format=S16LE,channels=2,'
                         'rate=48000,layout=interleaved ! udpsink host=127.0.0.1 async=false '
                         f'port={sock.getsockname()[1]}')
        except OSError:
            print('Mirror audio unavailable', flush=True)

    def close(self):
        if self.sock:
            self.sock.close()
            self.sock = None

    def read(self, playing):
        if not self.sock:
            return None
        now = time.monotonic()
        if now - self.last_read > 0.1:
            self.draining = True
        self.last_read = now
        if self.draining or now - self.last > 0.1:
            self.pending.clear()
        for _ in range(16):
            try:
                data = self.sock.recv(65535)
            except BlockingIOError:
                self.draining = False
                break
            except OSError:
                self.close()
                return None
            if playing and not self.draining and data and not len(data) % 4:
                self.pending.extend(data)
                self.last = now
        if not playing:
            self.pending.clear()
        if len(self.pending) < PCM_BYTES:
            return None
        if len(self.pending) > PCM_BYTES * 3:
            del self.pending[:-PCM_BYTES]
        block = bytes(self.pending[:PCM_BYTES])
        del self.pending[:PCM_BYTES]
        return block

    def send(self, sock, secret, seq, block):
        # a partial TCP record must finish before the next picture
        timeout = sock.gettimeout()
        sock.setblocking(False)
        try:
            if self.tail:
                self.tail = self.tail[sock.send(self.tail):]
                if self.tail:
                    return False
            record = packet(secret, seq, block, audio=True)
            sent = sock.send(record)
            self.tail = record[sent:]
            return True
        except BlockingIOError:
            return False
        finally:
            sock.settimeout(timeout)
