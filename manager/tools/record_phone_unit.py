# SPDX-License-Identifier: GPL-3.0-only
# simulate the installer's head unit without a shell or network
import base64
import hashlib
import posixpath
import shlex

import nbt_aa_installer as installer

RT = installer.RT_DIR
PLUGIN = installer.PLUGIN_DIR
HMI = '/var/opt/hmi/data/rw'
OK = (0, b'', b'')
MISSING = (1, b'', b'')


def b64(data):
    return base64.b64encode(data).decode('ascii')


class FakeNbt(installer.Nbt):
    def __init__(self):
        self.dry_run = False
        self.root = ''
        self.log = lambda _: None
        self.calls = []
        self.corrupt = None
        self.files = dict.fromkeys(('/opt/mm/bin/NmeCmdLine', '/opt/mm/lib/cinemo/cinemo_classes.xml',
                                   '/opt/sys/lib/libsys_dsi_colibry.so.3', '/dev/DisplayManager:0'), b'')
        self.dirs = {HMI}

    def execute(self, command, stdin, timeout, check):
        code, stdout, stderr = self.answer(command, stdin)
        self.calls.append([command, hashlib.sha256(stdin).hexdigest(), code, b64(stdout), b64(stderr), timeout, check])
        if check and code:
            message = (stderr or stdout).decode('utf-8', 'replace')
            raise installer.InstallError(f'Command failed ({code}): {command}\n{message}')
        return code, stdout, stderr

    def mkdir(self, path):
        while path not in self.dirs and path != '/':
            self.dirs.add(path)
            path = posixpath.dirname(path)

    def seed(self, path, data):
        self.mkdir(posixpath.dirname(path))
        self.files[path] = data

    def remove(self, path, recursive):
        self.files.pop(path, None)
        if recursive:
            prefix = path + '/'
            self.files = {name: data for name, data in self.files.items() if not name.startswith(prefix)}
            self.dirs = {name for name in self.dirs if name != path and not name.startswith(prefix)}

    def move(self, old, new):
        if old in self.files:
            self.files[new] = self.files.pop(old)
        else:
            assert old in self.dirs, old
            prefix = old + '/'
            for path in sorted(self.dirs.copy()):
                if path == old or path.startswith(prefix):
                    self.dirs.remove(path)
                    self.dirs.add(new + path[len(old):])
            for path in list(self.files):
                if path.startswith(prefix):
                    self.files[new + path[len(old):]] = self.files.pop(path)

    def answer(self, command, stdin):
        if command == 'uname -s; uname -m; uname -r':
            return 0, b'QNX\nx86pc\n6.5.0\n', b''
        if command.startswith('uname -a;'):
            return 0, b'QNX x86pc 6.5.0\nNB IMEI: 12345\n123 native_service\n', b''
        if command.startswith('ls -l '):
            return 0, b'drwx------ NbtAndroidAutoRT\n', b''
        if command.startswith('cksum '):
            paths = shlex.split(command)[1:-1]
            lines = [f'{installer.posix_cksum(self.files[p])} {len(self.files[p])} {p}\n'
                     for p in paths if p in self.files]
            return int(len(lines) != len(paths)), ''.join(lines).encode(), b''
        return self.shell(command, stdin)

    def shell(self, command, stdin):
        if command.startswith('(test ! -d '):
            paths = shlex.split(command.replace(')', ' )').replace('(', '( '))
            folder, old, staging = paths[4], paths[8], paths[12]
            assert folder == PLUGIN and old == RT + '/plugin.old' and staging == RT + '/plugin.new', paths
            if folder in self.dirs:
                self.move(folder, old)
            self.move(staging, folder)
            self.remove(old, True)
            return OK
        if command.startswith('cd '):
            words = shlex.split(command)
            assert words[2:5] == ['&&', 'rm', '-f'], words
            for name in words[5:]:
                self.remove(words[1] + '/' + name, False)
            return OK
        for separator in (' && ', ' || '):
            if separator in command:
                left, right = command.split(separator, 1)
                result = self.shell(left, stdin)
                return self.shell(right, stdin) if bool(result[0]) == (separator == ' || ') else result
        words = shlex.split(command)
        verb, args = words[0], words[1:]
        if verb == 'test':
            if '-o' in args:
                return OK if any(path in self.dirs for path in args if path.startswith('/')) else MISSING
            kind, path = args
            checks = {'-d': path in self.dirs, '-e': path in self.dirs or path in self.files,
                      '-x': path in self.files, '-f': path in self.files, '-s': bool(self.files.get(path))}
            return OK if checks[kind] else MISSING
        if verb == 'cat' and args[0] != '>':
            if args[-2:] == ['2>/dev/null;', 'true']:
                return 0, b''.join(self.files.get(path, b'') for path in args[:2]), b''
            path, = args
            return (0, b'corrupt' if path == self.corrupt else self.files[path], b'') if path in self.files else MISSING
        if verb == 'ls':
            path, = args
            prefix = path + '/'
            names = sorted({name[len(prefix):].split('/')[0] for name in self.dirs.union(self.files)
                            if name.startswith(prefix)})
            return (0, ('\n'.join(['.', '..', *names]) + '\n').encode(), b'') if path in self.dirs else MISSING
        return self.change(verb, args, stdin)

    def change(self, verb, args, stdin):
        if verb == 'mkdir':
            for path in args[1:]:
                self.mkdir(path)
        elif verb == 'rm':
            for path in args[1:]:
                self.remove(path, 'r' in args[0])
        elif verb == 'touch':
            for path in args:
                self.files.setdefault(path, b'')
        elif verb == 'mv':
            self.move(*args)
        elif verb in ('cat', 'echo'):
            path = args[-1]
            self.seed(path, stdin if verb == 'cat' else (args[0] + '\n').encode())
        else:
            assert verb in ('chmod', 'slay'), (verb, args)
        return OK
