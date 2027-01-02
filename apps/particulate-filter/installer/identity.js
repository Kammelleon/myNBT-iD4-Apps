// SPDX-License-Identifier: GPL-3.0-only
// identity checks for the Particulate filter payload
const { sportIdentity } = require('#nbt/sport-identity');
const paths = require('./paths');

const page = ['<pluginApps>', 'text="Particulate filter"', '</pluginApps>'];
const panel = ['<imageIdModel id="200" imageId="55000"', '<image id="300" model="200">'];
const styles = {
  classic: { marks: ['<hmiState id="10"', '<imageIdModel id="31" imageId="55000"', '<image id="131" model="31">',
    '<imageIdModel id="33" imageId="55007"'], ranges: [[55000, 55072]] },
  basic: { marks: [...panel, '<imageIdModel id="209" imageId="55042"'],
    ranges: [[55000, 55012], [55016, 55095], [55100, 55181], [55190, 55231], [55240, 55278], [55280, 55345], [55400, 55401]] },
  gauges: { marks: [...panel, '<imageIdModel id="210" imageId="55178"'],
    ranges: [[55000, 55012], [55016, 55047], [55070, 55117], [55120, 55157], [55170, 55233], [55250, 55313],
      [55320, 55360], [55400, 55401]] },
  bars: { marks: [...panel, '<imageIdModel id="210" imageId="55180"'],
    ranges: [[55000, 55012], [55016, 55063], [55070, 55117], [55120, 55157], [55170, 55170], [55180, 55251], [55400, 55401]] },
};

const label = 'a Particulate filter';
const validateIdentity = sportIdentity(paths, { label, etch: '228', page, menu: 'Particulate filter', styles });

module.exports = { validateIdentity };
