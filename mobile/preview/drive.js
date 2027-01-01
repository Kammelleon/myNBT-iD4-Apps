// SPDX-License-Identifier: GPL-3.0-only
// passes one step at a time to the page in the browser and waits for its answer
function createDriver() {
  const pages = new Set();
  const waiting = new Map();
  let last = 0;
  function join(response) {
    // an older page would connect again and take the steps meant for this one
    for (const page of pages) page.end('event: leave\ndata: \n\n');
    pages.clear();
    pages.add(response);
    response.once('close', () => pages.delete(response));
  }
  async function step([name, value]) {
    const [page] = pages;
    if (!page) throw new Error('No page is open.');
    const answer = Promise.withResolvers();
    waiting.set(last += 1, answer.resolve);
    page.write('data: ' + JSON.stringify({ id: last, step: name, value }) + '\n\n');
    const { error, value: measured } = await answer.promise;
    if (error) throw new Error(error);
    return measured;
  }
  function driven({ id, ...answer }) {
    waiting.get(id)?.(answer);
    waiting.delete(id);
  }
  return { join, step, driven };
}

module.exports = { createDriver };
