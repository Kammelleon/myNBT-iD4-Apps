// SPDX-License-Identifier: GPL-3.0-only
// serves the phone's page on this computer: files, the page's requests and the events for it
const fs = require('node:fs/promises');
const { once } = require('node:events');
const http = require('node:http');
const { extname, join, normalize } = require('node:path');
const { createDriver } = require('./drive');

const TYPES = { '.html': 'text/html; charset=utf-8', '.js': 'text/javascript',
  '.css': 'text/css', '.png': 'image/png' };
const LARGEST = 1024 * 1024;

async function body(request) {
  const chunks = [];
  let size = 0;
  for await (const chunk of request) {
    size += chunk.length;
    if (size > LARGEST) throw new Error('The request is too large.');
    chunks.push(chunk);
  }
  return JSON.parse(Buffer.concat(chunks).toString('utf8'));
}

async function sendFile(folder, path, response) {
  const name = normalize(decodeURIComponent(path)).replace(/^\/+/, '') || 'index.html';
  if (name.startsWith('..') || name.startsWith('nodejs')) return response.writeHead(404).end();
  const data = await fs.readFile(join(folder, name)).catch(() => null);
  if (!data) return response.writeHead(404).end();
  const type = TYPES[extname(name)] ?? 'application/octet-stream';
  response.writeHead(200, { 'content-type': type, 'cache-control': 'no-store' });
  response.end(data);
}

// only a page that this server sent may ask: another site in the same browser has another origin or host name
function foreign({ headers }, port) {
  const own = ['127.0.0.1', 'localhost'].map(name => name + ':' + port);
  const { host, origin } = headers;
  return !own.includes(host) || origin !== undefined && !own.includes(origin.replace(/^http:\/\//, ''));
}

function events(response) {
  response.writeHead(200, { 'content-type': 'text/event-stream', 'cache-control': 'no-store' });
  response.write(':\n\n');
}

async function serve({ folder, call, port, host = '127.0.0.1', publicPort }) {
  const pages = new Set();
  const driver = createDriver();
  const posts = { '/call': call, '/driven': driver.driven };
  const server = http.createServer(async (request, response) => {
    try {
      const { pathname } = new URL(request.url, 'http://localhost');
      if (foreign(request, publicPort ?? server.address().port)) return response.writeHead(403).end();
      if (request.method === 'POST' && posts[pathname]) {
        const message = await body(request);
        response.writeHead(204).end();
        return await posts[pathname](message);
      }
      if (request.method === 'POST' && pathname === '/step') {
        const answer = await driver.step(await body(request)).catch(error => ({ error: error.message }));
        return response.writeHead(200, { 'content-type': 'application/json' }).end(JSON.stringify(answer));
      }
      if (request.method !== 'GET') return response.writeHead(405).end();
      if (pathname === '/drive') {
        events(response);
        return driver.join(response);
      }
      if (pathname !== '/events') return await sendFile(folder, pathname, response);
      events(response);
      pages.add(response);
      response.once('close', () => pages.delete(response));
    } catch {
      if (!response.headersSent) response.writeHead(400).end();
    }
  });
  server.listen(port, host);
  await once(server, 'listening');
  return {
    port: server.address().port,
    post: message => { for (const page of pages) page.write('data: ' + JSON.stringify(message) + '\n\n'); },
    close: () => new Promise(done => {
      server.close(done);
      server.closeAllConnections();
    }),
  };
}

module.exports = { serve };
