const fs = require('node:fs/promises');
const path = require('node:path');
const { spawn } = require('node:child_process');

function inside(root, file) {
  const relative = path.relative(root, file);
  return relative === '' || (!relative.startsWith('..' + path.sep) && relative !== '..' && !path.isAbsolute(relative));
}
async function findProject(start, root) {
  let directory = start;
  while (inside(root, directory)) {
    const manifest = path.join(directory, 'panack.json');
    try { if ((await fs.stat(manifest)).isFile()) return manifest; }
    catch (error) { if (error.code !== 'ENOENT') throw error; }
    if (directory === root) break;
    directory = path.dirname(directory);
  }
  return undefined;
}
function parseDiagnostics(output, cwd) {
  return output.split(/\r?\n/).flatMap(line => {
    // Only compiler headers, never excerpts or package-manager prose. A greedy
    // filename preserves colons (including Windows drive letters) and spaces.
    if (/^\s/.test(line)) return [];
    const match = /^(?:error: )?(.+\.panack):(\d+):(\d+): (.+)$/.exec(line);
    if (!match) return [];
    const row = Number(match[2]), column = Number(match[3]);
    if (!Number.isSafeInteger(row) || !Number.isSafeInteger(column) || row < 1 || column < 1) return [];
    return [{ file: path.resolve(cwd, match[1]), line: row - 1, column: column - 1, message: match[4] }];
  });
}
function utf16Column(line, codePoints) {
  if (codePoints > line.length) return undefined;
  const points = Array.from(line);
  return codePoints <= points.length ? points.slice(0, codePoints).join('').length : undefined;
}
function runCheck(executable, manifest, { signal, timeout = 120000, limit = 2 * 1024 * 1024 } = {}) {
  return new Promise((resolve, reject) => {
    if (signal?.aborted) return reject(new Error('Check cancelled.'));
    let child, bytes = 0, failure, timer;
    const chunks = ['', ''];
    function stop(message) {
      failure ||= new Error(message);
      if (child?.pid) {
        try { process.kill(-child.pid, 'SIGKILL'); } catch (error) { if (error.code !== 'ESRCH') child.kill('SIGKILL'); }
      }
    }
    const cancel = () => stop('Check cancelled.');
    try {
      child = spawn(executable, ['check', '--project', manifest], {
        cwd: path.dirname(manifest), shell: false, detached: true,
        stdio: ['ignore', 'pipe', 'pipe'], env: { ...process.env, NO_COLOR: '1' }
      });
    } catch (error) { reject(error); return; }
    for (const [index, stream] of [child.stdout, child.stderr].entries()) {
      stream.setEncoding('utf8');
      stream.on('data', chunk => {
        bytes += Buffer.byteLength(chunk);
        if (bytes > limit) stop('Compiler output exceeded 2 MiB; check stopped.');
        else chunks[index] += chunk;
      });
    }
    signal?.addEventListener('abort', cancel, { once: true });
    timer = setTimeout(() => stop('Compiler check timed out; check stopped.'), timeout);
    child.on('error', error => { failure = error; });
    child.on('close', (code, exitSignal) => {
      clearTimeout(timer);
      signal?.removeEventListener('abort', cancel);
      if (failure) reject(failure);
      else if (exitSignal) reject(new Error(`Compiler terminated by ${exitSignal}.`));
      else resolve({ code, output: chunks.join('\n') });
    });
  });
}
module.exports = { inside, findProject, parseDiagnostics, utf16Column, runCheck };
