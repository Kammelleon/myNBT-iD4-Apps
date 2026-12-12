// SPDX-License-Identifier: GPL-3.0-only
// summarize the service's rotated session journal
const SPACE = /[\p{White_Space}\x1c-\x1f]/u;
const compareText = (a, b) => Buffer.compare(Buffer.from(a), Buffer.from(b));
const HEADER = [
  'From the session journal (sessions.log; times are seconds since the head unit started).',
  'CUT_OFF: the service started again with this session still open (reset of the head unit, power off or',
  'a restart of the service). NO_END_LINE: the last session in the journal has no end line (it may be',
  'running, or it ended with the head unit). NO_SUMMARY: the program ended without its summary line.',
  'LINES_LEFT_OUT: no end line, and the journal was at its limit of 30 lines a minute, so the line may',
  'just not have been written.',
];

function readSessions(journal) {
  let starts = 0;
  const sessions = [];
  let open = null;
  let times = [];
  for (const line of journal.split(/\r\n|[\n\r\v\f\x1c-\x1e\x85\u2028\u2029]/)) {
    const match = /^[\p{White_Space}\x1c-\x1f]*(\d+\.\d+) (.*)$/u.exec(line);
    if (!match) continue;
    const [, at, text] = match;
    if (text.startsWith('service start')) {
      starts += 1;
      if (open) {
        const limited = times.some((time, index) => times[index + 29] - time < 60 && time > Number(open.at) - 60);
        open.result = limited ? 'LINES_LEFT_OUT' : 'CUT_OFF';
        open = null;
      }
      times = [Number(at)];
      continue;
    }
    times.push(Number(at));
    const entry = /^session (\d+) (start|end)(?![\p{L}\p{N}_])(.*)$/u.exec(text);
    if (!entry) continue;
    const [, n, action, details] = entry;
    const fields = Object.fromEntries([...details.matchAll(/([\p{L}\p{N}_]+)=([^\p{White_Space}\x1c-\x1f]+)/gu)]
      .map(([, key, value]) => [key, value]));
    if (action === 'start') {
      open = { n, at, kind: fields.kind ?? '?', result: 'NO_END_LINE' };
      sessions.push(open);
    } else {
      if (open?.n !== n) sessions.push({ n, at: '?', kind: fields.kind ?? '?' });
      const session = { ...sessions.at(-1), ...fields };
      if (!session.result || session.result === 'NO_END_LINE') session.result = 'NO_SUMMARY';
      sessions[sessions.length - 1] = session;
      open = null;
    }
  }
  return { starts, sessions };
}

function endings(sessions) {
  const counts = new Map();
  for (const { kind, result, phase } of sessions) {
    const key = kind + ' ' + result + (phase ? ' in ' + phase : '');
    counts.set(key, (counts.get(key) ?? 0) + 1);
  }
  return [...counts].sort(([a, x], [b, y]) => y - x || compareText(a, b))
    .map(([key, count]) => '  ' + String(count).padStart(3) + ' x ' + key);
}

function lastSession({ n, at, kind, result, ...fields }) {
  const rest = Object.keys(fields).sort(compareText).map(key => key + '=' + fields[key]).join(' ');
  return `  at ${at} session ${n} ${kind}: ${result} ${rest}`;
}

function sessionsSummary(journal) {
  const { starts, sessions } = readSessions(journal);
  const lines = [...HEADER, '', 'starts of the service: ' + starts, 'sessions: ' + sessions.length];
  if (sessions.length) {
    lines.push('', 'how they ended:', ...endings(sessions));
    lines.push('', 'the last sessions (oldest first):', ...sessions.slice(-12).map(lastSession));
  }
  const text = lines.join('\n');
  let end = text.length;
  while (end && SPACE.test(text[end - 1])) end -= 1;
  return text.slice(0, end) + '\n';
}

module.exports = { sessionsSummary };
