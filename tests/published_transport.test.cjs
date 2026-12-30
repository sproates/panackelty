// Exercise CI transport routing without real credentials or external requests.
const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const {spawnSync} = require('node:child_process');
const helper = path.resolve(__dirname, '../scripts/ci_published_transport.sh');
const discovery = 'https://api.github.com/repos/sproates/panackelty/releases?per_page=25&page=1';

test('published discovery authenticates narrowly, preserves failures and cleans up', () => {
  const work = fs.mkdtempSync(path.join(os.tmpdir(), 'published transport '));
  try {
    const bin = path.join(work, 'bin'); fs.mkdirSync(bin);
    const capture = path.join(work, 'arguments');
    fs.writeFileSync(path.join(bin, 'curl'), `#!/bin/sh\nprintf '%s\\n' "$@" > "$CAPTURE"\nexit "\${CURL_STATUS:-0}"\n`, {mode:0o755});
    const env = {...process.env, PATH: `${bin}:${process.env.PATH}`, TMPDIR: work,
      GH_TOKEN: 'dummy-test-token', CAPTURE: capture};
    const run = (args, extra={}) => spawnSync('sh', [helper, 'curl', ...args], {env:{...env,...extra},encoding:'utf8'});
    let result = run(['--location', '--output', 'a file with spaces', discovery]);
    assert.equal(result.status, 0, result.stderr);
    let args = fs.readFileSync(capture,'utf8').trimEnd().split('\n');
    assert.equal(args[0], '--disable');
    assert.ok(args.includes('a file with spaces'));
    assert.deepEqual(args.slice(-4), ['--max-redirs','0','--header','Authorization: Bearer dummy-test-token']);
    for (const url of [
      'https://github.com/sproates/panackelty/releases/download/v1/archive.tar.gz',
      'https://api.github.com/repos/other/project/releases?per_page=25&page=1',
      'https://api.github.com.evil.invalid/repos/sproates/panackelty/releases?per_page=25&page=1',
      discovery + '&redirect=elsewhere',
      discovery.replace('https:', 'http:')
    ]) {
      result = run(['--location', url]);
      assert.equal(result.status, 0);
      assert.deepEqual(fs.readFileSync(capture,'utf8').trimEnd().split('\n'), ['--location',url]);
    }
    // Model the historical refusal: an anonymous discovery receives 403,
    // while the authenticated route succeeds. No retry or success masking.
    fs.writeFileSync(path.join(bin, 'curl'), `#!/bin/sh\nfor argument do\n [ "$argument" != 'Authorization: Bearer dummy-test-token' ] || exit 0\ndone\nprintf 'HTTP 403\\n' >&2\nexit 22\n`, {mode:0o755});
    const anonymous = spawnSync(path.join(bin,'curl'),[discovery],{env,encoding:'utf8'});
    assert.equal(anonymous.status,22); assert.match(anonymous.stderr,/403/);
    assert.equal(run([discovery]).status,0);
    fs.writeFileSync(path.join(bin,'curl'), '#!/bin/sh\nexit 22\n',{mode:0o755});
    assert.equal(run([discovery]).status,22, 'permanent API error was hidden');
    assert.equal(run([discovery,'https://elsewhere.invalid']).status,2);
    assert.equal(run([discovery],{GH_TOKEN:''}).status,2);
    assert.deepEqual(fs.readdirSync(work).sort(),['arguments','bin']);
  } finally { fs.rmSync(work,{recursive:true,force:true}); }
});
