#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Walks the preview through every screen in an iPhone simulator, measures each one and takes its picture.

Start the preview with a fresh user folder first:
  PREVIEW=1 tools/dev/node.sh node mobile/preview/server.js --listen 0.0.0.0 --fresh
"""
import argparse
import json
import pathlib
import subprocess
import sys
import time
import urllib.request

BASE = 'http://localhost:8080'
CONNECTED = '#connection-state[data-state=connected]'


def card(app):
    return f'.app-card[data-id="{app}"]'


def ready(button):
    return f'#{button}:enabled'


SCREENS = [
    ('disclaimer', [('forget', None), ('until', '#disclaimer[open]')]),
    ('disclaimer-ticked', [('tick', '.disclaimer-checks input'), ('until', '#disclaimer-agree:enabled')]),
    ('ssh-note', [('tap', '#disclaimer-agree'), ('until', '#ssh-note[open]')]),
    ('start', [('tap', '#ssh-note-ok'), ('top', None)]),
    ('start-hint', [('focus', '#adapter-field .hint')]),
    ('manual', [('tap', '#manual'), ('until', '#host')]),
    ('network-reason', [('tap', '#back-to-start'), ('tap', '#auto-connect'), ('until', '#network-reason')]),
    ('ssh-closed', [('tap', '#network-reason .primary'), ('until', '#ssh-unlock'), ('top', None)]),
    ('open-ssh', [('tap', '#ssh-unlock'), ('until', '#ssh-unlock-confirm[open]')]),
    ('car-question', [('tap', '#ssh-unlock-confirm-button'), ('until', '#car-question')]),
    ('record-offer', [('tap', '#car-question .primary'), ('until', '#record-offer')]),
    ('connected', [('tap', '#record-offer button'), ('until', CONNECTED), ('top', None)]),
    ('apps', [('show', '#apps')]),
    ('app-top', [('tap', card('boost-and-torque')), ('until', ready('install'))]),
    ('app-settings', [('show', '#install')]),
    ('app-installed', [('tap', '#install'), ('until', ready('uninstall')), ('show', '#message')]),
    ('uninstall', [('tap', '#uninstall'), ('until', '#uninstall-confirm[open]')]),
    ('app-removed', [('tap', '#uninstall-confirm-button'), ('until', '#message[data-tone=info]'),
                     ('show', '#message')]),
    ('phone-package', [('tap', '#back'), ('tap', card('android-auto-and-carplay')), ('until', '#releases')]),
    ('phone-package-versions', [('show', '#releases')]),
    ('restart', [('tap', '#restart'), ('until', '#restart-confirm[open]')]),
    ('log', [('tap', '#restart-cancel'), ('tap', '#log-panel summary'), ('show', '#open-logs')]),
    ('records', [('tap', '#log-panel summary'), ('tap', '#records summary'), ('show', '#records')]),
    ('restarted', [('tap', '#records summary'), ('tap', '#restart'), ('until', '#restart-confirm[open]'),
                   ('tap', '#restart-confirm-button'), ('until', '#restarted'), ('show', '#restarted')]),
]


def step(name, value):
    data = json.dumps([name, value]).encode()
    with urllib.request.urlopen(urllib.request.Request(BASE + '/step', data), timeout=70) as answer:
        return json.load(answer)


def simctl(*arguments):
    subprocess.run(['xcrun', 'simctl', *arguments], check=True, capture_output=True)


def opened(device, address, width):
    """Opens the page and waits until it answers with the width of this phone."""
    for _ in range(3):
        subprocess.run(['xcrun', 'simctl', 'terminate', device, 'com.apple.mobilesafari'], capture_output=True)
        simctl('openurl', device, address)
        for _ in range(20):
            time.sleep(1)
            if step('measure', None).get('width') == width:
                return True
    return False


def walk(screens, device, folder):
    problems = 0
    for number, (name, steps) in enumerate(screens):
        for action, value in steps:
            measured = step(action, value)
            if 'error' in measured:
                print(f'{name}: {action} {value}: {measured["error"]}')
                return problems + 1
        time.sleep(0.6)
        measured = step('measure', None)
        simctl('io', device, 'screenshot', str(folder / f'{number:02}-{name}.png'))
        bad = measured['wide'] or measured['small'] or measured['scroll'] > measured['width']
        problems += bool(bad)
        print(f'{name}: {measured["width"]} px,', measured if bad else 'fits', flush=True)
    return problems


def main():
    options = argparse.ArgumentParser()
    options.add_argument('device')
    options.add_argument('folder', type=pathlib.Path)
    options.add_argument('width', type=int, help='the width of the phone, or 320 for the smallest phone')
    chosen = options.parse_args()
    chosen.folder.mkdir(parents=True, exist_ok=True)
    if not opened(chosen.device, BASE + ('/narrow.html' if chosen.width == 320 else '/'), chosen.width):
        print('The page did not open.')
        return 1
    return 1 if walk(SCREENS, chosen.device, chosen.folder) else 0


if __name__ == '__main__':
    sys.exit(main())
