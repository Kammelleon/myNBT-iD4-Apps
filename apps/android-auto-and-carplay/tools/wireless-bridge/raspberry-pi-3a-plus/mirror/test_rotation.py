# SPDX-License-Identifier: GPL-3.0-only
# measure black margins after the real Raspberry Pi H.264 encoder
import ctypes as c
import os
import subprocess
import threading
import time

import receiver
from video import Video


def fixture(width):
    src = f'color=white:size={width}x720:rate=30'
    return subprocess.check_output([
        'ffmpeg', '-v', 'error', '-f', 'lavfi', '-i', src, '-frames:v', '30',
        '-threads', '2', '-c:v', 'libx264', '-preset', 'veryfast', '-pix_fmt', 'yuvj420p',
        '-colorspace', 'bt709', '-profile:v', 'high', '-level:v', '3.2',
        '-x264-params', 'bframes=0:keyint=30:ref=1:aud=1:repeat-headers=1:scenecut=0',
        '-f', 'h264', 'pipe:1'])


def send(fd):
    from receiver import P, I, S, bind
    g = c.CDLL('libgstreamer-1.0.so.0')
    config = (f'fdsrc fd={fd} ! h264parse ! rtph264pay config-interval=-1 pt=96 mtu=1200 aggregate-mode=none '
              f'! udpsink host=127.0.0.1 port={receiver.PORT} sync=true async=false')
    error = P()
    pipe = bind(g, 'gst_parse_launch', P, S, P)(config.encode(), c.byref(error))
    assert pipe and not error.value
    state = bind(g, 'gst_element_set_state', I, P, I)
    assert state(pipe, 4)
    time.sleep(4)
    state(pipe, 1)
    bind(g, 'gst_object_unref', None, P)(pipe)


def capture():
    fd = os.memfd_create('rotation')
    portrait = fixture(332)
    os.write(fd, portrait + fixture(1562) + portrait)
    os.lseek(fd, 0, 0)
    receiver.PORT = 15605
    source = receiver.Receiver()
    video = Video()
    thread = threading.Thread(target=send, args=(fd,))
    thread.start()
    output = bytearray()
    try:
        until = time.monotonic() + 5
        while time.monotonic() < until:
            item = source.read()
            if item:
                output.extend(video.frame(item) or b'')
    finally:
        source.close()
        thread.join()
        os.close(fd)
    return output


def measure(data):
    raw = subprocess.check_output(['ffmpeg', '-v', 'error', '-f', 'h264', '-i', '-', '-vsync', '0',
                                   '-pix_fmt', 'gray', '-f', 'rawvideo', '-'], input=data[:-6])
    size = 1280 * 480
    count, partial = divmod(len(raw), size)
    assert not partial and count == 90, count
    for i, width in enumerate((332, 1562, 332)):
        frame = raw[(30*i+15)*size:(30*i+16)*size]
        for y in (0, 240, 479):
            row = frame[y*1280:(y+1)*1280]
            white = [x for x, val in enumerate(row) if val > 125]
            left, right = min(white), 1279-max(white)
            # I420 aligns the left margin to an even pixel and leaves the odd remainder on the right
            assert abs(left-right) <= 3 and max(row[:left-2] + row[-right+2:]) < 30
            assert abs(len(white)-width*480/720) <= 2, (i, y, left, len(white), right)
        print(width, 'by 720:', left, 'black,', len(white), 'content,', right, 'black')
    print(count, 'pictures')


if __name__ == '__main__':
    measure(capture())
