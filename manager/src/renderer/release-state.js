// SPDX-License-Identifier: GPL-3.0-only
// compare the version on the head unit with the releases of the app's own project
(function (root) {
  // the build's +CLEAN or +DIRTY mark is not part of the release name
  const plain = version => String(version ?? '').replace(/\+(CLEAN|DIRTY)$/, '');
  const day = version => /^\d{4}\.\d{2}\.\d{2}/.exec(version)?.[0] ?? '';
  const run = version => Number(/^\d{4}\.\d{2}\.\d{2}\.(\d+)-[0-9a-f]+$/.exec(version)?.[1] ?? NaN);

  // none: nothing to compare, current, older, or other: a package that is not one of these releases
  function releaseState(installed, releases) {
    if (!installed || !releases.length) return 'none';
    const version = plain(installed);
    if (version === releases[0].version) return 'current';
    if (releases.some(release => release.version === version)) return 'older';
    const [mine, newest] = [run(version), run(releases[0].version)];
    if (mine < newest) return 'older';
    if (mine >= newest) return 'current';
    return day(version) && day(version) < day(releases[0].version) ? 'older' : 'other';
  }

  if (typeof module === 'object' && module.exports) module.exports = { releaseState, plain };
  else root.releaseVersions = { releaseState, plain };
})(this);
