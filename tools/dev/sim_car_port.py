#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Opens port 22 of this Mac only while the simulated car has SSH open, for a test with a real phone.

Docker accepts connections on a published port even when nothing listens behind it, so a phone would never see
that SSH is closed. Start the car with SIM_CAR=locked first. Only the phone's address is let in.

usage: sim_car_port.py <address of the phone> [port, 22 without it]
"""
import socket
import sys
import threading
import time

CAR = ('127.0.0.1', 2222)
PORT = 22
LOOK_S = 0.01


def car_answers():
    try:
        with socket.create_connection(CAR, timeout=1) as link:
            return link.recv(4) == b'SSH-'
    except OSError:
        return False


def copy(source, target):
    try:
        while data := source.recv(65536):
            target.sendall(data)
    except OSError:
        pass
    for side in (source, target):
        try:
            side.shutdown(socket.SHUT_RDWR)
        except OSError:
            pass


def forward(phone):
    with phone, socket.create_connection(CAR) as car:
        back = threading.Thread(target=copy, args=(car, phone), daemon=True)
        back.start()
        copy(phone, car)
        back.join()


def serve(allowed, listener):
    while True:
        try:
            link, (address, _) = listener.accept()
        except socket.timeout:
            continue
        except OSError:
            return
        link.settimeout(None)
        if address != allowed:
            link.close()
            continue
        threading.Thread(target=forward, args=(link,), daemon=True).start()


def main(allowed, port=PORT):
    listener = None
    while True:
        is_open = car_answers()
        if is_open and not listener:
            listener = socket.create_server(('', port))
            listener.settimeout(LOOK_S)
            threading.Thread(target=serve, args=(allowed, listener), daemon=True).start()
            print('SSH of the simulated car is open.', flush=True)
        elif not is_open and listener:
            listener.close()
            listener = None
            print('SSH of the simulated car is closed.', flush=True)
        time.sleep(LOOK_S)


if __name__ == '__main__':
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    try:
        main(sys.argv[1], int(sys.argv[2]) if len(sys.argv) > 2 else PORT)
    except KeyboardInterrupt:
        pass
