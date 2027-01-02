// SPDX-License-Identifier: GPL-3.0-only
// identity checks for the Battery payload
const { sportIdentity } = require('#nbt/sport-identity');
const paths = require('./paths');

const page = ['<pluginApps>', 'text="Battery"', '</pluginApps>'];
const panel = ['<imageIdModel id="200" imageId="55000"', '<image id="300" model="200">'];
const column = [[55070, 55117], [55120, 55157], [55160, 55163]];
const styles = {
  classic: { marks: ['<hmiState id="10"', '<imageIdModel id="31" imageId="55000"', '<image id="131" model="31">',
    '<imageIdModel id="33" imageId="55007"'], ranges: [[55000, 55072]] },
  basic: { marks: [...panel, '<imageIdModel id="206" imageId="55100"'],
    ranges: [[55000, 55008], [55032, 55079], [55100, 55181], [55190, 55222], [55230, 55233], [55400, 55415]] },
  gauges: { marks: [...panel, '<imageIdModel id="210" imageId="55178"'],
    ranges: [[55000, 55008], [55032, 55047], ...column, [55170, 55233], [55250, 55313], [55400, 55415]] },
  bars: { marks: [...panel, '<imageIdModel id="210" imageId="55170"'],
    ranges: [[55000, 55008], [55010, 55011], [55016, 55063], ...column, [55170, 55170], [55180, 55195], [55200, 55271], [55400, 55415]] },
};

const validateIdentity = sportIdentity(paths, { label: 'a Battery', etch: '231', page, menu: 'Battery', styles });

module.exports = { validateIdentity };
