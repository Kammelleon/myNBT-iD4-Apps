// SPDX-License-Identifier: GPL-3.0-only
const test = require('node:test');
const assert = require('node:assert');
const { CARS, dress, moved, prepare, parse } = require('#nbt/car-setting');

const image = (id, x, y, w, h) => '<image id="' + id + '"><property id="9" value="' + w + '"/><property id="10" value="' + h +
  '"/><property id="21" value="' + y + '"/><property id="20" value="' + x + '"><assignment conditionValue="0" value="' + x +
  '"/><assignment conditionValue="1" value="2000"/></property></image>';
const xml = '<imageIdModel id="240" imageId="58876"/>' + image(990, 436, 34, 554, 312) + image(1000, 586, 178, 92, 92);

test('the chosen car changes the picture, its height and the dots', () => {
  const pack = { files: { 'A.xml': Buffer.from(xml) } };
  assert.strictEqual(dress(pack, { car: 'f10' }), pack);
  const text = dress(pack, { car: 'f15' }).files['A.xml'].toString();
  const [x, y] = moved(CARS.find(car => car.key === 'f15'), 196, 190);
  assert.match(text, /imageId="64194"/);
  assert.match(text, /value="554"\/><property id="10" value="332"/);
  assert.ok(text.includes(image(1000, 436 + x - 46, 34 + y - 46, 92, 92)));
});

test('the wheel hubs land on the hubs of the other car', () => {
  for (const car of CARS) {
    assert.deepStrictEqual(moved(car, ...CARS[0].front), car.front);
    assert.deepStrictEqual(moved(car, ...CARS[0].rear), car.rear);
  }
});

test('only a known car is written', () => {
  assert.strictEqual(prepare({ dids: { car: 'f11' } }).toString(), 'f11\n');
  assert.strictEqual(parse(Buffer.from('nonsense\n')), 'f10');
  assert.throws(() => prepare({ car: 'e90' }), /Unknown car/);
});
