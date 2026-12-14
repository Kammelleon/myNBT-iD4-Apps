# SPDX-License-Identifier: GPL-3.0-only
# headless H.264 reception from UxPlay on loopback
import ctypes as c
import os
import subprocess

PORT = 15600
LIMIT = 900 * 1024
P, I, S, U, L = c.c_void_p, c.c_int, c.c_char_p, c.c_size_t, c.c_uint64


def audio_available():
    # UxPlay aborts at startup if its GStreamer sink cannot be parsed
    g = c.CDLL('libgstreamer-1.0.so.0')
    find = bind(g, 'gst_element_factory_find', P, S)
    release = bind(g, 'gst_object_unref', None, P)
    for name in (b'avdec_aac', b'avdec_alac', b'audioconvert', b'audioresample', b'volume', b'level'):
        factory = find(name)
        if not factory:
            return False
        release(factory)
    return True


def uxplay(pin, audio="0"):
    exe = os.environ.get('MIRROR_UXPLAY', '/opt/nbt-mirror/usr/bin/uxplay')
    sink = f'config-interval=-1 pt=96 mtu=1200 aggregate-mode=none ! udpsink host=127.0.0.1 port={PORT}'
    return subprocess.Popen([exe, '-n', 'BMW Mirror', '-nh', '-s', '1280x480@30', '-fps', '30',
                             '-as', audio, '-pw', pin, '-vrtp', sink + ' sync=false async=false'],
                            stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def bind(lib, name, result, *args):
    fn = getattr(lib, name)
    fn.restype = result
    fn.argtypes = args
    return fn


class Receiver:
    def __init__(self, direct=False):
        g = c.CDLL('libgstreamer-1.0.so.0')
        a = c.CDLL('libgstapp-1.0.so.0')
        bind(g, 'gst_init', None, P, P)(None, None)
        self.state = bind(g, 'gst_element_set_state', I, P, I)
        self.unref = bind(g, 'gst_object_unref', None, P)
        self.pull = bind(a, 'gst_app_sink_try_pull_sample', P, P, L)
        self.buffer = bind(g, 'gst_sample_get_buffer', P, P)
        self.size = bind(g, 'gst_buffer_get_size', U, P)
        self.copy = bind(g, 'gst_buffer_extract', U, P, U, P, U)
        self.release = bind(g, 'gst_sample_unref', None, P)
        self.bus_get = bind(g, 'gst_element_get_bus', P, P)
        self.pop = bind(g, 'gst_bus_timed_pop_filtered', P, P, L, I)
        self.free = bind(g, 'gst_message_unref', None, P)
        self.pipe = self.sink = self.bus = None
        self.open(g, direct)

    def open(self, g, direct):
        convert = '' if direct else (
            'avdec_h264 max-threads=2 ! videoconvert ! videoscale add-borders=true ! '
            'video/x-raw,width=1280,height=480,pixel-aspect-ratio=1/1,format=I420,colorimetry=bt709 ! '
            'v4l2h264enc extra-controls="controls,repeat_sequence_header=1,h264_i_frame_period=30,'
            'video_bitrate=4000000" ! video/x-h264,profile=high,level=(string)3.2 ! h264parse ! ')
        caps = 'application/x-rtp,media=video,encoding-name=H264,clock-rate=90000,payload=96'
        pipeline = (f'udpsrc address=127.0.0.1 port={PORT} reuse=false caps="{caps}" ! '
                    'rtpjitterbuffer latency=25 do-lost=true ! rtph264depay wait-for-keyframe=true ! '
                    f'h264parse ! {convert}video/x-h264,stream-format=byte-stream,alignment=au ! '
                    'appsink name=mirror sync=false max-buffers=3')
        error = P()
        self.pipe = bind(g, 'gst_parse_launch', P, S, P)(pipeline.encode(), c.byref(error))
        if not self.pipe or error.value:
            self.close()
            raise RuntimeError('Missing GStreamer pipeline elements')
        self.bus = self.bus_get(self.pipe)
        self.sink = bind(g, 'gst_bin_get_by_name', P, P, S)(self.pipe, b'mirror')
        if not self.sink or not self.state(self.pipe, 4):
            self.close()
            raise RuntimeError('Cannot start the receiver')

    def read(self, timeout_ns=100_000_000):
        sample = self.pull(self.sink, timeout_ns)
        if not sample:
            msg = self.pop(self.bus, 0, 3)
            if msg:
                self.free(msg)
                raise RuntimeError('Video pipeline stopped')
            return None
        try:
            buf = self.buffer(sample)
            n = self.size(buf)
            if not 0 < n <= LIMIT:
                raise ValueError('Mirror picture exceeds limit')
            out = c.create_string_buffer(n)
            if self.copy(buf, 0, out, n) != n:
                raise RuntimeError('Incomplete sample')
            return out.raw
        finally:
            self.release(sample)

    def close(self):
        if self.pipe:
            self.state(self.pipe, 1)
            if self.sink:
                self.unref(self.sink)
            if self.bus:
                self.unref(self.bus)
            self.unref(self.pipe)
            self.pipe = self.sink = None
