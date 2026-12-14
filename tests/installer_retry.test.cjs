// A local HTTP/2 TLS peer exercises the real curl download function. Production
// HTTP tools cannot supply this protocol/error sequence; no public network is used.
const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const http2 = require('node:http2');
const {spawn, spawnSync} = require('node:child_process');

test('installer retries transient HTTP errors, bounds attempts and rejects permanent errors', {timeout: 30000}, async () => {
  const work = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-installer-retry-'));
  const key = path.join(work, 'test.key'), cert = path.join(work, 'test.crt');
  let server;
  const sessions = new Set();
  try {
    // Do not inherit a developer's curl configuration into the local peer test.
    fs.writeFileSync(path.join(work, '.curlrc'), '');
    const generated = spawnSync('openssl', ['req', '-x509', '-newkey', 'rsa:2048', '-nodes',
      '-days', '1', '-subj', '/CN=localhost', '-keyout', key, '-out', cert]);
    assert.equal(generated.status, 0, 'could not generate local TLS fixture');
    const source = fs.readFileSync(path.join(__dirname, '../scripts/install.sh'), 'utf8');
    const fetch = source.match(/^fetch\(\) \{[\s\S]*?^\}/m);
    assert.ok(fetch, 'installer download function missing');
    let requests = 0, response;
    server = http2.createSecureServer({key: fs.readFileSync(key), cert: fs.readFileSync(cert), allowHTTP1: true});
    server.on('session', session => {
      sessions.add(session);
      session.on('close', () => sessions.delete(session));
      session.on('error', () => {});
    });
    server.on('request', (_request, result) => {
      const status = response(++requests);
      result.writeHead(status);
      result.end(status === 200 ? 'verified transport payload' : 'temporary or permanent error body');
    });
    await new Promise((resolve, reject) => {
      server.once('error', reject);
      server.listen(0, '127.0.0.1', resolve);
    });
    for (const scenario of [
      {name: 'transient', response: n => n === 1 ? 500 : 200, requests: 2, code: 0},
      {name: 'permanent', response: () => 404, requests: 1, code: 22},
      {name: 'exhausted', response: () => 500, requests: 4, code: 22}
    ]) {
      requests = 0;
      response = scenario.response;
      const result = await new Promise((resolve, reject) => {
        const child = spawn('sh', ['-c', 'set -eu\nstage=$1\nurl=$2\n' + fetch[0] + '\nfetch asset',
          'installer-retry', work, `https://localhost:${server.address().port}`], {
          env: {...process.env, CURL_HOME: work, CURL_CA_BUNDLE: cert, NO_PROXY: '*', no_proxy: '*'},
          timeout: 15000
        });
        let stderr = '';
        child.stdout.resume();
        child.stderr.on('data', data => { stderr += data; });
        child.once('error', reject);
        child.once('close', (code, signal) => resolve({code, signal, stderr}));
      });
      assert.equal(result.signal, null, scenario.name);
      assert.equal(result.code, scenario.code, `${scenario.name}: ${result.stderr}`);
      assert.equal(requests, scenario.requests, scenario.name);
      if (scenario.code === 0) {
        assert.equal(fs.readFileSync(path.join(work, 'asset'), 'utf8'), 'verified transport payload',
          'retry retained the failed response body');
      }
    }
  } finally {
    for (const session of sessions) session.destroy();
    if (server) await new Promise(resolve => server.close(resolve));
    fs.rmSync(work, {recursive: true, force: true});
  }
});
