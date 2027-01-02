// SPDX-License-Identifier: GPL-3.0-only
// the values the My BMW page reads, in the order of dash::Channel, and the tools behind its buttons
const { InstallError } = require('#nbt/errors');
const { sportChannels } = require('#nbt/sport-channels');
const { PROFILES, listed } = require('#nbt/profiles');

const base = sportChannels(['boost_abs', 'boost_target', 'rail_actual', 'rail_target', 'lambda_actual',
  'lambda_target', 'charge_air', 'ambient', 'oil_sensor', 'gearbox_oil', 'oil_pressure', 'oil_pressure_target', 'battery_voltage'], { '12': '', '18': '' });

// what the profiles do not have, from the same table of the N55's MEVD17.2: battery voltage at its sensor, exhaust flap,
// coolant target, oil pressure and its target in hPa; the transfer case line comes between them
const N55 = ['12 586A 2 0.00025 1 6 0', '12 4A65 1 1 1 0 0', '12 4310 2 0.01 1 0 1', '12 586F 2 1 1 0 1',
  '12 5862 2 1 1 0 0'];
// S63TU (F10 M5): battery voltage (586A) and coolant target (4310) verified on 0F1A10; no analog oil pressure sensor
const S63TU = ['12 586A 2 0.00025 1 6 0', '-', '12 4310 2 0.01 1 0 1', '-', '-'];
const MORE = { MEVD172Y: N55, S63TU_R0: S63TU };
// the other tables with the same coolant target row
const TARGET = '12 4310 2 0.01 1 0 1';
const COOLANT = { MEVD1724: TARGET, MEVD1725: TARGET, N55_ALP: TARGET, S55: TARGET };
// only a diesel's table has soot; a diesel's page shows it where a petrol's shows the oil pressure
const isDiesel = table => Boolean(PROFILES[table]?.values.soot);
function sootLine(table) {
  const { did, bytes, mul, div, add, signed } = PROFILES[table].values.soot;
  return [VALUE_ECU, did, bytes, mul, div, add, signed ? 1 : 0, ...(listed(table) ? ['list'] : [])].join(' ');
}
const VALUE_ECU = '12';
// a diesel's battery voltage in mV; 4201 is the air pressure on petrol engines
const dieselVolts = table => [VALUE_ECU, '4201', 2, 0.389105, 1000, 0, 0, ...(listed(table) ? ['list'] : [])].join(' ');

// xDelete Live's mode
const DRIVE = '19 400B 1 1 1 0 0 @10';

const CONTROLS = [
  { key: 'flap_control', label: 'Map and exhaust flap buttons', value: '', petrolOnly: true,
    options: [{ value: '', label: 'Off' }, { value: 'mhd', label: 'MHD+ is flashed' }],
    tip: 'The buttons use what MHD+ adds to the engine control unit. A tune without a function refuses its button.' },
  { key: 'cooling_control', label: 'Maximum cooling button', value: '', petrolOnly: true,
    options: [{ value: '', label: 'Off' }, { value: 'mhd', label: 'MHD+ with maximum cooling' }],
    tip: 'Not every MHD+ tune has it. Leave this off when MHD shows no cooling option for your car.' },
  { key: 'drive_control', label: 'AWD mode button', value: '',
    options: [{ value: '', label: 'Off' }, { value: 'xdelete', label: 'xDelete Live is flashed' }],
    tip: 'The button uses the modes that xDelete Live adds to the transfer case. Without it, leave this off.' },
];
// the window shows the preview that has the words of the chosen options, and hides what a diesel does not have
const word = (key, value) => key === '12' ? isDiesel(value) && 'diesel' : key === '18' ? value === 'manual' && 'manual' :
  value && { flap_control: 'flap', drive_control: 'awd' }[key];
const settingsFields = [...base.settingsFields, ...CONTROLS].map(field => ({ ...field,
  options: field.options.map(option => {
    const preview = word(field.key, option.value);
    return preview ? { ...option, preview } : option;
  }) }));
const defaults = Object.fromEntries(settingsFields.map(({ key, value }) => [key, value]));

function controls(settings) {
  return Object.fromEntries(CONTROLS.map(({ key, label, options }) => {
    const chosen = String(settings[key] ?? '');
    if (!options.some(({ value }) => value === chosen)) throw new InstallError('Unknown choice for ' + label + ': ' + chosen);
    return [key, chosen];
  }));
}

function prepareFiles(settings = {}) {
  const given = settings?.dids ?? settings ?? {};
  const chosen = controls(given);
  const diesel = isDiesel(given['12']);
  // a diesel has none of what MHD+ adds, whatever an earlier choice says
  if (diesel) chosen.flap_control = chosen.cooling_control = '';
  // left out when off, as in the files of installs from before this choice
  if (!chosen.cooling_control) delete chosen.cooling_control;
  const files = base.prepareFiles(given);
  if (!files.channels) {
    if (Object.values(chosen).some(Boolean)) {
      throw new InstallError('Choose the engine control unit table before a button. Detect control units picks it.');
    }
    return files;
  }
  // the profile's oil pressure, its target and battery voltage end the shared values; a table's own lines in MORE replace them
  const shared = files.channels.toString().trimEnd().split('\n');
  const sensor = shared.pop();
  const aim = shared.pop();
  const oil = shared.pop();
  const [volts, flap, ...rest] = MORE[given['12']] ?? [sensor, '-', COOLANT[given['12']] ?? '-', oil, aim];
  if (diesel) rest[1] = sootLine(given['12']);
  const lines = [diesel ? dieselVolts(given['12']) : volts, flap, chosen.drive_control ? DRIVE : '-', ...rest];
  return {
    channels: Buffer.from([...shared, ...lines].join('\n') + '\n'),
    // the page and nbt_switch read the choices and the gearbox from here
    tables: Buffer.from(JSON.stringify({ ...JSON.parse(files.tables), ...chosen, ...(diesel && { engine: 'diesel' }) }) + '\n'),
  };
}

// the choices an install left; null when its files are not what they give
function match(text, tables) {
  if (text == null) return { ...defaults };
  try {
    const chosen = JSON.parse(tables);
    return prepareFiles(chosen).tables?.toString() === tables ? { cooling_control: '', ...chosen } : null;
  } catch {
    return null;
  }
}

module.exports = { ...base, settingsFields,
  prepare: settings => prepareFiles(settings).channels, prepareFiles, match };
