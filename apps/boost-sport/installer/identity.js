// SPDX-License-Identifier: GPL-3.0-only
// what makes a file Performance's own
const { sportIdentity } = require('#nbt/sport-identity');
const paths = require('./paths');

const page = ['<pluginApps>', 'text="Performance"', '<imageIdModel id="31" imageId="55000"',
  '<image id="131" model="31">', '</pluginApps>'];
const styles = {
  classic: { marks: ['<hmiState id="10"', '<imageIdModel id="33" imageId="55001"'], ranges: [[55000, 55065]] },
  gauges: { marks: ['<imageIdModel id="33" imageId="55010"', '<imageIdModel id="85"'],
    ranges: [[55000, 55007], [55010, 55073], [55100, 55121], [55130, 55141], [55145, 55156], [55160, 55171],
      [55175, 55186], [55190, 55201]] },
  bars: { marks: ['<imageIdModel id="33" imageId="55010"'],
    ranges: [[55000, 55004], [55010, 55073], [55100, 55119], [55130, 55153], [55160, 55171], [55180, 55197],
      [55200, 55211]] },
  basic: { marks: ['<imageIdModel id="52" imageId="55300"'],
    ranges: [[55000, 55056], [55100, 55140], [55160, 55171], [55200, 55298], [55300, 55330], [55400, 55484],
      [55500, 55525]] },
};

const label = 'a Performance';
const validateIdentity = sportIdentity(paths, { label, etch: '216', page, menu: 'Performance', styles });

module.exports = { validateIdentity };
