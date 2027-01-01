// SPDX-License-Identifier: GPL-3.0-only
// measures the page for the pictures script; part of the preview only
(() => {
  const shown = element => element.checkVisibility() && element.getBoundingClientRect().width > 0;
  const name = element => element.id || element.className || element.tagName;

  // what sticks out of the page, and controls that a finger does not hit well
  function measure() {
    const all = [...document.querySelectorAll('body *')].filter(shown);
    const wide = all.filter(element => {
      const { left, right } = element.getBoundingClientRect();
      return (left < -1 || right > innerWidth + 1) && !element.closest('pre, svg');
    });
    const small = all.filter(element => element.matches('button, select, input:not([type=checkbox], [type=radio])') &&
      element.getBoundingClientRect().height < 38 && !element.matches('.author, .detected button'));
    return { width: innerWidth, scroll: document.documentElement.scrollWidth,
      wide: wide.map(name), small: small.map(name) };
  }

  window.pageCheck = { measure, shown };
})();
