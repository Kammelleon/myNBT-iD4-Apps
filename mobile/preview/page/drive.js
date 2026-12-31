// SPDX-License-Identifier: GPL-3.0-only
// lets the pictures script press controls and measure the page; part of the preview only
(() => {
  const { measure, shown } = window.pageCheck;
  const answer = data => fetch('/driven', { method: 'POST', body: JSON.stringify(data) });

  const steps = {
    tap: selector => document.querySelector(selector).click(),
    focus: selector => document.querySelector(selector).focus(),
    set: ([selector, value]) => {
      const field = document.querySelector(selector);
      field.value = value;
      field.dispatchEvent(new Event('input', { bubbles: true }));
      field.dispatchEvent(new Event('change', { bubbles: true }));
    },
    tick: selector => { for (const box of document.querySelectorAll(selector)) if (!box.checked) box.click(); },
    show: selector => document.querySelector(selector).scrollIntoView({ block: 'center' }),
    top: () => scrollTo(0, 0),
    reload: () => location.reload(),
    forget: () => localStorage.clear(),
    until: async selector => {
      for (let tries = 0; tries < 600; tries += 1) {
        const element = document.querySelector(selector);
        if (element && shown(element)) return;
        await new Promise(done => setTimeout(done, 100));
      }
      throw new Error('Not shown: ' + selector);
    },
  };

  const orders = new EventSource('/drive');
  orders.addEventListener('leave', () => orders.close());
  orders.onmessage = async ({ data }) => {
    const { id, step, value } = JSON.parse(data);
    try {
      await steps[step]?.(value);
      await answer({ id, value: measure() });
    } catch (error) {
      await answer({ id, error: error.message });
    }
  };
})();
