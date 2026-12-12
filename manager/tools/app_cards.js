// SPDX-License-Identifier: GPL-3.0-only
// draw the CarPlay and Android Auto preview cards from their logos
const { app, BrowserWindow } = require('electron');
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { setTimeout: delay } = require('node:timers/promises');
const { pathToFileURL } = require('node:url');

const CARDS = [['carplay', 'CarPlay'], ['android-auto', 'Android Auto']];
const images = join(process.cwd(), 'docs/images');

app.commandLine.appendSwitch('force-device-scale-factor', '1');
app.disableHardwareAcceleration();
app.setPath('userData', join(process.cwd(), 'build/app-cards-profile'));

function page(logo, name) {
  return `<!doctype html><html><body style="margin:0;width:1280px;height:480px;background:#121317;display:flex;
    align-items:center;justify-content:center;gap:56px;font:600 72px 'Segoe UI',sans-serif;color:#f3f3f3">
    <img src="${pathToFileURL(logo).href}" style="width:200px;height:200px;object-fit:contain">
    <span>${name}</span></body></html>`;
}

async function draw() {
  const window = new BrowserWindow({ width: 1280, height: 480, show: false, useContentSize: true,
    webPreferences: { offscreen: true, javascript: false } });
  for (const [id, name] of CARDS) {
    const file = join(images, 'card-' + id + '.html');
    await fs.writeFile(file, page(join(images, 'logos', id + '.svg'), name));
    try {
      await window.loadFile(file);
      await delay(500);
      const image = await window.webContents.capturePage();
      await fs.writeFile(join(images, id + '.png'), image.toPNG());
      console.log('Saved docs/images/' + id + '.png');
    } finally {
      await fs.rm(file, { force: true });
    }
  }
}

app.whenReady().then(draw).catch(error => {
  console.error(error);
  process.exitCode = 1;
}).finally(() => app.quit());
