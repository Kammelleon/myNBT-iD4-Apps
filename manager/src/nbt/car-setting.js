// SPDX-License-Identifier: GPL-3.0-only
// which car the pages draw: its picture in the head unit, chosen in the window and written into the page's XML
const { InstallError } = require('./errors');
const CARS = require('./cars.json');

const FILE = 'car';
const FIELD = {
  key: FILE, label: 'Car', value: CARS[0].key,
  options: CARS.map(({ key, name }) => ({ value: key, label: name })),
  tip: 'The car in the picture. M models use the picture of their body.',
};

const find = key => CARS.find(car => car.key === key);

// the window sends the fields as settings.dids; no choice keeps what the NBT has
function prepare(settings = {}) {
  const chosen = (settings?.dids ?? settings)?.[FILE];
  if (chosen == null) return undefined;
  if (!find(chosen)) throw new InstallError('Unknown car: ' + chosen);
  return Buffer.from(chosen + '\n');
}

function parse(data) {
  const text = data?.toString('latin1').replace(/\n$/, '');
  return find(text) ? text : CARS[0].key;
}

// a point of the first car's picture, carried over by the two wheel hubs
function moved(car, x, y) {
  const [first, { front, rear }] = [CARS[0], car];
  const [ax, ay] = [first.rear[0] - first.front[0], first.rear[1] - first.front[1]];
  const [bx, by] = [rear[0] - front[0], rear[1] - front[1]];
  const length = ax * ax + ay * ay;
  const [re, im] = [(bx * ax + by * ay) / length, (by * ax - bx * ay) / length];
  const [dx, dy] = [x - first.front[0], y - first.front[1]];
  return [Math.round(front[0] + re * dx - im * dy), Math.round(front[1] + im * dx + re * dy)];
}

const value = (block, id) => Number(new RegExp('<property id="' + id + '" value="(\\d+)"').exec(block)[1]);
const set = (block, id, from, to) =>
  block.replaceAll(new RegExp('((?:id="' + id + '"|conditionValue="\\d") value=)"' + from + '"', 'g'), '$1"' + to + '"');

// the lit dots of the fault memory follow the car; other pages have none
function movedDots(xml, car) {
  const picture = /<image id="990"[\s\S]*?<\/image>/.exec(xml)?.[0];
  if (!picture) return xml;
  const [left, top] = [value(picture, 20), value(picture, 21)];
  return xml.replace(/<image id="100\d"[\s\S]*?<\/image>/g, block => {
    const [x, y, half] = [value(block, 20), value(block, 21), value(block, 9) / 2];
    const [toX, toY] = moved(car, x + half - left, y + half - top);
    return set(set(block, 21, y, top + toY - half), 20, x, left + toX - half);
  });
}

// pack: the checked files of a page; the first car is what they already draw
function dress(pack, settings) {
  const car = find(settings?.[FILE]);
  if (!car || car === CARS[0]) return pack;
  const name = Object.keys(pack.files).find(file => file.endsWith('.xml'));
  const size = height => '<property id="9" value="554"/><property id="10" value="' + height + '"/>';
  const xml = movedDots(pack.files[name].toString('utf8'), car)
    .replace('imageId="' + CARS[0].render + '"', 'imageId="' + car.render + '"')
    .replace('id="200" imageId="55000"', 'id="200" imageId="' + (55000 + 3 * CARS.indexOf(car)) + '"')
    .replaceAll(size(CARS[0].height), size(car.height));
  return { ...pack, files: { ...pack.files, [name]: Buffer.from(xml) } };
}

module.exports = { CARS, FILE, FIELD, prepare, parse, moved, dress };
