# SPDX-License-Identifier: GPL-3.0-only
# record command and archive parity fixtures from the Python installer
import hashlib
import json
import sys
import tempfile
import zipfile
from pathlib import Path
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'apps' / 'android-auto-and-carplay' / 'python-installer'), str(Path(__file__).resolve().parent)]

import nbt_aa_installer as installer
from record_phone_inputs import CURRENT_JOURNAL, LOG_LINES, OLDER_JOURNAL, PAYLOAD, corpora
from record_phone_unit import HMI, RT, FakeNbt, b64


def payload(folder):
    files = []
    encoded = []
    for source, target, mode, data in PAYLOAD:
        path = folder / source
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
        files.append(dict(source=source, target=target, mode=mode, size=len(data),
                          sha256=hashlib.sha256(data).hexdigest()))
        encoded.append(b64(data))
    manifest = dict(layout='slots', version='fixture-1', files=files)
    (folder / 'manifest.json').write_text(json.dumps(manifest), encoding='utf-8')
    return {'manifest': manifest, 'data': encoded}


def setup(name):
    unit = FakeNbt()
    if name in ('update', 'unchanged', 'uninstall'):
        installer.install(unit, unit.log)
        unit.calls.clear()
    if name == 'update':
        unit.seed(installer.SLOT_INFO, b'running=a\n')
        unit.seed(RT + '/slot-b/old_program', b'stale')
        unit.seed(RT + '/slot-b/proven', b'1\n')
        unit.seed(RT + '/slot-a/unproven', b'')
        unit.seed(RT + '/boot.guard', b'3 2\n')
        unit.seed(RT + '/gateway', b'old\n')
        unit.mkdir(HMI + '/Plugins/NbtAad')
    if name == 'old-package':
        unit.seed(RT + '/iap.sh', b'old')
        unit.seed(RT + '/VERSION', b'legacy\n')
    if name == 'read-back-mismatch':
        unit.corrupt = RT + '/slot-a/native_service.tmp'
    if name == 'logs':
        unit.seed(RT + '/logs/main.log', b'\n'.join(LOG_LINES[:8]))
        unit.seed(RT + '/logs.prev/old.log', b'\n'.join(LOG_LINES[8:15]))
        unit.seed(RT + '/snapshots/binary', LOG_LINES[15])
        unit.seed(RT + '/sessions.log.1', OLDER_JOURNAL.encode())
        unit.seed(RT + '/sessions.log', CURRENT_JOURNAL.encode())
        unit.seed('/fs/ram3/nbt-aa-plugin.log', b'plugin uid\n')
        unit.seed(installer.SLOT_INFO, b'running=b\n')
    return unit


def record(name, folder):
    unit = setup(name)
    logs = []
    waits = []
    outcome = {'error': None}
    try:
        if name == 'uninstall':
            with patch.object(installer.time, 'sleep', side_effect=waits.append):
                installer.uninstall(unit, logs.append)
        elif name == 'logs':
            target = folder / 'logs.zip'
            installer.save_logs(unit, logs.append, target)
            with zipfile.ZipFile(target) as archive:
                outcome['archive'] = [[file.filename, b64(archive.read(file))] for file in archive.infolist()]
        else:
            installer.install(unit, logs.append)
    except installer.InstallError as error:
        outcome['error'] = str(error)
    outcome['logs'] = [line for line in logs if not line.startswith(('Done.', 'Slot ')) and 'files saved: ' not in line]
    outcome['waits'] = [seconds * 1000 for seconds in waits]
    outcome['calls'] = unit.calls
    expected_error = name in ('old-package', 'read-back-mismatch')
    assert bool(outcome['error']) == expected_error, (name, outcome['error'])
    if name == 'unchanged':
        assert sum(line.startswith('  same ') for line in logs) == len(PAYLOAD)
    return outcome


def main():
    installer.GERMAN = False
    build = ROOT / 'build'
    build.mkdir(exist_ok=True)
    guards, privacy = corpora()
    names = ('first-install', 'update', 'unchanged', 'old-package', 'read-back-mismatch', 'uninstall', 'logs')
    with tempfile.TemporaryDirectory(dir=build, prefix='phone-reference-') as scratch:
        folder = Path(scratch)
        with patch.object(installer, 'payload_dir', return_value=folder):
            fixture = {
                'license': 'SPDX-License-Identifier: GPL-3.0-only',
                'payload': payload(folder),
                'guards': guards,
                'privacy': privacy,
                'scenarios': {name: record(name, folder) for name in names},
            }
    target = ROOT / 'manager/test/fixtures/phone-sequences.json'
    target.write_text(json.dumps(fixture, separators=(',', ':'), ensure_ascii=True) + '\n', encoding='utf-8')
    print(f'Recorded {len(names)} scenarios, {len(guards)} commands and {len(privacy)} privacy inputs.')


if __name__ == '__main__':
    main()
