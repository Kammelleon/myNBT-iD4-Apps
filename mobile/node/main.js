// SPDX-License-Identifier: GPL-3.0-only
// the first file that Node runs inside the phone app
const { join } = require('node:path');
const { app: phone, channel } = require('bridge');
const { forceCloseSsh, restoreSsh, sshState, unlockSsh } = require('#nbt/enet/index');
const { restartHeadUnit } = require('#nbt/restart');
const { createFetch } = require('./download');
const { pageMessages } = require('./messages');
const { createNative } = require('./native');
const { createNetwork } = require('./network');
const { start } = require('./start');
const { suppliedAdapters } = require('./supplied-adapters');

const userData = join(phone.datadir(), 'manager');
const passing = join(userData, 'passing');
const post = message => channel.post('page', message);
const native = createNative({ post, folder: passing });
const supplied = suppliedAdapters({ ask: () => native.ask('addresses') });
const { access, adapters, check, discover, findGateways, findHeadUnit, vinOf } =
  createNetwork({ supplied: supplied.list,
    onSearch: on => post({ kind: 'event', name: 'phone:searching', data: on }) });
const found = (action, search = discover) => options => action({ ...options, discover: search });

const app = start({
  userData, access, adapters, findHeadUnit, vinOf,
  system: {
    post,
    fetch: createFetch({ native: native.ask, folder: passing }),
    openLink: url => native.ask('openLink', { url }),
    share: path => native.ask('share', { path }),
    confirm: native.confirmForceClose,
  },
  probeSshState: found(sshState, check), openSsh: found(unlockSsh),
  closeSsh: found(restoreSsh), forceClose: found(forceCloseSsh),
  restart: (session, link, log) => restartHeadUnit(session, link, log, { findGateways }),
});

phone.on('pause', lock => app.session.pause(lock));
phone.on('resume', () => app.session.resume());
// without a listener Node would end, and with it a change that is still running
process.on('unhandledRejection', error => app.journal.failure('Unhandled rejection', error));
channel.on('page', pageMessages({ app, native, post, refresh: supplied.refresh }));
