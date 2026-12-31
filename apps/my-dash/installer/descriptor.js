// SPDX-License-Identifier: GPL-3.0-only
// Apps Manager entry point for the My BMW page
const { checkPageUpdate } = require('#nbt/page-update');
const { TABLES } = require('#nbt/sport-channels');
const { sportDescriptor } = require('#nbt/sport-status');
const { loadPayload, validatePayload } = require('./payload');
const paths = require('./paths');
const channels = require('./channels');

const app = sportDescriptor(paths, loadPayload, validatePayload, channels);
const DESCRIPTION = 'MyDash.xml';
// the actions of the toolbar buttons in page/template.xml
const BUTTONS = { flap: 22, drive: 23, map: 24, cooling: 25 };

// the page's files without the buttons the install has no use for
function tailor(files, tables) {
  const chosen = tables ? JSON.parse(tables) : {};
  const { flap, drive, map, cooling } = BUTTONS;
  const unused = [...(chosen.flap_control ? [] : [flap, map]), ...(chosen.drive_control ? [] : [drive]),
    ...(chosen.cooling_control ? [] : [cooling])];
  const xml = unused.reduce((text, action) => text.replace(new RegExp('<button action="' + action + '"[^>]*/>'), ''),
    files[DESCRIPTION].toString('latin1'));
  return { ...files, [DESCRIPTION]: Buffer.from(xml, 'latin1') };
}

module.exports = {
  ...app,
  tailor,
  install: (nbt, providers, files, log, progress, settings) =>
    app.install(nbt, providers, tailor(files, channels.prepareFiles(settings).tables), log, progress, settings),
  // the installed description has only the buttons chosen then, so the comparison drops the same ones
  checkUpdate: async (nbt, pack) =>
    checkPageUpdate(nbt, { ...pack, files: tailor(pack.files, (await nbt.readSetting(TABLES))?.toString('latin1')) }),
};
