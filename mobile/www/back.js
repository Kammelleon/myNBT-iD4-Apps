// SPDX-License-Identifier: GPL-3.0-only
// what Android's Back key does on the page; the answer false means that the app goes to the background
window.phoneBack = () => {
  if (!document.querySelector('#keep-open').hidden) return true;
  const dialog = [...document.querySelectorAll('dialog[open]')].at(-1);
  if (dialog) {
    if (dialog.dispatchEvent(new Event('cancel', { cancelable: true }))) dialog.close();
    return true;
  }
  const list = document.querySelector('#back');
  if (!list.checkVisibility()) return false;
  list.click();
  return true;
};
