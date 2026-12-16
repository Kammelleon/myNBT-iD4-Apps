// SPDX-License-Identifier: GPL-3.0-only
// read GitHub's release answers and receive the files they name
const LIST_TIMEOUT = 15000;
const IDLE_TIMEOUT = 30000;

async function askGitHub(fetch, path) {
  const response = await fetch('https://api.github.com/repos/' + path, {
    headers: { accept: 'application/vnd.github+json' }, signal: AbortSignal.timeout(LIST_TIMEOUT) });
  if (!response.ok) throw new Error('GitHub answered ' + response.status);
  return response.json();
}

// the release's file that fits, with the checksum GitHub has for it; null when it cannot be checked
function releaseFile(release, repository, fits, largest) {
  const file = Array.isArray(release?.assets) ? release.assets.find(({ name }) => fits(String(name))) : undefined;
  const sha256 = /^sha256:([0-9a-f]{64})$/.exec(file?.digest ?? '')?.[1];
  const url = String(file?.browser_download_url);
  if (!sha256 || !(file.size > 0 && file.size <= largest) ||
      !url.startsWith(`https://github.com/${repository}/releases/download/`)) return null;
  return { sha256, url, size: file.size };
}

// onChunk gets each piece and the part received so far, 0 to 1
async function receive(fetch, { url, size }, onChunk) {
  const stop = new AbortController();
  let timer;
  const wait = () => {
    clearTimeout(timer);
    timer = setTimeout(() => stop.abort(new Error('no data for 30 seconds')), IDLE_TIMEOUT);
  };
  try {
    wait();
    const response = await fetch(url, { signal: stop.signal });
    if (!response.ok) throw new Error('GitHub answered ' + response.status);
    let received = 0;
    for await (const chunk of response.body) {
      wait();
      received += chunk.length;
      if (received > size) throw new Error('larger than announced');
      await onChunk(chunk, received / size);
    }
    if (received < size) throw new Error('it ended early');
  } catch (error) {
    throw stop.signal.aborted ? stop.signal.reason : error;
  } finally {
    clearTimeout(timer);
  }
}

module.exports = { askGitHub, releaseFile, receive };
