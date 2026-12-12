# SPDX-License-Identifier: GPL-3.0-only
# define synthetic inputs for the phone installer reference recordings
import nbt_aa_installer as installer

from record_phone_unit import PLUGIN, RT, b64

PAYLOAD = [
    ('slot/native_service', '{slot}/native_service', '700', b'native_service\n'),
    ('slot/oneplus_native', '{slot}/oneplus_native', '700', b'oneplus_native\n'),
    ('slot/nbt_knob', '{slot}/nbt_knob', '700', b'nbt_knob\n'),
    ('slot/nbt_hwvideo', '{slot}/nbt_hwvideo', '700', b'nbt_hwvideo\n'),
    ('slot/decode_runner', '{slot}/decode_runner', '700', b'decode_runner\n'),
    ('slot/nbt_cluster', '{slot}/nbt_cluster', '700', b'nbt_cluster\n'),
    ('slot/accessory_window', '{slot}/accessory_window', '700', b'accessory_window\n'),
    ('slot/fifo_http', '{slot}/fifo_http', '700', b'fifo_http\n'),
    ('slot/cert.pem', '{slot}/cert.pem', '600', b'cert.pem\n'),
    ('slot/key.pem', '{slot}/key.pem', '600', b'key.pem\n'),
    ('slot/ca.pem', '{slot}/ca.pem', '600', b'ca.pem\n'),
    ('slot/boot.sh', '{slot}/boot.sh', '700', b'boot.sh\n'),
    ('slot/restart.sh', '{slot}/restart.sh', '700', b'restart.sh\n'),
    ('slot/gpu-watch.sh', '{slot}/gpu-watch.sh', '700', b'gpu-watch.sh\n'),
    ('slot/a2i-shim.sh', '{slot}/a2i-shim.sh', '700', b'a2i-shim.sh\n'),
    ('slot/libNbtAndroidAutoMain.so', '{slot}/libNbtAndroidAutoMain.so', '755', b'libNbtAndroidAutoMain.so\n'),
    ('slot/NbtAndroidAuto.xml', '{slot}/NbtAndroidAuto.xml', '644', b'NbtAndroidAuto.xml\n'),
    ('slot/NbtAndroidAuto_ALL_Texts.zip', '{slot}/NbtAndroidAuto_ALL_Texts.zip', '644', b'NbtAndroidAuto_ALL_Texts.zip\n'),
    ('slot/NbtAndroidAuto_ALL_Images.zip', '{slot}/NbtAndroidAuto_ALL_Images.zip', '644', b'NbtAndroidAuto_ALL_Images.zip\n'),
    ('slot/nbt_carplay', '{slot}/nbt_carplay', '700', b'nbt_carplay\n'),
    ('slot/nbt_decoder', '{slot}/nbt_decoder', '700', b'nbt_decoder\n'),
    ('rt/carplay.oem-icon.png', RT + '/carplay.oem-icon.png', '644', b'\x89PNG\r\n\x1a\n'),
    ('plugin/libNbtAndroidAuto.so', PLUGIN + '/libNbtAndroidAuto.so', '755', b'\x7fELF\x00loader\xa0'),
    ('plugin/NbtAndroidAuto.manifest', PLUGIN + '/NbtAndroidAuto.manifest', '644', b'loader=libNbtAndroidAuto.so\n'),
]

LOG_LINES = [
    b'aa:bb:cc:12:34:56 or AA-BB-CC-12-34-57, but not aa:bb:cc:12:34:56:78',
    b'osName: "iPhone OS", name: "Phone "test"", model: "phone"',
    b'name: "phone"}\r\niPhone "Phone \xc5\x81" (model)',
    b'Wi-Fi "Home network", channel 12\nWi-Fi "Other network" (connected)',
    b'InitiateCall +1234567890 (nbt_knob)\nInitiateCall redial (nbt_knob)',
    b'pair: saved (HostID identifier) and HostID test\xa0more)',
    b'airplay: identity identifier, key ABCDEF...\nairplay: new identity different',
    b'[Cluster] to the iPhone: dial 123456\n[Cluster] push on "dial 123456" (id)',
    b'[Cluster] recent calls (5), list ab: Lea 12345; focus 2',
    b'pair-setup M5: iPhone phone-id\npair-verify done: iPhone other-id, key ...',
    b'FE80::abba:1234%en0 2001:ab::c 0fe80::a',
    b'Serial Number: op\xff\n"UDID": "private value" IMEI = 123456',
    b'WBAAA11110AB12345 and 12345678901234567 and AAAAAAAAAAAAAAAAA',
    b'call +123456789012345, +000000000 and x+1234567890 and +1234567890123456',
    b'\x00\x81 name: "Phone"\r\n',
    b'\x00' * 5 + b'name: "binary"',
    b'\x00' * 5 + b'name: "text"\n' + b'x' * 488,
    b'',
]

OLDER_JOURNAL = ('   0.000 service start\n   1.000 session 1 end kind=CP result=STOP phase=ready\n'
                 '  12.000 session 2 start kind=AA\n  13.000 session 2 end session_ms=1000\n'
                 '  15.000 session 3 start kind=CP\n')
CURRENT_JOURNAL = ('   0.000 service start\n   1.000 session 4 start kind=CP\n' +
                   ''.join(f'  {seconds}.000 diagnostic line\n' for seconds in range(2, 31)) +
                   '   0.000 service start\n   1.000 session 5 start kind=AA\n')


def command_inputs():
    slot = RT + '/slot-a'
    changes = ['rm', 'rmdir', 'mv', 'cp', 'touch', 'mkdir', 'chmod', 'ln']
    commands = [
        f'{verb} ' + ('755 ' if verb == 'chmod' else '') + path
        for verb in changes for path in [slot + '/file', '/etc/file', 'relative']
    ]
    commands += [
        f'rm -rf {slot}/{name}' for name in ['.', '..', '../slot-b', './safe', '*', '?', '[ab]', '$FILE', '`x`', '~x']
    ]
    commands += [
        f'cd {slot} && touch file', f'cd {slot} && cd sub && rm -f file', 'cd /tmp && mkdir sub',
        'cd && ls', 'cd /', 'cd //', 'cd ///', f'cd {RT}///slot-a/ && touch file',
        f'rm -f {RT}x/file', f"rm -f '{slot}/has space'", f'touch //{slot.lstrip("/")}/x',
        f'touch ///{slot.lstrip("/")}/x', f'touch "{slot}/\\q"', f'touch {slot}/\\#literal',
        f'touch {slot}/#comment', f'touch {slot}/\\', f"touch '{slot}/x", 'touch ""',
        f"VAR=x /bin/chmod 700 '{slot}/file'", 'A=1 B=2 touch /outside',
        'slay -f -Q -s TERM native_service', 'slay -f -Q -s TERM nbt_cluster', 'slay random',
        'slay -Q', 'slay -s TERM HmiMain3D', 'slay nbt_cluster other', 'slay other nbt_cluster',
        f'cat > {slot}/file', 'cat >> /etc/file', 'cat > relative', f'cd {slot} && echo a >> file',
        'uname -s; uname -m; uname -r', 'pidin 2>&1 | grep nbt_', 'cat /etc/file 2>/dev/null; true',
        f'(test ! -d {PLUGIN} || mv {PLUGIN} {RT}/plugin.old) && mkdir {PLUGIN}',
        '/bin/cat /etc/file', 'A=B /bin/cat /etc/file', 'ls | grep file', 'test -f /etc/file && true',
        'cat /etc/file >/dev/null', 'grep file < /etc/file', 'cat /etc/file >',
        f'echo "#test" > {slot}/file', 'true # ignore words\nls', 'true;false', 'true;;;;ls',
        'true || (false)', 'true\t &&\r\n ls', '# comment', '',
    ]
    return commands


def corpora():
    guards = []
    for command in command_inputs():
        try:
            parts = installer.simple_commands(command)
        except ValueError:
            parts = None
        guards.append([command, parts, installer.refused(command), installer.reads_only(command)])
    privacy = []
    for data in [*LOG_LINES, b'\n'.join(LOG_LINES[:-3])]:
        scrubbed, counts = installer.scrub(data)
        privacy.append([b64(data), b64(scrubbed), counts])
    return guards, privacy
