const assert = require('node:assert/strict');
const fs = require('node:fs');
const {spawnSync} = require('node:child_process');

// Exercise the production compiler separately from the low-level writer probe.
module.exports = function compileDirect(input, output, env, {expectedStatus = 0, probeHex} = {}) {
  const environment = {...env};
  delete environment.PANACKELTY_EXPERIMENTAL_TYPED;
  const result = spawnSync('./panack-vm',
    ['run', 'bootstrap/compiler-v10.bc', 'compile', input, '-o', output],
    {env: environment, encoding: 'utf8', timeout: 90000});
  assert.ifError(result.error);
  assert.equal(result.status, expectedStatus, result.stdout + result.stderr);
  if (expectedStatus === 0) {
    const bytes = fs.readFileSync(output);
    assert.equal(bytes.toString('ascii', 0, 8), 'PANACKBC');
    assert.equal(bytes.readUInt16BE(9), 10, 'expected v10 from the direct compiler');
    if (probeHex !== undefined) {
      assert.ok(bytes.equals(Buffer.from(probeHex, 'hex')), 'driver and writer emitted different bytes for ' + input);
    }
  } else {
    assert.equal(fs.existsSync(output), false, 'failed compilation published an artifact');
  }
  return result;
};
