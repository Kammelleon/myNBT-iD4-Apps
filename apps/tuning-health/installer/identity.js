// SPDX-License-Identifier: GPL-3.0-only
// identify Tuning Health files before installation
const { sportIdentity } = require('#nbt/sport-identity');
const paths = require('./paths');

const page = ['<pluginApps>', 'text="Health"', '<imageIdModel id="31" imageId="55000"',
  '<image id="131" model="31">', '</pluginApps>'];
const styles = {
  classic: { marks: ['<hmiState id="10"', '<imageIdModel id="32" imageId="55111"'], ranges: [[55000, 55222]] },
  basic: { marks: ['<imageIdModel id="33" imageId="55012"'],
    ranges: [[55000, 55537], [55600, 55609], [55620, 55685]] },
  gauges: { marks: ['<imageIdModel id="33" imageId="55006"'],
    ranges: [[55000, 55093], [55100, 55152], [55200, 55373], [55380, 55385], [55600, 55637], [55640, 55669],
      [55700, 55752]] },
  bars: { marks: ['<imageIdModel id="33" imageId="55020"'],
    ranges: [[55000, 55005], [55010, 55143], [55170, 55206], [55210, 55313], [55320, 55325]] },
};

const label = 'a Tuning Health';
const validateIdentity = sportIdentity(paths, { label, etch: '226', page, menu: 'Health', styles });

module.exports = { validateIdentity };
