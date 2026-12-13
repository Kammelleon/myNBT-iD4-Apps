// SPDX-License-Identifier: GPL-3.0-only
// draw the Android Auto and CarPlay preview card from both logos
const { app, BrowserWindow } = require('electron');
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { setTimeout: delay } = require('node:timers/promises');
const { pathToFileURL } = require('node:url');

const CARD = 'android-auto-and-carplay';
const images = join(process.cwd(), 'docs/images');

app.commandLine.appendSwitch('force-device-scale-factor', '1');
app.disableHardwareAcceleration();
app.setPath('userData', join(process.cwd(), 'build/app-cards-profile'));

function page() {
  const logo = id => pathToFileURL(join(images, 'logos', id + '.svg')).href;
  return `<!doctype html><html><body style="margin:0;width:1280px;height:480px;background:#121317;display:flex;
    align-items:center;justify-content:center;gap:120px;font:600 48px 'Segoe UI',sans-serif;color:#f3f3f3">
    <figure style="margin:0;display:grid;justify-items:center;gap:28px">
      <img src="${logo('android-auto')}" style="width:180px;height:180px;object-fit:contain">Android Auto</figure>
    <figure style="margin:0;display:grid;justify-items:center;gap:28px">
      <img src="${logo('carplay')}" style="width:180px;height:180px;object-fit:contain">CarPlay</figure>
    </body></html>`;
}

async function draw() {
  const window = new BrowserWindow({ width: 1280, height: 480, show: false, useContentSize: true,
    webPreferences: { offscreen: true, javascript: false } });
  const file = join(images, 'card-' + CARD + '.html');
  await fs.writeFile(file, page());
  try {
    await window.loadFile(file);
    await delay(500);
    const image = await window.webContents.capturePage();
    await fs.writeFile(join(images, CARD + '.png'), image.toPNG());
    console.log('Saved docs/images/' + CARD + '.png');
  } finally {
    await fs.rm(file, { force: true });
  }
}

app.whenReady().then(draw).catch(error => {
  console.error(error);
  process.exitCode = 1;
}).finally(() => app.quit());
