// Turn pinned upstream cases into a standalone Panackelty conformance program.
const fs = require('node:fs');
const fixture = JSON.parse(fs.readFileSync(process.argv[2], 'utf8'));
if (fixture.revision !== 'c5495c539ca8a79c3c5107f5f14010bcff9a35d5' || fixture.cases.length !== 198) {
  throw new Error('Unexpected comment corpus revision or count');
}
function literal(value) {
  const parts = []; let chunk = '';
  const flush = () => { if (chunk) { parts.push(JSON.stringify(chunk)); chunk = ''; } };
  for (const scalar of value) {
    const code = scalar.codePointAt(0);
    if (code >= 0xd800 && code <= 0xdfff) throw new Error('Fixture requires a non-Str input path');
    if (code < 32 || code === 127) {
      flush(); parts.push(`bytes().push(${code}).decode_utf8()`);
    } else if (scalar === '$') { flush(); parts.push('"$"'); }
    else chunk += scalar;
  }
  flush();
  return parts.length ? '(' + parts.join(' + ') + ')' : '""';
}
const codes = {
  'eof-in-comment': 'EofInComment',
  'abrupt-closing-of-empty-comment': 'AbruptClosingOfEmptyComment',
  'nested-comment': 'NestedComment',
  'unexpected-null-character': 'UnexpectedNullCharacter',
  'control-character-in-input-stream': 'ControlCharacterInInputStream',
  'incorrectly-closed-comment': 'IncorrectlyClosedComment'
};
// These upstream positions count UTF-16 code units. The public design uses
// Unicode-scalar columns. Preserve fixture bytes and adapt only the coordinate.
function scalarColumn(input, line, column) {
  const text = input.split(/\r\n|\r|\n/)[line - 1];
  if (text === undefined || column < 1 || column > text.length + 1) throw new Error('Invalid fixture position');
  const prefix = text.slice(0, column - 1);
  if (/[\uD800-\uDBFF]$/.test(prefix)) throw new Error('Fixture position splits a surrogate pair');
  return [...prefix].length + 1;
}
const cases = fixture.cases.map(test => {
  if (test.doubleEscaped || !test.input.startsWith('<!--') || test.output.length !== 1 || test.output[0][0] !== 'Comment') {
    throw new Error('Case outside the declared comment subset: ' + test.id);
  }
  const errors = (test.errors || []).map(error => {
    if (!codes[error.code]) throw new Error('Unknown diagnostic ' + error.code);
    return `Expected(html.Code.${codes[error.code]}(), ${error.line}, ${scalarColumn(test.input, error.line, error.col)})`;
  });
  return `Case(${literal(test.id)}, ${literal(test.input)}, ${literal(test.output[0][1])}, ${Object.hasOwn(test, 'errors')}, [${errors.join(', ')}])`;
});
process.stdout.write(`import "comment.panack" as html
import stdlib/host as host
record Expected { code: html.Code, line: Nat, column: Nat }
record Case { name: Str, input: Str, text: Str, check_errors: Bool, errors: [Expected] }
pure matches(test: Case): Bool {
  match html.scan(test.input, html.Limits(false, 1048576, 1048576, 16777216, 1024)) {
    Error(problem) => false,
    Ok(value) => {
      if value.text != test.text || value.span.end.offset != test.input.encode_utf8().length() { return false }
      if test.check_errors {
        if value.diagnostic_count != test.errors.len() || value.diagnostics.len() != test.errors.len() { return false }
        mut index: Nat = 0
        while index < test.errors.len() {
          actual = value.diagnostics[index]
          expected = test.errors[index]
          if actual.code != expected.code || actual.span.start.line != expected.line || actual.span.start.column != expected.column { return false }
          index = index + 1
        }
      }
      true
    }
  }
}
main(): Unit {
  cases: [Case] = [${cases.join(',\n')}]
  mut failures: Nat = 0
  for test in cases {
    if !matches(test) { print(test.name); failures = failures + 1 }
  }
  print("HTML comment corpus: ${'$'}{cases.len()}, failures: ${'$'}{failures}")
  if failures > 0 { host.exit(1) }
  ()
}
`);
