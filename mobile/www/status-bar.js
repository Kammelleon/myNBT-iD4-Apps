// SPDX-License-Identifier: GPL-3.0-only
// gives the clock and the battery of the phone the colour that fits the page; a browser has no such bar
{
  const show = () => globalThis.phoneTransport.setStatusBar?.(document.documentElement.dataset.theme);
  document.addEventListener('appearance', show);
  show();
}
