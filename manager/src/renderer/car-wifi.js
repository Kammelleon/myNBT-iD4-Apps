// SPDX-License-Identifier: GPL-3.0-only
// the name, the password and the QR code of the car's own Wi-Fi; they are read when asked for and forgotten on closing
(function () {
  const byId = id => document.getElementById(id);
  const SVG = 'http://www.w3.org/2000/svg';
  const MARGIN = 4;
  const dialog = byId('car-wifi');

  function picture(rows) {
    const size = rows.length + 2 * MARGIN;
    const svg = document.createElementNS(SVG, 'svg');
    svg.setAttribute('viewBox', `0 0 ${size} ${size}`);
    svg.setAttribute('role', 'img');
    svg.setAttribute('aria-label', 'QR code to join the Wi-Fi');
    // a code is dark on white in the dark mode too
    const white = document.createElementNS(SVG, 'path');
    white.setAttribute('d', `M0 0h${size}v${size}h-${size}z`);
    white.setAttribute('fill', '#fff');
    const dark = document.createElementNS(SVG, 'path');
    dark.setAttribute('d', rows.flatMap((row, y) => [...row].map((square, x) =>
      square === '1' ? `M${x + MARGIN} ${y + MARGIN}h1v1h-1z` : '')).join(''));
    svg.append(white, dark);
    return svg;
  }

  function note({ on, ssh }) {
    if (!on) return 'The Wi-Fi is off now. It starts with wireless CarPlay or Android Auto.';
    if (!ssh) return 'To use it for apps, tick "Enable SSH and SFTP on port 8000" in Developer Options.';
    return '';
  }

  function clear() {
    byId('car-wifi-code').replaceChildren();
    for (const id of ['name', 'password', 'address', 'note']) byId('car-wifi-' + id).textContent = '';
  }

  function open(wifi) {
    clear();
    byId('car-wifi-found').hidden = !wifi;
    byId('car-wifi-none').hidden = Boolean(wifi);
    if (wifi) {
      byId('car-wifi-code').append(picture(wifi.code));
      byId('car-wifi-name').textContent = wifi.name;
      byId('car-wifi-password').textContent = wifi.password;
      byId('car-wifi-address').textContent = wifi.address + ', port ' + wifi.port;
      byId('car-wifi-note').textContent = note(wifi);
    }
    if (!dialog.open) dialog.showModal();
  }

  byId('car-wifi-close').addEventListener('click', () => dialog.close());
  dialog.addEventListener('close', clear);
  window.carWifi = { open, close: () => dialog.close() };
})();
