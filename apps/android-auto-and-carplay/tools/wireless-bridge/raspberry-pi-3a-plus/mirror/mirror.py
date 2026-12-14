# SPDX-License-Identifier: GPL-3.0-only
# one AirPlay receiver while the head unit owns a parked session
import os
import select
import signal
import socket
import subprocess
import time
from pathlib import Path

from receiver import Receiver, audio_available, uxplay
from link import connect, packet
from video import Video
from sound import Sound

MARK = Path('/run/nbt-mirror/active')
UDC = Path('/sys/class/udc/3f980000.usb/state')
KEY = Path(os.environ.get('CREDENTIALS_DIRECTORY', '/var/lib/nbt-pi')) / 'mirror.key'


def cancel(*_):
    raise SystemExit


def stream(sock, secret, pin):
    receiver = Receiver()
    video = Video()
    sound = Sound(audio_available())
    proc = None
    try:
        # the first GStreamer scan can outlast the foreground page
        if select.select([sock], [], [], 0)[0]:
            return
        proc = uxplay(pin, sound.sink)
        seq = 0
        start = last = picture = time.monotonic()
        while proc.poll() is None and not select.select([sock], [], [], 0)[0]:
            data = receiver.read(5_000_000 if sound.sock else 100_000_000)
            now = time.monotonic()
            if now - start > 100 and not video.started:
                break
            data = video.frame(data) if data else None
            if data:
                picture = now
            if now - picture > 20 and video.started:
                break
            if data or now - last > 0.25:
                sock.sendall(sound.tail + packet(secret, seq, data or b''))
                sound.tail = b''
                last = now
                seq += 1
            block = sound.read(video.started and now - picture < 0.5)
            if block and select.select([], [sock], [], 0)[1] and sound.send(sock, secret, seq, block):
                seq += 1
                last = now
    finally:
        sound.close()
        if proc:
            proc.terminate()
            try:
                proc.wait(2)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait()
        receiver.close()


def session(key):
    with socket.socket(socket.AF_INET6, socket.SOCK_STREAM) as sock:
        sock.settimeout(1.0)
        sock.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
        sock.connect(('fe80::4e:42ff:fe54:1', 7162, 0, socket.if_nametoindex('br0')))
        secret, pin = connect(sock, key)
        MARK.touch(mode=0o600)
        try:
            for _ in range(32):
                if Path('/run/nbt-mirror-exclusive').exists():
                    break
                time.sleep(0.25)
            else:
                raise TimeoutError('Bridge still active')
            sock.settimeout(0.45)
            stream(sock, secret, pin)
        finally:
            MARK.unlink(missing_ok=True)


def main():
    signal.signal(signal.SIGTERM, cancel)
    key = bytes.fromhex(KEY.read_text().strip())
    while True:
        try:
            if UDC.read_text().strip() == 'configured':
                session(key)
        except (OSError, ValueError, RuntimeError, subprocess.SubprocessError) as error:
            if not isinstance(error, (ConnectionRefusedError, TimeoutError)):
                print(type(error).__name__, 'Mirror unavailable', flush=True)
        time.sleep(1)


if __name__ == '__main__':
    main()
