// Run from the repository root after reviewing changes to these fixture sources.
const fs = require('node:fs'), os = require('node:os'), path = require('node:path');
const assert = require('node:assert/strict'), {spawnSync} = require('node:child_process');
const work = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-nested-fixtures-'));
try {
  let header = '// Fixed v10 artifacts compiled from tests/fixtures/nested_invocation.\n';
  for (const [mode, name] of [[0,'arguments'],[3,'sha'],[4,'async'],[5,'trap'],[6,'gzip'],[7,'print']]) {
    const output = path.join(work, name + '.bc');
    const result = spawnSync('./bin/panack', ['compile', 'tests/fixtures/nested_invocation/' + name + '.panack', '-o', output], {encoding:'utf8'});
    assert.ifError(result.error); assert.equal(result.status, 0, result.stderr);
    const bytes = fs.readFileSync(output); assert.equal(bytes.readUInt16BE(9), 10); assert(bytes.length <= 8192);
    header += 'static const uint8_t nested_child_' + mode + '[] = {\n';
    for (let i = 0; i < bytes.length; i += 16) header += '    ' + [...bytes.subarray(i, i + 16)].map(b => '0x' + b.toString(16).padStart(2, '0')).join(', ') + ',\n';
    header += '};\n';
  }
  if (process.argv.includes('--write')) fs.writeFileSync('tests/unit/vm/typed_nested_artifacts.h', header);
  else assert.equal(fs.readFileSync('tests/unit/vm/typed_nested_artifacts.h', 'utf8'), header);
} finally { fs.rmSync(work, {recursive:true, force:true}); }
