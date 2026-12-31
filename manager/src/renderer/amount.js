// SPDX-License-Identifier: GPL-3.0-only
// an amount typed into a setting: 1.45 or 1,45 in the window, 145 hundredths in the value
(function (root) {
  // text that is no amount stays as it is, so nobody's typing gets lost
  function read(text) {
    const typed = text.trim().replace(',', '.');
    return /^\d{1,4}(\.\d{0,3})?$/.test(typed) ? String(Math.round(Number(typed) * 100)) : text.trim();
  }

  const show = value => (/^\d+$/.test(value) ? (value / 100).toFixed(2) : value);
  const fits = ({ lowest, highest }, value) => value === '' || (/^\d+$/.test(value) && +value >= lowest && +value <= highest);
  const range = ({ lowest, highest, unit }) => show(String(lowest)) + ' to ' + show(String(highest)) + ' ' + unit;

  function input({ amount }) {
    const field = document.createElement('input');
    field.type = 'text';
    field.inputMode = 'decimal';
    field.autocomplete = 'off';
    field.maxLength = 8;
    field.placeholder = 'Such as ' + amount.example;
    return field;
  }

  if (typeof module === 'object' && module.exports) module.exports = { fits, range, read, show };
  else root.amount = { fits, input, range, read, show };
})(this);
