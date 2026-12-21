// SPDX-License-Identifier: GPL-3.0-only
// verify the description and image ranges of the blade bar package
const { sportIdentity } = require('#nbt/sport-identity');
const paths = require('./paths');

const page = ['<imageIdModel id="200" imageId="55000"', '<image id="300" model="200">',
  '<imageIdModel id="201" imageId="55004"', '<imageIdModel id="243" imageId="55180"'];
const ranges = () => [[55000, 55007], [55010, 55137], [55140, 55187]];
const validateBars = sportIdentity({ ...paths, PREFIX: 'boost-and-torque' }, {
  label: 'a Boost and Torque', etch: '214', menu: 'Boost', page, ranges,
});

function validateIdentity(files) {
  if (files[paths.NAME + '.xml'].includes('<imageIdModel id="200"')) validateBars(files);
}

module.exports = { validateIdentity };
