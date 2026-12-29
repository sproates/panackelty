const fs = require('node:fs/promises');
const path = require('node:path');
const { execFile } = require('node:child_process');
const { inside, utf16Column } = require('./check.cjs');

function supportsRuntime(executable) {
  return new Promise((resolve, reject) => execFile(executable, ['--help'],
    { timeout: 10000, maxBuffer: 128 * 1024, encoding: 'utf8', env: { ...process.env, NO_COLOR: '1' } },
    (error, stdout) => error ? reject(error) : resolve(/\bpanack run --source-errors\b/.test(stdout))));
}
function runtimeArguments(value) {
  if (!Array.isArray(value) || value.some(arg => typeof arg !== 'string' || arg.includes('\0'))) {
    throw new Error('panackelty.runtimeArguments must be an array of strings without NUL characters.');
  }
  return value;
}
function unescapeLocation(value) {
  let result = '';
  for (let i = 0; i < value.length; i++) {
    if (value[i] !== '\\') { result += value[i]; continue; }
    if (value[i + 1] === '\\') { result += '\\'; i++; continue; }
    const escape = /^\\u\{([0-9a-f]{1,6})\}/.exec(value.slice(i));
    if (!escape) return undefined;
    const point = parseInt(escape[1], 16);
    if (point > 0x10ffff || (point >= 0xd800 && point <= 0xdfff)) return undefined;
    result += String.fromCodePoint(point); i += escape[0].length - 1;
  }
  return /[\x00-\x1f\x7f]/.test(result) ? undefined : result;
}
function parseLocation(line) {
  if (line.length > 8192) return undefined;
  const match = /^location: (project\/.+\.panack):(\d+):(\d+)$/.exec(line);
  if (!match) return undefined;
  const file = unescapeLocation(match[1].slice(8));
  const row = Number(match[2]), column = Number(match[3]);
  if (!file || path.isAbsolute(file) || !Number.isSafeInteger(row) || !Number.isSafeInteger(column) || row < 1 || column < 1) return undefined;
  return { file, line: row - 1, column: column - 1 };
}
async function resolveLocation(location, sourceRoot, workspaceRoot) {
  const candidate = path.resolve(sourceRoot, location.file);
  if (!inside(workspaceRoot, candidate)) return undefined;
  try {
    const [real, root] = await Promise.all([fs.realpath(candidate), fs.realpath(workspaceRoot)]);
    if (!inside(root, real) || !(await fs.stat(real)).isFile()) return undefined;
    return { ...location, file: real };
  } catch { return undefined; }
}
async function sourceRootFor(manifest, file, workspaceRoot) {
  const root = manifest ? path.dirname(manifest) : path.dirname(file);
  let source = root;
  if (manifest) {
    if ((await fs.stat(manifest)).size > 1024 * 1024) throw new Error('Project manifest exceeds 1 MiB.');
    const data = JSON.parse(await fs.readFile(manifest, 'utf8'));
    if (typeof data.source !== 'string' || !data.source || data.source.includes('\0') || path.isAbsolute(data.source)) throw new Error('Project manifest needs a relative source directory.');
    source = path.resolve(root, data.source);
  }
  const [real, workspace] = await Promise.all([fs.realpath(source), fs.realpath(workspaceRoot)]);
  if (!inside(workspace, real) || !(await fs.stat(real)).isDirectory()) throw new Error('Source directory must be inside the selected workspace.');
  return real;
}
module.exports = { supportsRuntime, runtimeArguments, parseLocation, resolveLocation, sourceRootFor, utf16Column };
