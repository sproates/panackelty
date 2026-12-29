const assert = require('node:assert/strict');
const { test, before } = require('node:test');
const fs = require('node:fs');
const path = require('node:path');
const { execFileSync } = require('node:child_process');
const tm = require('vscode-textmate');
const onig = require('vscode-oniguruma');
const root = path.resolve(__dirname, '..');
let grammar;
before(async () => {
  const wasm = fs.readFileSync(require.resolve('vscode-oniguruma/release/onig.wasm'));
  await onig.loadWASM(wasm.buffer.slice(wasm.byteOffset, wasm.byteOffset + wasm.byteLength));
  const registry = new tm.Registry({
    onigLib: Promise.resolve({ createOnigScanner: patterns => new onig.OnigScanner(patterns), createOnigString: text => new onig.OnigString(text) }),
    loadGrammar: async scope => scope === 'source.panackelty'
      ? tm.parseRawGrammar(fs.readFileSync(path.join(root, 'syntaxes/panackelty.tmLanguage.json'), 'utf8'), 'grammar.json') : null
  });
  grammar = await registry.loadGrammar('source.panackelty');
});
function tokens(text) {
  let state = tm.INITIAL;
  return text.split('\n').flatMap((line, lineNumber) => {
    const result = grammar.tokenizeLine(line, state);
    assert.equal(result.stoppedEarly, false);
    state = result.ruleStack;
    return result.tokens.map(t => ({ text: line.slice(t.startIndex, t.endIndex), scopes: t.scopes, line: lineNumber }));
  });
}
function has(items, text, scope) {
  assert(items.some(t => t.text === text && t.scopes.includes(scope)), `${JSON.stringify(text)} lacks ${scope}: ${JSON.stringify(items)}`);
}
test('current declarations, effects, propagation, options and numbers', () => {
  const t = tokens('pub opaque record Handle { value: Nat }\nasync work(): Result[Nat, Str] {\n  value <- await fetch() or problem { return Error(problem) }\n  port = arguments.first() ?? "8082"\n  for n in 0..12 { total += 1.25; count++ }\n}');
  for (const word of ['pub', 'opaque', 'async']) has(t, word, 'storage.modifier.panackelty');
  for (const word of ['await', 'or', 'return', 'for', 'in']) has(t, word, 'keyword.control.panackelty');
  for (const op of ['<-', '??', '..', '+=', '++']) has(t, op, 'keyword.operator.panackelty');
  for (const number of ['0', '12', '1.25']) has(t, number, 'constant.numeric.panackelty');
  has(t, 'Nat', 'support.type.panackelty');
});
test('nested interpolation keeps braces, nested strings and later text in their contexts', () => {
  const t = tokens('text = "before ${if true { "nested ${call(2)}" } else { "x" }} after"\nnext = 3');
  has(t, 'if', 'keyword.control.panackelty');
  has(t, 'call', 'entity.name.function.panackelty');
  has(t, '2', 'meta.embedded.expression.panackelty');
  assert(t.some(x => x.text.includes(' after') && x.scopes.includes('string.quoted.double.panackelty') && !x.scopes.includes('meta.interpolation.panackelty')));
  has(t, 'next', 'variable.other.panackelty');
  assert(!t.find(x => x.text === 'next').scopes.some(s => s.startsWith('string.')));
});
test('only line comments; comment markers inside strings and braces in comments are text', () => {
  const t = tokens('text = "https://example.test" // { " ignored\nvalue = "${1 // } ignored\n + 2}"\n/* not a block comment */');
  assert(t.some(x => x.text.includes('https://') && !x.scopes.some(s => s.startsWith('comment.'))));
  has(t, 'not', 'variable.other.panackelty');
  has(t, '+', 'keyword.operator.panackelty');
  assert(t.some(x => x.text.includes(' ignored') && x.scopes.includes('comment.line.double-slash.panackelty')));
});
test('triple strings span lines and preserve embedded expressions and Unicode text', () => {
  const t = tokens('message = """\n  café 日本語\n  ${name + "!"}\n  """\nreturn message');
  assert(t.some(x => x.text.includes('café 日本語') && x.scopes.includes('string.quoted.triple.panackelty')));
  has(t, 'name', 'meta.embedded.expression.panackelty');
  has(t, 'return', 'keyword.control.panackelty');
});
test('escaped quotes and backslashes follow lexer interpolation behaviour', () => {
  const t = tokens('text = "quote: \\" slash: \\\\ ${value} \\${other}"');
  has(t, String.raw`\"`, 'constant.character.escape.panackelty');
  has(t, String.raw`\\`, 'constant.character.escape.panackelty');
  for (const word of ['value', 'other']) has(t, word, 'meta.embedded.expression.panackelty');
});
test('unfinished strings and interpolation remain tokenizable while editing', () => {
  for (const text of ['text = "unfinished', 'text = "${if true {', '"""\n${call("inner', 'record Thing {\n  name:']) {
    assert(tokens(text).length > 0);
  }
});
test('keywords do not swallow identifier prefixes; no invented fn/let keywords', () => {
  const t = tokens('return_value = 1\nfn = 2\nlet = 3\nelsewhere = true');
  for (const word of ['return_value', 'fn', 'let', 'elsewhere']) has(t, word, 'variable.other.panackelty');
});
test('language configuration has only supported comment and delimiter forms', () => {
  const config = JSON.parse(fs.readFileSync(path.join(root, 'language-configuration.json')));
  assert.deepEqual(config.comments, { lineComment: '//' });
  assert.deepEqual(config.brackets, [['{', '}'], ['[', ']'], ['(', ')']]);
  const inc = new RegExp(config.indentationRules.increaseIndentPattern);
  assert(inc.test('main(): Void { // body'));
  assert(!inc.test('// main {'));
  assert(!inc.test('main(): Void {}'));
  assert(new RegExp(config.indentationRules.decreaseIndentPattern).test('  } else {'));
  assert.equal(JSON.parse(fs.readFileSync(path.join(root, 'package.json'))).main, './src/extension.cjs');
});
test('all tracked Panackelty source files tokenize without truncation', () => {
  const repo = path.resolve(root, '../..');
  const files = execFileSync('git', ['ls-files', '-z', '--', '*.panack'], { cwd: repo, maxBuffer: 8 * 1024 * 1024 }).toString().split('\0').filter(Boolean);
  assert(files.length > 100);
  for (const file of files) tokens(fs.readFileSync(path.join(repo, file), 'utf8'));
  console.log(`Tokenized ${files.length} tracked source files (coverage smoke, not a semantic oracle).`);
});
