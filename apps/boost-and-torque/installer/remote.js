// SPDX-License-Identifier: GPL-3.0-only
const { PageRemote } = require('#nbt/page-remote');
const paths = require('./paths');
const { READER_RUN, SPEED, UNITS, STYLE, readerCommand } = paths;
const allowed = require('./whitelist');
const { DIDS, TABLE, matchTable, parseProfile, prepareProfile } = require('./dids');
const { detectedTables } = require('#nbt/identify');
const { prepareStyle, parseStyle } = require('#nbt/style-choice');
const { prepareUnits, parseUnits } = require('#nbt/units-setting');

class BoostAndTorqueNbt extends PageRemote {
  constructor(transport) {
    super(transport, paths, allowed);
  }

  async remove(name) {
    // both replacement and removal start by disarming the page
    if (name === 'armed' && !await this.exists(paths.STOP, '-d')) await this.run("mkdir '" + paths.STOP + "'");
    return super.remove(name);
  }

  async resetProofs() {
    for (const name of paths.PROOFS) await this.remove(name);
  }

  clearRuntime(options) {
    return this.run("rm -f '" + READER_RUN + "'", options);
  }

  async resetSettings() {
    for (const name of [SPEED, SPEED + '.tmp']) await this.remove(name);
  }

  // the control unit values for nbt_boost, checked before the install changes anything
  prepareSettings(settings) {
    return { ...prepareProfile(settings), units: prepareUnits(settings), style: prepareStyle(settings) };
  }

  // written before the page is armed; no units choice keeps the NBT's own
  async writeSettings(prepared) {
    await this.remove(TABLE);
    if (prepared.dids) {
      await this.write(DIDS, prepared.dids);
      await this.write(TABLE, prepared.table);
    } else {
      await this.remove(DIDS);
      await this.remove(DIDS + '.tmp');
      await this.remove(TABLE + '.tmp');
    }
    if (prepared.units) await this.write(UNITS, prepared.units);
    if (prepared.style) await this.write(STYLE, prepared.style);
    else await this.remove(STYLE);
  }

  // what OPTION > Settings > Units or the last install left on the NBT
  async readUnits() {
    return parseUnits(await this.readSetting(UNITS));
  }

  async readStyle() {
    return parseStyle(await this.readSetting(STYLE));
  }

  async readProfile() {
    const profile = parseProfile((await this.readSetting(DIDS))?.toString('latin1'));
    const saved = profile && (await this.readSetting(TABLE))?.toString('latin1').trim();
    return matchTable(profile, saved, detectedTables(this.transport)?.['12']);
  }

  async readRecord(path) {
    const data = await this.readLog(path);
    return data?.toString('latin1').replace(/[\x80-\xff]/g, '\ufffd').trim() ?? null;
  }

  runReader(seconds) {
    return this.run(readerCommand(seconds), { timeout: seconds == null ? 60 : seconds + 60, check: false });
  }

  async readSpeed() {
    return this.readSetting(SPEED);
  }
}

module.exports = { BoostAndTorqueNbt };
