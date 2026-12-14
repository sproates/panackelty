const assert = require('node:assert/strict');
const fs = require('node:fs');
const {spawnSync} = require('node:child_process');

// Keep the independent v9 control explicit while differential tests still use it.
module.exports = function legacyBaseline(input, output, env, expectedStatus = 0) {
  const result = spawnSync('./panack-vm',
    ['run', 'bootstrap/compiler-v10.bc', 'compile', input, '-o', output],
    {env: {...env, PANACKELTY_EXPERIMENTAL_TYPED: '0'}, encoding: 'utf8', timeout: 90000});
  assert.ifError(result.error);
  assert.equal(result.status, expectedStatus, result.stdout + result.stderr);
  if (expectedStatus === 0) {
    const bytes = fs.readFileSync(output);
    assert.equal(bytes.toString('ascii', 0, 8), 'PANACKBC');
    assert.equal(bytes.readUInt16BE(9), 9, 'expected a v9 comparison artifact');
  }
  return result;
};
