// SPDX-License-Identifier: GPL-3.0-only
// which release packages the Manager accepts, before any command reaches the head unit
const assert = require('node:assert/strict');
const { createHash } = require('node:crypto');
const { test } = require('node:test');
const { PLUGIN, RT, REQUIRED } = require('#nbt/phone/paths');
const { loadPackage } = require('#nbt/phone/payload');
const { zip } = require('#nbt/phone/zip');

const file = (source, target, data = 'x', mode = '644') => ({ source, target, mode, data: Buffer.from(data) });
const good = [...REQUIRED.map(name => file('slot/' + name, '{slot}/' + name)),
  file('plugin/loader', PLUGIN + '/libNbtAndroidAuto.so'), file('plugin/manifest', PLUGIN + '/NbtAndroidAuto.manifest')];

function pack(entries, { folder = 'Package-1/', manifest = {}, replaced = {} } = {}) {
  const files = entries.map(({ data, ...entry }) => ({ ...entry, size: data.length,
    sha256: createHash('sha256').update(data).digest('hex') }));
  const text = JSON.stringify({ layout: 'slots', version: 'v1+CLEAN', files, ...manifest });
  const contents = entries.map(({ source, data }) => [folder + 'payload/' + source, replaced[source] ?? data]);
  return zip([[folder + 'install.py', Buffer.from('tool')], [folder + 'payload/manifest.json', Buffer.from(text)], ...contents],
    new Date(2026, 0, 1));
}

const load = (entries, options) => loadPackage(pack(entries, options));

test('a package may bring programs, pictures and fonts this Manager does not know', () => {
  const extra = [file('slot/new', '{slot}/new_program-2.sh', 'new', '700'), file('rt/icon', RT + '/carplay.oem-icon.png')];
  const { providers, files } = load([...good, ...extra]);
  assert.equal(providers, 'v1+CLEAN');
  assert.deepEqual(files.map(({ target }) => target), [...good, ...extra].map(({ target }) => target));
  assert.equal(files.find(({ source }) => source === 'slot/new').data.toString(), 'new');
  assert.equal(load(good, { folder: '' }).files.length, good.length);
});

test('the parts that work without a cable are installed, the start without coding is left out', () => {
  const wireless = [file('rt/wifi', RT + '/wifi.conf.default'), file('rt/stick', RT + '/wifi-firmware/rtl8821aufw.bin'),
    file('rt/licence', RT + '/wifi-firmware/rtl8821aufw.bin.licence.txt')];
  const start = [file('srm/guard', '/var/opt/sys/libnbt_aa_guard.so', 'x', '755'), file('srm/config', '/var/opt/sys/srm.cfg')];
  const { files } = load([...good, ...wireless, ...start]);
  assert.deepEqual(files.map(({ target }) => target), [...good, ...wireless].map(({ target }) => target));
});

test('a package without a file the loader needs is refused', () => {
  for (const { target } of good) {
    assert.throws(() => load(good.filter(entry => entry.target !== target)), { message: 'Invalid package: missing ' + target });
  }
});

test('targets outside the two slots and the loader folder, records and settings are refused', () => {
  const targets = [RT + '/slot-b', RT + '/slot-a/native_service', RT + '/vid.dpi', RT + '/slot', RT + '/../x.png',
    RT + '/wifi.conf', RT + '/wifi.psk', RT + '/wifi-firmware/', RT + '/wifi-firmware/../slot', RT + '/wifi-firmware/a/b',
    '/var/opt/sys/other.so', '/var/opt/sys/srm.cfg.tmp', '{slot}/sub/x', '{slot}/..', '{slot}/.hidden', '{slot}/', '{slot}/proven', '{slot}/unproven', '{slot}/installing',
    '{slot}/version', '{slot}/version.tmp', '{slot}/slot', '{slot}/vid.dpi', "{slot}/a'b", '{slot}/a b', PLUGIN + '/other.so', '/etc/passwd', '', null];
  for (const target of targets) {
    assert.throws(() => load([...good, file('slot/odd', target)]), /Invalid package target/, String(target));
  }
  assert.throws(() => load([...good, file('slot/odd', '{slot}/odd', 'x', '4755')]), /Invalid package target or mode/);
  assert.throws(() => load([...good, file('slot/twice', '{slot}/boot.sh')]), /listed twice/);
});

test('damaged, empty and foreign packages are refused', () => {
  assert.throws(() => load(good, { replaced: { 'slot/boot.sh': Buffer.from('y') } }), { message: 'Package damaged: slot/boot.sh' });
  assert.throws(() => load([...good, file('slot/empty', '{slot}/empty', '')]), { message: 'Package damaged: slot/empty' });
  assert.throws(() => loadPackage(Buffer.from('not a zip')), /Package damaged: no end record/);
  assert.throws(() => loadPackage(zip([['readme.txt', Buffer.from('x')]], new Date(2026, 0, 1))), /no payload\/manifest\.json/);
  assert.throws(() => load(good, { manifest: { layout: 'flat' } }), /Unknown package format/);
  assert.throws(() => load(good, { manifest: { version: 'a b' } }), /Invalid package version/);
});
